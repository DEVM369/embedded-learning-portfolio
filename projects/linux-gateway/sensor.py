"""Local Modbus/TCP sensor fixture; one connection per poll."""
import argparse
import socketserver
import struct
from itertools import cycle

from modbus import read_exact


class Sensor(socketserver.BaseRequestHandler):
    def handle(self):
        self.request.settimeout(2)
        try:
            tid, protocol, length, unit = struct.unpack(
                ">HHHB", read_exact(self.request.recv, 7))
            if protocol != 0 or length != 6 or unit != 1:
                return
            function, address, count = struct.unpack(">BHH", read_exact(self.request.recv, 5))
            if function != 3:
                response = bytes((function | 0x80, 1))
            elif (address, count) != (0, 1):
                response = b"\x83\x02"
            else:
                response = struct.pack(">BBh", 3, 2, next(self.server.temperatures))
            header = struct.pack(">HHHB", tid, 0, len(response) + 1, unit)
            self.request.sendall(header + response)
        except OSError:
            return


def make_sensor(port):
    server = socketserver.TCPServer(("127.0.0.1", port), Sensor)
    server.temperatures = cycle((235, -50, 261))
    return server


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=15020)
    args = parser.parse_args()
    with make_sensor(args.port) as server:
        print(f"Sensor at 127.0.0.1:{server.server_address[1]}", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
