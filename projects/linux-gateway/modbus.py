"""Read one signed 16-bit holding register (function 03)."""
import socket
import struct
import time


def crc16(data):
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0xA001 if crc & 1 else 0)
    return crc.to_bytes(2, "little")


def read_exact(read, size):
    result = bytearray()
    while len(result) < size:
        part = read(size - len(result))
        if not part:
            raise OSError("incomplete response or timeout")
        result.extend(part)
    return bytes(result)


def value(pdu):
    if len(pdu) == 2 and pdu[0] == 0x83:
        raise ValueError(f"Modbus exception {pdu[1]}")
    if len(pdu) != 4 or pdu[:2] != b"\x03\x02":
        raise ValueError("expected one holding register")
    return int.from_bytes(pdu[2:], "big", signed=True)


def tcp_read(host, port, unit, register, timeout=2):
    # Each connection carries just one transaction with ID 1.
    request = struct.pack(">HHHBBHH", 1, 0, 6, unit, 3, register, 1)
    with socket.create_connection((host, port), timeout) as sock:
        sock.sendall(request)
        tid, protocol, length, response_unit = struct.unpack(
            ">HHHB", read_exact(sock.recv, 7))
        if (tid, protocol, response_unit) != (1, 0, unit) or length not in (3, 5):
            raise ValueError("unexpected transaction, unit or reply length")
        return value(read_exact(sock.recv, length - 1))


def rtu_read(port, unit, register):
    # One master and one outstanding request; 9600 bit/s, 8N1.
    request = struct.pack(">BBHH", unit, 3, register, 1)
    port.reset_input_buffer()
    time.sleep(0.005)  # More than 3.5 character times at 9600 bit/s.
    port.write(request + crc16(request))
    port.flush()
    header = read_exact(port.read, 2)
    if header == bytes((unit, 3)):
        rest = read_exact(port.read, 5)
    elif header == bytes((unit, 0x83)):
        rest = read_exact(port.read, 3)
    else:
        raise ValueError("unexpected RTU address or function")
    reply = header + rest
    if crc16(reply[:-2]) != reply[-2:]:
        raise ValueError("RTU CRC mismatch")
    return value(reply[1:-2])
