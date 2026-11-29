"""Scope the scheduled two-actor continuation without merging pair histories."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_rifle_team as study


class RetailLiveRifleTeamTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = json.loads((study.s.MAPS/"gg4e08-live-rifle-team.json").read_bytes())

    def test_all_six_keys_retain_one_identity_across_two_receivers(self):
        p = self.proof
        self.assertEqual(p["prior_receipts"], study.PRIOR)
        self.assertEqual((p["matched_stock_world_visits"], p["paid_debits"], p["factory_requests"]), (1760, 8, 12))
        for pilot, first_visit, second_visit in zip(p["pilots"], (55, 68, 55, 68), (58, 72, 58, 72), strict=True):
            ray, offset = pilot["cases"]
            keys = [r["key"] for r in pilot["ordered_requests"]]
            self.assertEqual((ray["paid_visit"], offset["paid_visit"]), (28, 28))
            self.assertEqual(ray["hp_calls"][:len(keys)], offset["hp_calls"])
            self.assertEqual([(r["visit"], r["receiver_seat"], r["token"], r["key"], r["hp_requested"]) for r in ray["hp_calls"]],
                             [(visit, seat, token+1, key, 8) for visit, seat in ((first_visit, 0), (second_visit, 2))
                              for token, key in enumerate(keys)])
            self.assertEqual(ray["samples"][-1]["credit"], 16*len(keys))
            self.assertEqual(offset["samples"][-1]["receiver_hp"][1], 180)

    def test_opening_and_output_refusals(self):
        with self.assertRaisesRegex(ValueError, "normal opening"):
            study.decode("", study.rifle.INLETS[0], True, [])
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                study.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
