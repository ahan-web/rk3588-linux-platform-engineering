import json
import unittest
from pathlib import Path

from src.check_sd_matrix import check


def fixture(name):
    path = Path(__file__).resolve().parents[1] / "fixtures" / (name + ".json")
    return json.loads(path.read_text(encoding="utf-8"))


class EvidenceTests(unittest.TestCase):
    def test_counts_include_explicit_gaps(self):
        self.assertEqual(check(fixture("matrix")),
                         "PASS consistent record: passed=2, failed=4, "
                         "untested=2, incomplete=0")

    def test_impossible_write(self):
        with self.assertRaisesRegex(ValueError, "write recorded after stop"):
            check(fixture("unsafe_write"))

    def test_untested_is_not_success(self):
        with self.assertRaisesRegex(ValueError, "evidence=untested, claim=passed"):
            check(fixture("false_pass"))

    def test_missing_and_duplicate_rows(self):
        data = fixture("matrix")
        data["rows"].pop()
        with self.assertRaisesRegex(ValueError, "missing cells"):
            check(data)
        data["rows"].append(data["rows"][0])
        with self.assertRaisesRegex(ValueError, "duplicate"):
            check(data)

    def test_missing_verification(self):
        data = fixture("matrix")
        row = data["rows"][2]
        row["hash"] = None
        with self.assertRaisesRegex(ValueError, "incomplete, claim=passed"):
            check(data)
        row["claim"] = "incomplete"
        self.assertIn("incomplete=1", check(data))

    def test_transfer_failures(self):
        for edits in (dict(command="failed", read=None, write=None, hash=None),
                      dict(write="failed", hash=None), dict(hash="mismatch")):
            data = fixture("matrix")
            data["rows"][2].update(edits)
            with self.subTest(edits=edits), self.assertRaisesRegex(
                    ValueError, "evidence=failed, claim=passed"):
                check(data)

    def test_invalid_outcome(self):
        data = fixture("matrix")
        data["rows"][0]["read"] = "other"
        with self.assertRaisesRegex(ValueError, "invalid read"):
            check(data)
