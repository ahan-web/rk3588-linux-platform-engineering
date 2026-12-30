"""Classify supplied RX observations, keeping the first result on retry."""

import argparse
import csv
from pathlib import Path


def classify(row):
    issues = []
    for field in ("nic", "recheck"):
        if row.get(field) not in ("good", "bad"):
            issues.append(f"insufficient evidence: {field}")
    if not issues:
        if row["nic"] != row["recheck"]:
            issues.append(f"verdict mismatch: NIC {row['nic']}, recheck {row['recheck']}")
        elif row["recheck"] == "bad":
            issues.append("both checks reported bad")

    for field in ("original_to_copy", "copy_to_later"):
        if row.get(field) == "different":
            issues.append(f"bytes changed: {field}")
        elif row.get(field) != "same":
            issues.append(f"insufficient evidence: {field}")

    if row.get("retry") not in ("none", "recovered", "failed"):
        issues.append("insufficient evidence: retry")
    elif row["retry"] == "failed":
        issues.append("retry failed")
    return issues


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("fixture", type=Path)
    path = parser.parse_args().fixture
    with path.open(encoding="utf-8", newline="") as stream:
        rows = list(csv.DictReader(stream))
    if not rows:
        parser.error("no observations")
    failed = False
    for row in rows:
        issues = classify(row)
        result = " | ".join(issues) if issues else "checks good and bytes unchanged"
        print(f"{row.get('sample')}: {result} | retry={row.get('retry')}")
        if issues:
            failed = True
    return int(failed)


if __name__ == "__main__":
    raise SystemExit(main())
