"""Bare-metal timing, buffering, button debouncing and peripheral boundaries."""
from collections import deque


def eeprom_writes(start, data, page_size):
    while data:
        remaining = page_size - start % page_size
        chunk, data = data[:remaining], data[remaining:]
        yield start, chunk
        start += len(chunk)


def debounce(samples, threshold=3):
    previous, repeats, stable = 0, 0, 0
    for tick, raw in enumerate(samples):
        repeats = repeats + 1 if raw == previous else 1
        previous = raw
        if repeats >= threshold and raw != stable:
            stable = raw
            yield tick, stable


def capture_period(start, end):
    return (end - start) & 0xFFFF


def main():
    events = list(debounce([0, 1, 0, 1, 1, 1, 1, 0, 0, 0]))
    print("debounced (sample index, state):", events)
    assert events == [(5, 1), (9, 0)]
    ticks = capture_period(65530, 14)
    print(f"16-bit capture at 1 MHz: {ticks} us")
    assert ticks == 20
    # In classic 12T mode a 12 MHz 8051 advances timer by one tick per microsecond.
    print(f"8051 16-bit reload for 1 ms: 0x{(65536 - 1000):04X}")
    parts = list(eeprom_writes(14, b"ABCDEF", 16))
    print("EEPROM transactions:", parts)
    assert parts == [(14, b"AB"), (16, b"CDEF")]
    # DMA completes one half while the CPU is free to read the other half.
    samples = [100, 104, 96, 100, 196, 200, 204, 200]
    ready = deque([samples[:4], samples[4:]])
    while ready:
        block = ready.popleft()
        print(f"DMA block {block}: mean={sum(block) / len(block):.1f}")
    frame_samples = 16000 * 60 // 1000
    frame_bytes = frame_samples * 2
    print(f"PCM: {frame_samples} samples, {frame_bytes} bytes/60 ms; 3 frames={3*frame_bytes} bytes")
    active_ms, active_ma, sleep_ma = 40, 35, 0.08
    average = (active_ms * active_ma + (1000 - active_ms) * sleep_ma) / 1000
    print(f"average over 1 s = {average:.3f} mA")
    assert abs(average - 1.4768) < 1e-6


if __name__ == "__main__":
    main()
