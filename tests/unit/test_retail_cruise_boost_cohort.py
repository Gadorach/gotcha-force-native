"""Pin the normal type-3 opt-in without admitting another movement body."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.analyze import retail_cruise_boost_cohort as cohort
from tools.extract import retail_borg_roster as roster


class CruiseBoostCohortTest(unittest.TestCase):
    def test_receipt_includes_a_partial_debit_and_a_grounded_exclusion(self):
        root = Path(__file__).resolve().parents[2]
        raw = (root/cohort.EVIDENCE).read_bytes()
        self.assertEqual(sha256(raw).hexdigest(), cohort.EVIDENCE_SHA256)
        data = json.loads(raw)
        self.assertEqual(data["source_native_matched_visits"], 1732)
        cases = {row["borg"]: row for row in data["cases"]}
        self.assertEqual(len(cases), 5)
        self.assertEqual(len({r["normalized_trace_sha256"] for r in cases.values() if r["debit"] == 50}), 1)
        self.assertFalse(cases["gg4e08:0d01"]["native_cruise_binding"])
        mu = cases["gg4e08:0f00"]
        self.assertEqual((mu["depleted"], mu["exit_visit"], mu["first_refill_funded_repress"]),
                         ({"visit": 167, "meter_before": 40, "meter_after": 0}, 168, 185))
        self.assertEqual({r["borg"] for r in cases.values() if r["native_cruise_binding"]},
                         {"gg4e08:0d04", "gg4e08:0d05", "gg4e08:0f00"})

    def test_binding_replaces_only_the_one_exact_normal_row(self):
        old = cohort.blue.row(cohort.blue.OLD)
        profile = b"variant=normal\nbody-record=0\nbody-motion=static-cruise\n"+old+b"move=keep\n"
        make_receipt = lambda: {"source_level": 1, "retail_behavior_verified": False, "native_cruise": cohort.blue.OLD}
        with patch.object(cohort, "verify_record") as verify:
            for key, route in cohort.BINDINGS.items():
                receipt = make_receipt()
                self.assertEqual(cohort.bind(key, "ok", b"record", profile, receipt, {}),
                                 profile.replace(old, cohort.blue.row(route.native_fields)))
                self.assertEqual(receipt["cruise_boost_cohort_test"]["source_boost_debit"], route.cost)
                verify.assert_called_with(route, "ok", b"record")
            for bad in (profile+old, profile.replace(b"normal", b"edited"), profile.replace(b"static-cruise", b"static-grounded")):
                receipt = make_receipt()
                with self.assertRaises(ValueError):
                    cohort.bind(0x0F00, "ok", b"record", bad, receipt, {})
                self.assertEqual(receipt, make_receipt())
        self.assertEqual(cohort.bind(0x0D01, None, None, profile, None, {}), profile)
        with self.assertRaises(ValueError):
            cohort.bind(0x0F00, "other-member", b"", profile, make_receipt(), {})

    def test_cli_preflight_and_exclusive_receipt_write(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"new"
            with self.assertRaisesRegex(ValueError, "--cruise-boost-cohort-test requires"):
                roster.convert(None, None, None, dest, cruise_boost_cohort_test=True)
            self.assertFalse(dest.exists())
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                cohort.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
