"""Advance a single-core, fixed-priority schedule by one tick at a time."""
from collections import deque


def simulate(consumer_cost, capacity=2):
    # Higher-priority sampler occupies ticks 0,4,...; consumer can run in all other slots.
    pending = deque()
    work_left = 0
    active = None
    dropped = 0
    completed = []
    for tick in range(20):
        if tick % 4 == 0:
            if len(pending) == capacity:
                dropped += 1
            else:
                pending.append(tick)
            actor = "sampler"
        else:
            if not work_left and pending:
                active = pending.popleft()
                work_left = consumer_cost
            actor = "consumer" if work_left else "idle"
            if work_left:
                work_left -= 1
                if work_left == 0:
                    completed.append((active, tick + 1))
        print(f"{tick:02} {actor:8} queued={list(pending)} remaining={work_left}")
    print(f"completed={completed}, dropped={dropped}")


if __name__ == "__main__":
    import argparse
    parser = argparse.ArgumentParser()
    parser.add_argument("--cost", type=int, default=2, choices=range(1, 13))
    simulate(parser.parse_args().cost)
