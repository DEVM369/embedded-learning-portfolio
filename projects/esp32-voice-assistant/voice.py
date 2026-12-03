"""Local voice turns over HTTP. Wire format: signed 16-bit LE PCM, mono, 16000 Hz."""
import argparse
from array import array
from functools import partial
from http.server import BaseHTTPRequestHandler, HTTPServer
import math
from pathlib import Path
import sys
import urllib.request
import wave

RATE = 16000
FRAME = 320
MAX_INPUT = 80000
MAX_OUTPUT = 160000
FORMAT = "application/octet-stream"


def load_wav(path, limit):
    with wave.open(str(path), "rb") as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (RATE, 1, 2):
            raise ValueError(f"{path}: expected 16 kHz, mono, 16-bit PCM")
        if not 0 < wav.getnframes() <= limit // 2:
            raise ValueError(f"{path}: recording exceeds limit or is empty")
        pcm = wav.readframes(wav.getnframes())
        if len(pcm) != 2 * wav.getnframes():
            raise ValueError(f"{path}: truncated WAV file")
        return pcm


def save_wav(path, pcm):
    # Exclusive creation keeps an existing reference recording intact.
    with Path(path).open("xb") as file, wave.open(file, "wb") as wav:
        wav.setparams((1, 2, RATE, 0, "NONE", "not compressed"))
        wav.writeframes(pcm)


def spectral_frames(pcm):
    """16 analysis bands per 20 ms frame. Trim only the quiet leading/trailing frames."""
    samples = array("h")
    samples.frombytes(pcm)
    if sys.byteorder != "little":
        samples.byteswap()
    frames = [samples[i:i + FRAME] for i in range(0, len(samples) - FRAME + 1, FRAME)]
    levels = [sum(abs(x) for x in frame) / FRAME for frame in frames]
    cutoff = max(50, max(levels, default=0) * 0.1)
    voiced = [i for i, level in enumerate(levels) if level >= cutoff]
    if not voiced:
        return []
    coefficients = [2 * math.cos(2 * math.pi * hz / RATE)
                    for hz in (150, 210, 300, 410, 550, 690, 850, 1020,
                               1250, 1490, 1740, 1950, 2250, 2580, 2950, 3400)]
    features = []
    for frame in frames[voiced[0]:voiced[-1] + 1]:
        amplitudes = []
        for coef in coefficients:
            prev, older = 0.0, 0.0
            for sample in frame:
                prev, older = sample + coef * prev - older, prev
            energy = max(0.0, prev * prev + older * older - coef * prev * older)
            amplitudes.append(math.sqrt(energy))
        scale = math.sqrt(sum(x * x for x in amplitudes)) or 1.0
        features.append([x / scale for x in amplitudes])
    return features


def distance(recording, reference):
    """Dynamic time warping allows neighboring spectral frames to align at different speeds."""
    previous = [0.0] + [math.inf] * len(reference)
    for frame in recording:
        current = [math.inf]
        for j, target in enumerate(reference, 1):
            cost = math.sqrt(sum((a - b) ** 2 for a, b in zip(frame, target)))
            current.append(cost + min(previous[j], current[-1], previous[j - 1]))
        previous = current
    return previous[-1] / max(len(recording), len(reference))


class Assistant:
    def __init__(self, commands, threshold, capture):
        self.commands = []
        for call, reply in commands:
            features = spectral_frames(load_wav(call, MAX_INPUT))
            if not features:
                raise ValueError(f"{call}: no voice detected in reference")
            self.commands.append((Path(call).stem, features, load_wav(reply, MAX_OUTPUT)))
        self.threshold = threshold
        self.capture = capture

    def turn(self, pcm):
        if self.capture:
            save_wav(self.capture, pcm)
            print(f"Recorded {self.capture}", flush=True)
            self.capture = None
        if not self.commands:
            return pcm
        incoming = spectral_frames(pcm)
        if incoming:
            options = [(distance(incoming, ref), name, reply)
                       for name, ref, reply in self.commands]
            score, name, reply = min(options, key=lambda match: match[0])
            print(f"Closest command: {name}, distance={score:.3f}", flush=True)
            if score <= self.threshold:
                return reply
        return pcm


