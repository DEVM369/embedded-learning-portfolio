import io
import json
from pathlib import Path
import sqlite3
import struct
import subprocess
import sys
import tempfile
import threading
import unittest
from unittest.mock import patch

from gateway import open_store, publish_pending, record
from modbus import crc16, read_exact, rtu_read, tcp_read
from sensor import make_sensor


class SerialFixture:
    def __init__(self, response):
        self.input = io.BytesIO(response)
        self.output = b""

    def reset_input_buffer(self):
        pass

    def write(self, data):
        self.output = data

    def flush(self):
        pass

    def read(self, size):
        return self.input.read(min(size, 2))


class GatewayTest(unittest.TestCase):
    def test_wire_and_database(self):
        with make_sensor(0) as sensor, tempfile.TemporaryDirectory() as folder:
            worker = threading.Thread(target=sensor.serve_forever)
            worker.start()
            try:
                port = sensor.server_address[1]
                store = Path(folder, "samples.sqlite3")
                run = subprocess.run(
                    [sys.executable, str(Path(__file__).with_name("gateway.py")), "--port",
                     str(port), "--db", str(store), "--interval", "0"], check=True,
                    capture_output=True, text=True, timeout=10)
                rows = [json.loads(line) for line in run.stdout.splitlines()]
                self.assertEqual([row["temp_c"] for row in rows], [23.5, -5.0, 26.1])
                with sqlite3.connect(store) as db:
                    self.assertEqual(db.execute("SELECT id,raw FROM samples ORDER BY id").fetchall(),
                                     [(1, 235), (2, -50), (3, 261)])
                db.close()
                with self.assertRaisesRegex(ValueError, "exception 2"):
                    tcp_read("127.0.0.1", port, 1, 99)
            finally:
                sensor.shutdown()
                worker.join()

    def test_rtu_bytes(self):
        self.assertEqual(crc16(bytes.fromhex("01 03 00 00 00 01")), bytes.fromhex("84 0a"))
        body = struct.pack(">BBBh", 1, 3, 2, -50)
        port = SerialFixture(body + crc16(body))
        self.assertEqual(rtu_read(port, 1, 0), -50)
        self.assertEqual(port.output.hex(), "010300000001840a")
        with self.assertRaisesRegex(ValueError, "CRC"):
            rtu_read(SerialFixture(body + b"\x00\x00"), 1, 0)
        with self.assertRaises(OSError):
            read_exact(io.BytesIO(b"X").read, 2)

    def test_backlog_retries(self):
        db = open_store(":memory:")
        self.addCleanup(db.close)
        record(db, 1, 235)
        with patch("gateway.subprocess.run", side_effect=OSError("offline")):
            with self.assertRaises(OSError):
                publish_pending(db, "localhost", "lab/test")
        self.assertEqual(db.execute("SELECT sent FROM samples").fetchone()[0], 0)
        with patch("gateway.subprocess.run") as send:
            publish_pending(db, "localhost", "lab/test")
            publish_pending(db, "localhost", "lab/test")
        self.assertEqual(send.call_count, 1)
        self.assertEqual(json.loads(send.call_args.kwargs["input"])["seq"], 1)
        self.assertEqual(db.execute("SELECT sent FROM samples").fetchone()[0], 1)


if __name__ == "__main__":
    unittest.main()
