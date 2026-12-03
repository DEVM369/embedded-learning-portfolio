"""Decode bytes at common serial-bus boundaries."""
def uart(byte):
    # 8N1; bit zero of data is sent first.
    return [0] + [(byte >> bit) & 1 for bit in range(8)] + [1]


def i2c_address_phase(address, read):
    if not 0 <= address <= 0x7f:
        raise ValueError("use a 7-bit address")
    on_wire = (address << 1) | int(read)
    return on_wire, f"{on_wire:08b}"


def winner(id_left, id_right):
    # Standard classic CAN data frames starting at the same time.
    for bit_index in range(10, -1, -1):
        a = (id_left >> bit_index) & 1
        b = (id_right >> bit_index) & 1
        if a != b:
            return (id_left if a == 0 else id_right), bit_index
    return None, None


def main():
    print("UART 0x53:", uart(0x53))
    for read in (False, True):
        addr, bits = i2c_address_phase(0x48, read)
        print(f"I2C 7-bit=0x48 wire=0x{addr:02X} bits={bits}; ninth clock: receiver ACK")
    # Mode 0: hold CS low for both bytes; model values sampled on rising edges.
    command, dummy = (0x80 | 0x0F, 0x00)
    received = (0x00, 0x42)
    print(f"SPI MOSI={command:02X} {dummy:02X}, MISO={received[0]:02X} {received[1]:02X}")
    index, bit = winner(0x123, 0x12B)
    print(f"CAN: 0x{index:03X} wins at ID bit {bit}")
    assert index == 0x123 and bit == 3


if __name__ == "__main__":
    main()