class Handler(BaseHTTPRequestHandler):
    def __init__(self, *args, assistant, **kwargs):
        self.assistant = assistant
        super().__init__(*args, **kwargs)

    def setup(self):
        super().setup()
        self.connection.settimeout(8)

    def do_POST(self):
        if self.path != "/turn":
            self.send_error(404)
            return
        if self.headers.get_content_type() != FORMAT:
            self.send_error(415)
            return
        try:
            count = int(self.headers.get("Content-Length", ""))
        except ValueError:
            self.send_error(411)
            return
        if not 0 < count <= MAX_INPUT or count % 2:
            self.send_error(400, "Expected 1 to 40000 complete samples")
            return
        try:
            pcm = self.rfile.read(count)
            if len(pcm) != count:
                self.send_error(400, "Short recording")
                return
            result = self.assistant.turn(pcm)
        except (OSError, ValueError):
            self.send_error(500, "Could not read request or save recording")
            return
        self.send_response(200)
        self.send_header("Content-Type", FORMAT)
        self.send_header("Content-Length", str(len(result)))
        self.end_headers()
        self.wfile.write(result)


def tone(hz):
    samples = array("h", (round(5000 * math.sin(2 * math.pi * hz * i / RATE))
                          for i in range(RATE // 4)))
    if sys.byteorder != "little":
        samples.byteswap()
    return samples.tobytes()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_subparsers(dest="action", required=True)
    serve = modes.add_parser("serve")
    serve.add_argument("--bind", default="127.0.0.1")
    serve.add_argument("--port", type=int, default=8765)
    serve.add_argument("--capture", metavar="NEW_WAV")
    serve.add_argument("--command", action="append", nargs=2, default=[],
                       metavar=("REQUEST_WAV", "REPLY_WAV"))
    serve.add_argument("--threshold", type=float, default=0.45)
    serve.add_argument("--dialogue", nargs=3, metavar=("VOSK_MODEL_DIR", "PIPER_ONNX", "OLLAMA_MODEL"))
    probe = modes.add_parser("probe")
    probe.add_argument("--url", default="http://127.0.0.1:8765/turn")
    probe.add_argument("--input", metavar="WAV")
    probe.add_argument("--output", metavar="NEW_WAV")
    args = parser.parse_args()
    if args.action == "serve":
        if args.capture and Path(args.capture).exists():
            parser.error("Choose a new path for --capture")
        if args.dialogue:
            if args.command or args.capture:
                parser.error("--dialogue takes over the whole turn; use --command or --capture separately")
            from dialogue import Dialogue
            assistant = Dialogue(*args.dialogue)
        else:
            assistant = Assistant(args.command, args.threshold, args.capture)
        with HTTPServer((args.bind, args.port), partial(Handler, assistant=assistant)) as server:
            print(f"Listening on {server.server_address}", flush=True)
            try:
                server.serve_forever()
            except KeyboardInterrupt:
                pass
    else:
        pcm = load_wav(args.input, MAX_INPUT) if args.input else tone(550)
        req = urllib.request.Request(args.url, data=pcm, headers={"Content-Type": FORMAT})
        opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))
        with opener.open(req, timeout=90) as res:
            if res.headers.get_content_type() != FORMAT:
                raise ValueError("Unexpected response format")
            reply = res.read(MAX_OUTPUT + 1)
        if not 0 < len(reply) <= MAX_OUTPUT or len(reply) % 2:
            raise ValueError("Invalid response size")
        if args.output:
            save_wav(args.output, reply)
        print(f"sent={len(pcm)} received={len(reply)} identical={pcm == reply}")


if __name__ == "__main__":
    main()
