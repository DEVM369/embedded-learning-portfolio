"""Calculate observable quantities on a small MCU board. Run python bench.py."""
from math import exp, isclose


def divider(supply, upper, lower, meter=float("inf")):
    # Meter resistance is in parallel with the lower resistor.
    effective = 1 / (1 / lower + 1 / meter)
    return supply * effective / (upper + effective)


def charge(supply, resistance, capacitance, seconds):
    return supply * (1 - exp(-seconds / (resistance * capacitance)))


def high_speed_timer(clock, prescaler, reload, compare):
    ticks = reload + 1
    hz = clock / ((prescaler + 1) * ticks)
    return hz, compare / ticks


def sar(code_bits, voltage, reference):
    full_scale = (1 << code_bits) - 1
    return round(max(0, min(1, voltage / reference)) * full_scale)


def full_adder(a, b, carry):
    both_differ = a ^ b
    return both_differ ^ carry, (a & b) | (both_differ & carry)


def latched_count(enable_by_edge, modulus):
    q = 0
    values = []
    for enable in enable_by_edge:
        if enable:
            q = (q + 1) % modulus
        values.append(q)
    return values


def net_mismatches(expected, routed):
    # Compare named pads. An unexpected net and an unconnected pad are different findings.
    return [(pad, net, routed.get(pad)) for pad, net in expected.items()
            if routed.get(pad) != net]


def main():
    ideal = divider(3.3, 10_000, 10_000)
    loaded = divider(3.3, 10_000, 10_000, 10_000)
    v_tau = charge(3.3, 10_000, 1e-6, 0.010)
    print(f"divider: open={ideal:.2f} V, loaded={loaded:.2f} V; RC(10 ms)={v_tau:.3f} V")
    print("LED current (3.3 V, Vf=2 V, R=330 ohm):", round(1000 * (3.3 - 2) / 330, 2), "mA")
    assert isclose(loaded, 1.1) and 2.08 < v_tau < 2.09
    print("A B Cin | S Cout")
    for a in range(2):
        for b in range(2):
            for carry in range(2):
                result, out = full_adder(a, b, carry)
                print(a, b, carry, "|", result, out)
                assert a + b + carry == result + 2 * out
    trace = latched_count([1, 0, 1, 1, 1], 4)
    print("counter after each edge:", trace)
    assert trace == [1, 1, 2, 3, 0]
    expected = {"U1.VDD": "3V3", "U1.GND": "GND", "J1.TX": "MCU_RX", "TP1": "3V3"}
    routed = {"U1.VDD": "3V3", "U1.GND": "GND", "J1.TX": "MCU_TX"}
    print("pad / expected / actual:", net_mismatches(expected, routed))
    assert len(net_mismatches(expected, routed)) == 2
    freq, duty = high_speed_timer(72_000_000, 71, 999, 250)
    print(f"PWM: {freq:.0f} Hz, {duty:.0%}; ADC(1.65 V)={sar(12, 1.65, 3.3)}")
    assert (freq, duty) == (1000.0, 0.25)


if __name__ == "__main__":
    main()
