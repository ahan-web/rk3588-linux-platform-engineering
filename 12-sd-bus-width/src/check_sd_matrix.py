"""Check synthetic evidence in one JSON file without changing the system."""

import argparse
import json
from itertools import product


def classify(row):
    stages = (("command", "ok", "failed"), ("read", "ok", "crc"),
              ("write", "ok", "failed"), ("hash", "match", "mismatch"))
    result = None
    for stage, success, failure in stages:
        value = row[stage]
        if result is not None:
            if value is not None:
                raise ValueError(f"{stage} recorded after stop")
        elif value is None:
            result = "untested" if stage == "command" else "incomplete"
        elif value == failure:
            result = "failed"
        elif value != success:
            raise ValueError(f"invalid {stage} outcome")
    return result or "passed"


def check(record):
    cards = record["cards"]
    if not cards or len(set(cards)) != len(cards):
        raise ValueError("empty or duplicate card list")
    pending = set(product(cards, ("wide", "narrow"), ("lower", "higher")))
    counts = dict.fromkeys(("passed", "failed", "untested", "incomplete"), 0)
    for row in record["rows"]:
        cell = (row["card"], row["width"], row["clock"])
        if cell not in pending:
            raise ValueError(f"duplicate or unexpected cell {cell}")
        pending.remove(cell)
        try:
            actual = classify(row)
        except ValueError as error:
            raise ValueError(f"{cell}: {error}") from error
        if actual != row["claim"]:
            raise ValueError(f"{cell}: evidence={actual}, claim={row['claim']}")
        counts[actual] += 1
    if pending:
        raise ValueError(f"missing cells: {sorted(pending)}")
    return "PASS consistent record: " + ", ".join(
        f"{name}={count}" for name, count in counts.items()
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=argparse.FileType("r", encoding="utf-8"))
    args = parser.parse_args()
    try:
        with args.fixture as data:
            result = check(json.load(data))
    except (ValueError, KeyError, TypeError) as error:
        parser.exit(1, f"FAIL {error}\n")
    print(result)


if __name__ == "__main__":
    main()
