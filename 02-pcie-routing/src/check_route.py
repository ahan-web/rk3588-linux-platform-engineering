"""Join synthetic endpoint wiring to enabled PCIe paths."""

import argparse
import csv
import json
from pathlib import Path


def check(wiring, tree):
    owners = {}
    routes = []
    errors = []
    if not wiring:
        return [], ["no endpoints"]
    for device in wiring:
        name, lane = device["device"], device["lane"]
        if lane in owners:
            errors.append(f"{lane} shared by {owners[lane]} and {name}")
        owners[lane] = name

    paths = {}
    for port, cfg in tree["controllers"].items():
        if not cfg["enabled"]:
            continue
        phy = cfg["phy"]
        lane = tree["phys"].get(phy)
        if lane is None:
            errors.append(f"{port} references unknown PHY {phy}")
            continue
        paths.setdefault(lane, []).append((port, phy, cfg["reset"]))

    for device in wiring:
        name, lane = device["device"], device["lane"]
        choices = paths.get(lane, [])
        if len(choices) != 1:
            errors.append(f"{name} on {lane}: {len(choices)} active paths")
            continue
        port, phy, reset = choices[0]
        if reset != device["reset"]:
            errors.append(f"{name} on {lane}: {port} reset {reset}, expected {device['reset']}")
            continue
        routes.append(f"{name} -> {lane} -> {phy} -> {port} (reset {reset})")
    return routes, errors


def read_inputs(wiring, tree):
    with wiring.open(encoding="utf-8", newline="") as rows:
        return list(csv.DictReader(rows)), json.loads(tree.read_text(encoding="utf-8"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wiring", type=Path)
    parser.add_argument("tree", type=Path)
    args = parser.parse_args()
    routes, errors = check(*read_inputs(args.wiring, args.tree))
    print(*(errors or routes), sep="\n")
    return int(bool(errors))


if __name__ == "__main__":
    raise SystemExit(main())
