"""Host-side checks for the exact HTTP and audio interfaces used by the board."""
from functools import partial
from http.server import HTTPServer
from pathlib import Path
import tempfile
import threading
import unittest
import urllib.error
import urllib.request

from dialogue import mono_16k
from voice import Assistant, FORMAT, Handler, load_wav, save_wav, tone


class VoiceTests(unittest.TestCase):
    def test_round_trip(self):
        with tempfile.TemporaryDirectory() as tmp:
            capture = Path(tmp) / "microphone.wav"
            assistant = Assistant([], 0.45, capture)
            with HTTPServer(("127.0.0.1", 0), partial(Handler, assistant=assistant)) as server:
                thread = threading.Thread(target=server.serve_forever)
                thread.start()
                try:
                    endpoint = f"http://127.0.0.1:{server.server_port}/turn"
                    client = urllib.request.build_opener(urllib.request.ProxyHandler({}))
                    pcm = tone(550)
                    headers = {"Content-Type": FORMAT}
                    request = urllib.request.Request(endpoint, data=pcm, headers=headers)
                    with client.open(request, timeout=5) as reply:
                        self.assertEqual(reply.read(), pcm)
                    self.assertEqual(load_wav(capture, 80000), pcm)
                    for data, media, code in [(b"x", FORMAT, 400), (b"x" * 80002, FORMAT, 400),
                                              (b"xx", "text/plain", 415)]:
                        request = urllib.request.Request(endpoint, data=data,
                                                         headers={"Content-Type": media})
                        with self.assertRaises(urllib.error.HTTPError) as failure:
                            client.open(request, timeout=5)
                        self.assertEqual(failure.exception.code, code)
                        failure.exception.close()
                finally:
                    server.shutdown()
                    thread.join()

    def test_command_selection(self):
        with tempfile.TemporaryDirectory() as tmp:
            call, answer = Path(tmp) / "call.wav", Path(tmp) / "answer.wav"
            save_wav(call, tone(550))
            save_wav(answer, tone(850))
            assistant = Assistant([(call, answer)], 0.45, None)
            self.assertEqual(assistant.turn(tone(550)), tone(850))
            self.assertEqual(assistant.turn(tone(1250)), tone(1250))
            self.assertEqual(assistant.turn(bytes(8000)), bytes(8000))

    def test_resampling(self):
        pcm = tone(550)
        self.assertEqual(mono_16k(pcm, 16000), pcm)
        self.assertEqual(len(mono_16k(pcm, 24000)), 2 * (4000 * 16000 // 24000))


if __name__ == "__main__":
    unittest.main()
