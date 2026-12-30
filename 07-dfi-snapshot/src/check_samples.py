"""Sum raw interval counts and account for uncovered synthetic ticks."""

import argparse
import csv
from pathlib import Path


def summarize(lines):
    rows = csv.reader(lines)
    if next(rows, None) != "seq,start,end,valid,transition,a,b".split(","):
        raise ValueError("unexpected sample header")
    previous = None
    repeats = transitions = empty = 0
    covered = total_a = total_b = 0
    for row in rows:
        current = tuple(map(int, row))
        seq, start, end, valid, transition, a, b = current
        if min(current) < 0 or end <= start or valid > end - start or transition > 1:
            raise ValueError(f"invalid interval or counter at sequence {seq}")
        if previous is None:
            origin = start
        elif current == previous:
            repeats += 1
            continue
        elif seq == previous[0]:
            raise ValueError(f"conflicting reread at sequence {seq}")
        elif seq < previous[0] or start < previous[2]:
            raise ValueError("out of order or overlapping intervals")
        elif seq > previous[0] + 1 and start == previous[2]:
            raise ValueError("missing sequence without a time gap")
        previous = current
        if transition:
            transitions += 1
        elif valid == 0:
            empty += 1
        else:
            covered += valid
            total_a += a
            total_b += b
    if not covered:
        raise ValueError("no valid observation")
    return total_a, total_b, covered, previous[2] - origin, repeats, transitions, empty


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("samples", type=Path)
    args = parser.parse_args()
    try:
        with args.samples.open(newline="") as lines:
            a, b, covered, span, repeats, transitions, empty = summarize(lines)
    except (OSError, ValueError, csv.Error) as exc:
        parser.error(str(exc))
    print(f"raw A={a} B={b} coverage={covered}/{span} ({covered / span:.1%}) "
          f"unknown={span - covered} repeats={repeats} transitions={transitions} zero={empty}")


if __name__ == "__main__":
    main()
