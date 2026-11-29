"""Guard the exact live fall contact and Cosmic receiver controls."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_dragon_fall_cohort as fall


class RetailDragonFallCohortTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((fall.s.MAPS/"gg4e08-dragon-fall-cohort.json").read_bytes())

    def test_normal_groups_and_two_wing_contacts(self):
        report = self.report
        self.assertEqual(report["prior_receipts"], fall.PRIOR)
        self.assertEqual((report["receiver"], report["observed_world_visits"], report["accepted_hits"]),
                         ("gg4e08:000a", 5200, 18))
        self.assertEqual([(p["borg"], p["profile"]) for p in report["pilots"]],
                         [(p.borg, p.profile) for p in fall.cohort.PILOTS])
        for pilot in report["pilots"]:
            bank = fall.BANKS[pilot["profile"]]
            self.assertEqual(pilot["source"]["group"], bank.group)
            self.assertEqual({s["radius"] for s in pilot["source"]["shapes"]}, {bank.radius})
            self.assertEqual(pilot["cases"][0]["accepted_hits"], [])
            self.assertEqual({h["wing_step"] for c in pilot["cases"] for h in c["accepted_hits"]}, set(bank.steps))
            for case in pilot["cases"]:
                contact = case["floor_contact_visit"]
                self.assertEqual(case["landing_unpublish_visit"], contact+1)
                self.assertEqual([s["owned_attack_shapes"] for s in case["landing_samples"]], [2, 0, 0])
                for h in case["accepted_hits"]:
                    self.assertEqual(h["requested_hp"], h["hp_before"]-h["hp_after"])
                    self.assertEqual(h["requested_hp"], h["hp_removed"])
                    self.assertEqual(h["hp_removed"], h["credited_hp"])

    def test_cosmic_jump_controls_keep_separate_lifetime_and_ledger(self):
        cosmic = next(p for p in self.report["pilots"] if p["profile"] == "p069")
        fall.verify_cosmic_controls(cosmic["cases"])
        _, right, left, neutral_right, neutral_left = cosmic["cases"]
        for active, neutral, wing in ((right, neutral_right, 5), (left, neutral_left, 4)):
            self.assertEqual([(h["visit"], h["token"], h["requested_hp"]) for h in active["accepted_hits"]],
                             [(185, 2, 44), (189, 3, 35), (190, 4, 22)])
            self.assertEqual({h["wing_step"] for h in active["accepted_hits"]}, {wing})
            self.assertEqual([(h["token"], h["requested_hp"]) for h in neutral["accepted_hits"]], [(4, 44)])
            for c, hp, tokens, credit in ((active, 79, [2, 3, 4], 101), (neutral, 136, [4, 0, 0], 44)):
                tail = c["receiver_samples"][-1]
                self.assertEqual((tail["visit"], tail["hp"], tail["tokens"], tail["owner_credit"]), (260, hp, tokens, credit))

    def test_refuses_existing_output(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                fall.export(None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
