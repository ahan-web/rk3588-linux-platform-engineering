"""Check synthetic evidence in one JSON file without changing the system."""

import argparse
import json


def check(record):
    if record["target_ok"] is not True:
        raise ValueError("wrong installation target")
    if record["bundle_ok"] is not True:
        raise ValueError("bundle verification failed")

    names = record["requested"]
    if not names or len(set(names)) != len(names):
        raise ValueError("empty or duplicate request")
    held = set(record["holds_before"])
    before = record["before"]
    counts = []
    for stage, actions, holds in (("after", "applied", "holds_after"),
                                  ("retry", "reapplied", "holds_retry")):
        after = record[stage]
        if set(before) != set(names) or set(after) != set(names):
            raise ValueError(f"{stage}: incomplete or unexpected package list")
        if not set(before.values()) <= {"missing", "installed"}:
            raise ValueError(f"{stage}: unresolved initial state")
        needed = [name for name in names if before[name] == "missing"]
        if sorted(record[actions]) != sorted(needed):
            raise ValueError(f"{stage}: expected actions {needed}, got {record[actions]}")
        for name in names:
            if after[name] != "installed":
                raise ValueError(f"{stage}: {name} incomplete")
        if set(record[holds]) != held:
            raise ValueError(f"{stage}: package holds changed")
        counts.append(len(needed))
        before = after

    summary = f"packages complete, first={counts[0]}, retry={counts[1]}"
    saved = record["explicit_save"]
    # The system flag alone can be set while no time server is selected.
    if record["synchronized"] is not True or record["server_selected"] is not True:
        if saved is not False:
            raise ValueError(f"{summary}, unsafe explicit save")
        raise ValueError(f"{summary}, clock pending, save deferred")
    if saved is not True:
        raise ValueError(f"{summary}, explicit save missing")
    return f"PASS {summary}, synchronized save recorded"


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
