import csv
from pathlib import Path
import unittest

from src.classify_rx import classify


def load(name):
    with Path("fixtures", name + ".csv").open(encoding="utf-8", newline="") as stream:
        return next(csv.DictReader(stream))


class ReceiveTests(unittest.TestCase):
    def test_clean(self):
        self.assertEqual(classify(load("events")), [])

    def test_retry_keeps_first_mismatch(self):
        row = load("disagree")
        self.assertEqual(row["retry"], "recovered")
        self.assertEqual(classify(row), ["verdict mismatch: NIC good, recheck bad"])
        self.assertEqual(classify(dict(row, retry="none")), classify(row))

    def test_change_after_copy(self):
        self.assertEqual(classify(load("changed")), [
            "bytes changed: copy_to_later", "retry failed"
        ])

    def test_immediate_change(self):
        row = dict(load("events"), original_to_copy="different")
        self.assertEqual(classify(row), ["bytes changed: original_to_copy"])

    def test_missing_recheck(self):
        self.assertEqual(classify(load("incomplete")), ["insufficient evidence: recheck"])

    def test_partial_evidence_preserves_known_change(self):
        row = dict(load("incomplete"), copy_to_later="different")
        self.assertIn("bytes changed: copy_to_later", classify(row))

    def test_equal_bad_is_failure(self):
        row = dict(load("events"), nic="bad", recheck="bad")
        self.assertEqual(classify(row), ["both checks reported bad"])

    def test_unknown_observations(self):
        for field in ("nic", "recheck", "original_to_copy", "copy_to_later", "retry"):
            with self.subTest(field=field):
                row = dict(load("events"), **{field: "unknown"})
                self.assertIn(f"insufficient evidence: {field}", classify(row))

    def test_clean_bytes_without_nic_verdict_answer_nothing(self):
        self.assertEqual(classify(load("unmarked")), ["insufficient evidence: nic"])
