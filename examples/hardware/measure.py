"""Read a two-column digital edge export and measure complete high pulses."""
import argparse
import csv
from pathlib import Path


def periods(rows):
    rising = falling = last_time = previous = None
    for row in rows:
        t, level = float(row["time_us"]), int(row["level"])
        if level not in (0, 1) or (last_time is not None and t <= last_time):
            raise ValueError("levels must be 0/1 and times strictly increasing")
        if previous == 0 and level == 1:
            if rising is not None and falling is not None:
                yield t - rising, falling - rising
            rising, falling = t, None
        elif previous == 1 and level == 0 and rising is not None:
            falling = t
        previous, last_time = level, t


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csv", nargs="?", type=Path, default=Path(__file__).with_name("capture.csv"))
    args = parser.parse_args()
    with args.csv.open(newline="") as file:
        for period, high in periods(csv.DictReader(file)):
            print(f"{period:g} us  {1e6/period:g} Hz  {100*high/period:g}%")
