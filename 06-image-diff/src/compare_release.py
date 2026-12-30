"""Compare synthetic release envelopes with a no-change control."""

import argparse
import json
from pathlib import Path


def unpack(item):
    box = item["package"]
    if set(item) != {"standalone", "package"} or set(box) != {"time", "payload"}:
        raise ValueError("unexpected envelope fields")
    if box["payload"] != item["standalone"]:
        raise ValueError("embedded payload differs from standalone")
    return json.loads(box["payload"])


def compare(base, control, candidate):
    initial = unpack(base)
    unpack(control)
    if control["standalone"] != base["standalone"]:
        raise ValueError("control changed the payload")
    result = unpack(candidate)
    if set(initial) != {"packages", "held", "overlays"} or set(result) != set(initial):
        raise ValueError("unexpected manifest fields")
    if "ruler" in initial["packages"]:
        raise ValueError("ruler already present")
    if result["packages"] != {**initial["packages"], "ruler": "lime"}:
        raise ValueError("only ruler=lime may be added")
    if result["held"] != initial["held"]:
        raise ValueError("held list changed")
    if result["overlays"] != initial["overlays"]:
        raise ValueError("overlay selection changed")
    return control["package"]["time"] != base["package"]["time"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("control", type=Path)
    parser.add_argument("candidate", type=Path)
    args = parser.parse_args()
    try:
        changed = compare(*(json.loads(p.read_text())
                            for p in (args.base, args.control, args.candidate)))
    except (OSError, ValueError, TypeError, KeyError) as exc:
        parser.error(str(exc))
    print(f"control time changed={changed}, addition=ruler:lime, payload matched")


if __name__ == "__main__":
    main()
