"""Guard the six additional exact type-4 meter and timing observations."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_dragon_air_cohort as cohort


class RetailDragonAirCohortTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((cohort.s.MAPS/"gg4e08-dragon-air-cohort.json").read_bytes())

    def test_exact_normal_profiles_use_two_cost_vectors(self):
        report = self.report
        self.assertEqual(report["prior_receipts"], cohort.PRIOR)
        self.assertEqual((report["movement_type"], report["resource_policy"], report["matched_resource_visits"], report["actual_debit_calls"]),
                         (4, 1, 4680, 555))
        self.assertEqual([(p["borg"], p["profile"]) for p in report["pilots"]], [(p.borg, p.profile) for p in cohort.PILOTS])
        expensive = {p["borg"] for p in report["pilots"] if p["meter_costs"] == [150, 50, 200, 25]}
        self.assertEqual(expensive, {"gg4e08:050f", "gg4e08:0512"})

    def test_contact_reset_and_refill_do_not_require_idle(self):
        for p in self.report["pilots"]:
            ground, fall, dash = p["cases"]
            self.assertEqual((ground["cost_calls_by_index"], ground["returned_idle"]), ([0, 0, 0, 0], 111))
            self.assertEqual(fall["first_static_contact"], 194)
            self.assertIsNone(fall["returned_idle"])
            self.assertEqual(fall["first_owned_attack_publication"], 159 if p["profile"] in ("p069", "p070") else 151)
            self.assertEqual(fall["refills"], [[196, 6950, 8950], [197, 8950, 10000]]
                             if p["profile"] in ("p074", "p075") else [[196, 8450, 10000]])
            self.assertIn([81, 16, 17], dash["phases"])
            self.assertEqual(dash["cost_calls_by_index"], [1, 3, 1, 16 if p["profile"] == "p070" else 31])
            self.assertEqual({phase[1] for phase in dash["phases"]} & {6}, {6} if p["profile"] in ("p069", "p070") else set())
            contact = dash["first_static_contact"]
            self.assertEqual((dash["refills"][0][0], dash["returned_idle"]), (contact+2, contact+112))
            self.assertIsNone(dash["first_owned_attack_publication"])

    def test_bounded_input_and_output_refusal(self):
        with self.assertRaisesRegex(ValueError, "malformed dragon-air-open"):
            cohort.decode("", cohort.PILOTS[0], [])
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                cohort.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
