"""Require exact normal model/key evidence before comparing a type-0 tail."""
from collections import Counter
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type0_contact_cohort as cohort


class RetailType0ContactCohortTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = json.loads((cohort.s.MAPS/"gg4e08-type0-contact-cohort.json").read_bytes())

    def test_complete_normal_census_and_exact_alternate_refusals(self):
        atlas = cohort.s.read_metadata(cohort.s.MAPS/"gg4e08-type0-roster.json", cohort.PRIOR["gg4e08-type0-roster.json"])
        normals, alternates = cohort.selection(atlas)
        exact = lambda row: (int(row["borg"][-4:], 16), row["key"])
        self.assertEqual({exact(row) for row in self.proof["cases"]}, set(normals))
        self.assertEqual({(*exact(row), row["spec_record"]) for row in self.proof["alternate_spec_refusals"]}, set(alternates))
        self.assertEqual((self.proof["replayed_models"], self.proof["replayed_model_keys"]), (25, 31))
        self.assertEqual(len(self.proof["cases"]), 31)
        self.assertEqual(self.proof["prior_receipts"], cohort.PRIOR)

    def test_only_fresh_contact_stops_and_returns(self):
        cases = self.proof["cases"]
        self.assertEqual(Counter(row["reaction_mode"] for row in cases), {0: 4, 2: 24, 4: 3})
        self.assertEqual({row["cases"][2]["damage"] for row in cases}, {4, 8, 17, 26, 44})
        for row in cases:
            miss, duplicate, hit = row["cases"]
            for control in (miss, duplicate):
                self.assertEqual((control["damage"], control["token_cursor"], control["carrier_return_followup"]), (0, 0, None))
            self.assertEqual((hit["token_cursor"], hit["shape_return_followup"], hit["carrier_return_followup"]), (1, 1, 3))
            self.assertEqual(hit["receiver_hp"], 180-hit["damage"])

    def test_short_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "report extent"):
            cohort.decode("", self.proof["cases"])
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                cohort.export(None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
