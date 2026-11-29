"""Guard exact scheduled metered movement without admitting Dragon combat."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_dragon_air as dragon


class RetailLiveDragonAirTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((dragon.s.MAPS/"gg4e08-live-dragon-air.json").read_bytes())

    def test_two_exact_normal_profiles_share_meter_not_motion(self):
        r = self.report
        self.assertEqual(r["prior_receipts"], dragon.PRIOR)
        self.assertEqual((r["matched_resource_visits"], r["actual_debit_calls"], r["movement_type"], r["resource_policy"]),
                         (4680, 570, 4, 1))
        self.assertEqual(r["meter_costs"], [100, 25, 200, 15])
        self.assertEqual(len({p["resource_and_phase_sha256"] for p in r["pilots"]}), 1)
        self.assertEqual([(p["borg"], p["profile"]) for p in r["pilots"]], [(p.borg, p.profile) for p in dragon.PILOTS])
        release = [next(row["root_y"] for row in p["cases"][1]["samples"] if row["visit"] == 111) for p in r["pilots"]]
        self.assertEqual(list(map(dragon.d.scalar, release)), [732.0]*3+[371.0]*3)

    def test_refill_follows_landing_and_publication_is_not_damage(self):
        for p in self.report["pilots"]:
            ground, plain, dash = p["cases"]
            self.assertEqual(ground["cost_calls_by_index"], [0, 0, 0, 0])
            self.assertEqual(ground["returned_idle"], 91)
            for q, calls, touch, refill, at_contact, shapes in (
                    (plain, [1, 58, 0, 0], 194, 196, 8450, 2),
                    (dash, [1, 3, 1, 31], 151, 153, 9160, 0)):
                self.assertEqual((q["cost_calls_by_index"], q["first_static_contact"], q["first_grounded_refill"]),
                                 (calls, touch, refill))
                self.assertIsNone(q["returned_idle"])
                samples = {s["visit"]: s for s in q["samples"]}
                self.assertEqual([samples[n]["meter_after"] for n in (touch, touch+1, refill)], [at_contact, at_contact, 10000])
                self.assertTrue(samples[touch+1]["previous_cache"])
                self.assertFalse(samples[touch+1]["airborne_cache"])
                self.assertEqual((samples[touch]["owned_attack_shapes"], samples[touch+1]["owned_attack_shapes"]), (shapes, 0))

    def test_bounded_report_and_no_overwrite(self):
        with self.assertRaisesRegex(ValueError, "malformed dragon-air-open"):
            dragon.decode("", dragon.PILOTS[0], [])
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                dragon.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
