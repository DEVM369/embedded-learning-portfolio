"""Optional single-turn Mandarin dialogue with local speech and language models."""
from array import array
import io
import json
import sys
import urllib.request
import wave

def mono_16k(data, source_rate):
    """Linear interpolation between adjacent PCM samples, bounded to 5 seconds."""
    src = array("h")
    src.frombytes(data)
    if sys.byteorder != "little":
        src.byteswap()
    size = min(80000, len(src) * 16000 // source_rate)
    out = array("h")
    for i in range(size):
        k, part = divmod(i * source_rate, 16000)
        following = min(k + 1, len(src) - 1)
        out.append((src[k] * (16000 - part) + src[following] * part) // 16000)
    if sys.byteorder != "little":
        out.byteswap()
    return out.tobytes()


class Dialogue:
    def __init__(self, recognition_dir, voice_file, model_name):
        from piper import PiperVoice
        from vosk import KaldiRecognizer, Model
        self.recognizer_type = KaldiRecognizer
        self.asr = Model(recognition_dir)
        self.voice = PiperVoice.load(voice_file)
        self.model = model_name
        self.client = urllib.request.build_opener(urllib.request.ProxyHandler({}))

    def turn(self, pcm):
        recognizer = self.recognizer_type(self.asr, 16000)
        parts = []
        for pos in range(0, len(pcm), 4000):
            if recognizer.AcceptWaveform(pcm[pos:pos + 4000]):
                parts.append(json.loads(recognizer.Result())["text"])
        parts.append(json.loads(recognizer.FinalResult())["text"])
        question = "".join(parts).replace(" ", "").strip()
        answer = "请再说一遍。"
        if question:
            payload = {
                "model": self.model, "stream": False,
                "messages": [
                    {"role": "system", "content": "用一句十五字以内的简体中文口头回答。"},
                    {"role": "user", "content": question},
                ],
                "options": {"num_predict": 48},
            }
            req = urllib.request.Request("http://127.0.0.1:11434/api/chat",
                                         data=json.dumps(payload).encode(),
                                         headers={"Content-Type": "application/json"})
            with self.client.open(req, timeout=60) as response:
                generated = json.load(response)["message"]["content"].strip()
            answer = generated[:32] or answer
        buffer = io.BytesIO()
        with wave.open(buffer, "wb") as target:
            self.voice.synthesize_wav(answer, target)
        buffer.seek(0)
        with wave.open(buffer, "rb") as wav:
            if wav.getnchannels() != 1 or wav.getsampwidth() != 2:
                raise ValueError("Expected mono, 16-bit synthesized WAV")
            return mono_16k(wav.readframes(wav.getnframes()), wav.getframerate())
