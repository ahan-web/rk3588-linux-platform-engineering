import json
import unittest
from pathlib import Path

from src.check_host_restore import check


def fixture(name):
    path = Path(__file__).resolve().parents[1] / "fixtures" / (name + ".json")
    return json.loads(path.read_text(encoding="utf-8"))


class EvidenceTests(unittest.TestCase):
    def test_renewal(self):
        self.assertEqual(check(fixture("renewal")),
                         "PASS device=complete, host=restored, lease=new")

    def test_first_lease_and_unchanged_lease(self):
        for prior in (None, "new"):
            data = fixture("renewal")
            data["before"]["radio"]["lease"] = prior
            self.assertIn("host=restored", check(data))

    def test_host_failures(self):
        for case, reason in (("active", "blocked: owner still active"),
                             ("residual", "failed: temporary setting"),
                             ("policy_lost", "failed: expected dynamic policy"),
                             ("unrelated", "failed: unrelated adapter")):
            with self.subTest(case=case), self.assertRaisesRegex(
                    ValueError, "device=complete, host=" + reason):
                check(fixture(case))

    def test_foreign_record(self):
        for field in ("owner", "adapter"):
            data = fixture("renewal")
            data["journal"][field] = "other"
            with self.assertRaisesRegex(ValueError, "foreign recovery"):
                check(data)

    def test_lock_order(self):
        for history in (["restore"], ["lock", "restore", "restore", "unlock"]):
            with self.assertRaisesRegex(ValueError, "one locked restore"):
                check({**fixture("renewal"), "history": history})

    def test_missing_lease_and_wrong_policy(self):
        for field, value, reason in (("lease", None, "no lease"),
                                     ("policy", "fixed", "dynamic policy")):
            data = fixture("renewal")
            data["after"]["radio"][field] = value
            with self.assertRaisesRegex(ValueError, reason):
                check(data)

    def test_device_failure_survives_cleanup(self):
        with self.assertRaisesRegex(ValueError, "device=failed, host=restored"):
            check({**fixture("renewal"), "installed": False})
