"""Run one device event trace at a time; no external hardware is required."""
import argparse


def tracker():
    # Report only a valid fix. Most of the lifetime consists of sleep.
    budget = [(2, 35), (3, 70), (55, 0.08)]  # (seconds, mA)
    avg = sum(t * current for t, current in budget) / sum(t for t, _ in budget)
    for valid, age in [(False, 0), (True, 16), (True, 4)]:
        print(f"valid={valid} age={age}s:", "send" if valid and age <= 10 else "wait")
    print(f"average={avg:.2f} mA, ideal 1000 mAh lifetime={1000/avg:.1f} h")


def motor():
    # 12 rising edges per motor revolution, 30:1 reduction, 0.1 s sampling.
    dt, edges_per_turn, ratio, target = 0.1, 12, 30, 60
    duty = 0.0
    for pulses in (0, 24, 36, 36, 48):
        rpm = 60 * pulses / (dt * edges_per_turn * ratio)
        duty = min(1.0, max(0.0, duty + 0.004 * (target - rpm)))
        print(f"edges={pulses:2} output={rpm:4.0f} rpm duty={duty:.0%}")


def lock():
    # Grant from a verified input is consumed when motion begins.
    state = "idle"
    starts = 0
    for event in ("request", "timeout", "verified", "request", "verified",
                  "verified", "limit-switch", "verified"):
        if state == "idle" and event == "request":
            state = "verifying"
        elif state == "verifying" and event == "verified":
            state, starts = "moving", starts + 1
        elif event == "timeout" or (state == "moving" and event == "limit-switch"):
            state = "idle"
        print(f"{event:12} {state:10} drive_starts={starts}")
    assert starts == 1


def doorbell():
    # The control input is never queued behind media. Keep the latest two pictures.
    from collections import deque
    pictures = deque(maxlen=2)
    active = False
    for event in ("ring", "frame01", "frame02", "frame03", "hangup", "frame04"):
        if event == "ring":
            active = True
        elif event == "hangup":
            active = False
            pictures.clear()
        elif active:
            pictures.append(event)
        print(f"{event:8} active={active} pending={list(pictures)}")
    assert not pictures


def board():
    # Requirements determine these calibration points; ADC windows need measurement on each board.
    def classify(sample):
        if sample < 100:
            return "short"
        if sample < 1200:
            return "wet"
        if sample < 3500:
            return "dry"
        return "open"
    for adc in (0, 99, 100, 1199, 1200, 3499, 3500, 4095):
        print(f"adc={adc:4} -> {classify(adc)}")


if __name__ == "__main__":
    cases = {"tracker": tracker, "motor": motor, "lock": lock, "doorbell": doorbell, "board": board}
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("case", choices=cases)
    cases[parser.parse_args().case]()
