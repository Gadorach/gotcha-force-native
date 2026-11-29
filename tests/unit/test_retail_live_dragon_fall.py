"""Guard each Dragon wing's observed contact without promoting it to native behavior."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_dragon_fall as fall


class RetailLiveDragonFallTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((fall.s.MAPS/"gg4e08-live-dragon-fall.json").read_bytes())

    def test_exact_normal_pairs_and_separate_hp_ledgers(self):
        report = self.report
        self.assertEqual(report["prior_receipts"], fall.PRIOR)
        self.assertEqual((report["receiver"], report["stage"], report["observed_world_visits"], report["accepted_hits"]),
                         ("gg4e08:000a", "st42", 4680, 12))
        self.assertEqual([(p["borg"], p["profile"]) for p in report["pilots"]], [(p.borg, p.profile) for p in fall.air.PILOTS])
        for p in report["pilots"]:
            record, power, amount, radius, z, alignments = fall.RECORDS[p["profile"]]
            source = p["source"]
            self.assertEqual((source["group"], source["raw_power"], source["source_amount_record"]), (6, power, f"{record:08X}"))
            self.assertEqual([(s["step"], s["joint"], s["radius"], s["local_z"]) for s in source["shapes"]],
                             [(10, 23, radius, z), (11, 26, radius, z)])
            self.assertEqual([c["layout"] for c in p["cases"]], list(fall.LAYOUTS))
            self.assertIsNone(p["cases"][0]["accepted_hit"])
            for c, step, (at, body) in zip(p["cases"][1:], fall.STEPS, alignments, strict=True):
                accepted = c["accepted_hit"]
                self.assertEqual((accepted["visit"], accepted["wing_step"], accepted["receiver_body_step"],
                                  accepted["source_amount_record"], accepted["token"]), (at, step, body, f"{record:08X}", 4))
                self.assertEqual([accepted[key] for key in ("requested_hp", "hp_removed", "credited_hp")], [amount]*3)
                self.assertEqual((accepted["hp_before"], accepted["hp_after"]), (180, 180-amount))

    def test_publication_token_contact_and_unlink_are_separate(self):
        for p in self.report["pilots"]:
            for i, case in enumerate(p["cases"]):
                contact = 199 if i else 194
                self.assertEqual(case["first_published_visit"], 141)
                self.assertEqual(case["token_changes"], [list(pair) for pair in fall.TOKENS])
                self.assertEqual((case["floor_contact_visit"], case["landing_unpublish_visit"]), (contact, contact+1))
                self.assertEqual([(s["visit"], s["owned_attack_shapes"], s["airborne_cache"], s["meter_after"])
                                  for s in case["landing_samples"]],
                                 [(contact, 2, 1, 8450), (contact+1, 0, 0, 8450), (contact+2, 0, 0, 10000)])
                initial_shapes = [(s["step"], s["kind"]) for s in case["shape_samples"] if s["visit"] < 143]
                self.assertEqual(initial_shapes, [(11, "sphere"), (10, "sphere"), (11, "swept-capsule"), (10, "swept-capsule")])

    def test_bounded_input_and_output_refusal(self):
        with self.assertRaisesRegex(ValueError, "malformed dragon-air-open"):
            fall.decode("", fall.air.PILOTS[0], 0)
        with self.assertRaisesRegex(ValueError, "report extent"):
            fall.decode("x"*55_001, fall.air.PILOTS[0], 0)
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                fall.export(None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
