"""Check synthetic evidence in one JSON file without changing the system."""

import argparse
import json


def check(record):
    journal = record["journal"]
    target = record["target"]
    device = "complete" if record["installed"] is True else "failed"
    summary = f"device={device}, host="
    if journal["owner"] != record["job"] or journal["adapter"] != target:
        raise ValueError(summary + "blocked: foreign recovery record")
    if journal["active"] is not False:
        raise ValueError(summary + "blocked: owner still active")
    if record["history"] != ["lock", "restore", "unlock"]:
        raise ValueError(summary + "unverified: expected one locked restore")

    before, after = record["before"], record["after"]
    if target not in before or set(before) != set(after):
        raise ValueError(summary + "failed: adapter inventory changed")
    if record["temporary_left"] is not False:
        raise ValueError(summary + "failed: temporary setting remains")
    for name in before:
        if name != target and before[name] != after[name]:
            raise ValueError(summary + f"failed: unrelated adapter changed ({name})")

    previous, current = before[target], after[target]
    if previous["policy"] != "dynamic" or current["policy"] != "dynamic":
        raise ValueError(summary + "failed: expected dynamic policy")
    lease = current["lease"]
    if not isinstance(lease, str) or not lease.strip():
        raise ValueError(summary + "failed: no lease")
    if device == "failed":
        raise ValueError(summary + "restored")
    return f"PASS {summary}restored, lease={lease}"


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
