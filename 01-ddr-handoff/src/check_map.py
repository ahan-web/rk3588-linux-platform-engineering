"""Compare synthetic block intervals for the loader used at boot."""

import argparse
import json
from pathlib import Path


def covered(span, regions):
    cursor, end = span
    for low, high in sorted(regions):
        if low > cursor:
            break
        cursor = max(cursor, high)
        if cursor >= end:
            return True
    return False


def check(data):
    declared = data["declared"]
    accessible = data["accessible"]
    requests = data["requests"]
    for name in ("declared", "accessible", "requests"):
        if not data[name]:
            raise ValueError(f"missing {name}")
        for low, high in data[name]:
            if type(low) is not int or type(high) is not int or not 0 <= low < high:
                raise ValueError(f"invalid {name} interval")

    errors = []
    for low, high in requests:
        for name, regions in (("declared", declared), ("accessible", accessible)):
            if not covered((low, high), regions):
                errors.append(f"request [{low}, {high}) outside {name} map")
    for span in declared:
        if not covered(span, accessible):
            errors.append(f"declared bank [{span[0]}, {span[1]}) includes inaccessible blocks")
    for span in accessible:
        if not covered(span, declared):
            errors.append(f"usable bank [{span[0]}, {span[1]}) partly or fully excluded")
    return errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    data = json.loads(parser.parse_args().fixture.read_text(encoding="utf-8"))
    print(f"writer={data['writer_loader']} next boot={data['boot_loader']}")
    try:
        errors = check(data)
    except ValueError as error:
        parser.error(str(error))
    if errors:
        print(*errors, sep="\n")
        return 1
    print("Maps agree and all requests fit.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
