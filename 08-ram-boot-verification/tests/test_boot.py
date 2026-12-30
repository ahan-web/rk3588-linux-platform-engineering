import json
import unittest
from pathlib import Path

from src.check_boot_evidence import evaluate


def read(name):
    return json.loads(Path("fixtures", name + ".json").read_text())


class BootTests(unittest.TestCase):
    def test_return_with_known_failure(self):
        self.assertEqual(evaluate(read("restored")), ([], []))

    def test_aborted_transfer_can_still_return(self):
        run, recovery = evaluate(read("interrupted"))
        self.assertIn("transfer incomplete", run)
        self.assertEqual(recovery, [])

    def test_completion_alone_is_insufficient(self):
        self.assertEqual(evaluate(read("baseline")),
                         (["no RAM boot evidence", "test kernel unconfirmed"], []))

    def test_service_and_digest_are_separate(self):
        self.assertEqual(evaluate(read("missing")), ([], ["missing service display"]))
        self.assertEqual(evaluate(read("changed")), ([], ["changed digests"]))

    def test_each_boot_witness_matters(self):
        for field in ("source", "kernel"):
            record = read("restored")
            record["during"][field] = "unknown"
            record["after"][field] = "unknown"
            run, recovery = evaluate(record)
            self.assertEqual(len(run), 1)
            self.assertEqual(recovery, ["changed " + field])

    def test_new_failure(self):
        record = read("restored")
        record["after"]["failed"].append("preview")
        self.assertEqual(evaluate(record), ([], ["new failure preview"]))

    def test_missing_baseline_digest(self):
        record = read("restored")
        del record["before"]["digests"]["loader"]
        with self.assertRaisesRegex(ValueError, "baseline digests"):
            evaluate(record)
