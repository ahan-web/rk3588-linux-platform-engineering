"""Check one synthetic camera graph and its frame contract."""

import argparse
import json
from pathlib import Path


def select(graph, frame):
    links = {(a, b) for a, b, active in graph["links"] if active is True}
    if ("sensor", "isp") not in links:
        raise ValueError("missing sensor link")
    main = [o for o in graph["outputs"]
            if o["role"] == "main" and ("isp", o["port"]) in links]
    if not main:
        raise ValueError("missing main link")
    if frame["format"] != "Y8":
        raise ValueError("unsupported frame format")
    choices = [o for o in main if o["format"] == frame["format"]]
    if not choices:
        raise ValueError("unsupported output format")
    if len(choices) > 1:
        raise ValueError("ambiguous main output")
    if graph["profiles"] != {"overlay": "grid-day"}:
        raise ValueError("expected one grid-day profile in overlay")

    for key in ("id", "timestamp", "width", "height", "stride"):
        if type(frame[key]) is not int or frame[key] < 0:
            raise ValueError(f"invalid {key}")
    if (frame["clock"], frame["range"], frame["release"]) != (
            "monotonic-us", "full", "after-last-read"):
        raise ValueError("unexpected clock, range or release rule")
    rows = frame["grid"]
    if not 0 < frame["width"] <= frame["stride"]:
        raise ValueError("invalid width or stride")
    if not rows or len(rows) != frame["height"] or any(
            len(row) != frame["stride"] for row in rows):
        raise ValueError("grid does not match layout")
    if any(type(v) is not int or not 0 <= v <= 255 for row in rows for v in row):
        raise ValueError("invalid byte")
    return choices[0]["node"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("graph", type=Path)
    parser.add_argument("frame", type=Path)
    args = parser.parse_args()
    try:
        frame = json.loads(args.frame.read_text())
        node = select(json.loads(args.graph.read_text()), frame)
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))
    print(f"main node={node} frame={frame['id']} release={frame['release']}")


if __name__ == "__main__":
    main()
