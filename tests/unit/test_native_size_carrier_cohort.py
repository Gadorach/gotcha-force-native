"""Guard the signed-size and expiry claims against the pinned receipts."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_size_carrier_cohort as cohort


class NativeSizeCarrierCohortTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = json.loads((cohort.s.MAPS/"gg4e08-native-size-carrier-cohort.json").read_bytes())

    def test_four_native_lease_expiries_separate_from_return_and_masks(self):
        self.assertEqual(self.proof["prior_receipts"], cohort.PRIOR)
        self.assertEqual(len(self.proof["normal_actors"]), 5)
        cases = self.proof["installed_cases"]
        self.assertEqual(len(cases), 8)
        for live, mask, steps, neutral, floor in zip(cases[::2], cases[1::2], (1, -1, 2, -2), (944, 939, 952, 941),
                                                     (92, 105, 92, 105), strict=True):
            self.assertEqual((live["case"], mask["case"]), ("allowed", "masked"))
            self.assertEqual((live["size_steps"], live["expiry_visit"], live["neutral_return_visit"],
                              live["first_lower_ground_visit"]), (steps, 936, neutral, floor))
            self.assertEqual(live["expiry_visit"]-live["contact_visit"], 900)
            self.assertEqual(live["carrier_return_visit"]-live["contact_visit"], 3)
            self.assertIsNone(mask["expiry_visit"])
            self.assertEqual((mask["target_scale"], mask["first_lower_ground_visit"]), (cohort.ONE, 105))
            self.assertEqual(live["terminal_root"], mask["terminal_root"])

    def test_existing_output_and_short_report_refuse(self):
        with self.assertRaisesRegex(ValueError, "report extent"):
            cohort.decoder("installed-size-cohort: incomplete\n", {})
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                cohort.export(None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
