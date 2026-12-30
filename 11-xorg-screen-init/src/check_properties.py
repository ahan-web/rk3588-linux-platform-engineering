"""Check synthetic evidence in one JSON file without changing the system."""

import argparse
import json


def collect(properties):
    pairs = []
    for item in properties:
        values = item["values"]
        if values is None or values == []:
            continue
        if not isinstance(values, list):
            raise ValueError("expected an array or null")
        pairs.append([item["name"], values[0]])
    return pairs


def check(record):
    properties = record["properties"]
    pairs = collect(properties)
    if pairs != record["expected"]:
        raise ValueError(f"output mismatch: collected {pairs}")
    expected = record["expected_package"]
    installed = record["installed_package"]
    if not expected or installed != expected:
        raise ValueError(f"package mismatch: expected {expected}, found {installed}")
    return (f"PASS collected={pairs}, skipped={len(properties) - len(pairs)}, "
            f"package={installed}")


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
