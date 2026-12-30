"""Evaluate execution and return independently in a synthetic boot record."""

import argparse
import json
from pathlib import Path


def evaluate(record):
    before = record["before"]
    trial = record["during"]
    after = record["after"]
    if before["source"] != "installed" or before["kernel"] != "plain":
        raise ValueError("unknown starting kernel or source")
    digests = before["digests"]
    if set(digests) != {"image", "loader"} or not all(digests.values()):
        raise ValueError("incomplete baseline digests")

    execution = []
    if record["transfer"] != "complete":
        execution.append("transfer incomplete")
    if trial["source"] != "ram":
        execution.append("no RAM boot evidence")
    if trial["kernel"] != "instrumented":
        execution.append("test kernel unconfirmed")

    recovery = []
    for field in ("source", "kernel", "digests"):
        if after[field] != before[field]:
            recovery.append(f"changed {field}")
    for name in sorted(set(before["running"]) - set(after["running"])):
        recovery.append(f"missing service {name}")
    for name in sorted(set(after["failed"]) - set(before["failed"])):
        recovery.append(f"new failure {name}")
    return execution, recovery


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("record", type=Path)
    args = parser.parse_args()
    try:
        execution, recovery = evaluate(json.loads(args.record.read_text()))
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))
    for label, reasons in (("execution", execution), ("return", recovery)):
        print(label, ", ".join(reasons) or "confirmed")
    return int(bool(execution or recovery))


if __name__ == "__main__":
    raise SystemExit(main())
