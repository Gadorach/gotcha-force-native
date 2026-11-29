"""Do not conflate original launch, guidance cadence, or world publication."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type60_flight as flight


class RetailType60FlightTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((flight.s.MAPS/"gg4e08-type60-flight.json").read_bytes())

    def test_key_zero_uses_actual_joint_point_and_distinct_aim(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], flight.PRIOR)
        self.assertEqual((r["live_key"], r["static_row_count"], r["portable_launches"], r["portable_steps"]), (0, 4, 4, 31))
        miss, *locked = r["cases"]
        self.assertIsNone(miss["lock_descriptor"])
        self.assertEqual(miss["launch"]["fallback_joint"], 1)
        self.assertIsNone(miss["launch"]["aim_cache"])
        for case in locked:
            self.assertEqual(case["lock_descriptor"], 7)
            self.assertIsNone(case["launch"]["fallback_joint"])
            self.assertIsNotNone(case["launch"]["aim_cache"])
            self.assertNotEqual(case["launch"]["aim_cache"], case["steps"][1]["current_lock_centre"])
        for case in r["cases"]:
            self.assertEqual((case["launch"]["joint"], case["launch"]["local_point"], case["launch"]["life"],
                              case["launch"]["speed"]), (7, list(map(flight.d.bits, (-10, 0, 90))), 480, flight.d.bits(15)))

    def test_pre_step_speed_and_later_world_root_are_not_interchangeable(self):
        cases = self.receipt["cases"]
        self.assertEqual([[s["visit"] for s in c["steps"] if s["target_refresh"]] for c in cases],
                         [[], [32, 34, 36], [32, 34, 36, 38, 40], [32, 34, 36]])
        self.assertEqual([[s["visit"] for s in c["steps"] if s["root_after_motion"]!=s["world_root"]] for c in cases],
                         [[], [36], [41], [36]])
        for c in cases:
            self.assertEqual([flight.d.scalar(s["speed"]) for s in c["steps"]],
                             [min(15+5*i, 45) for i in range(1, len(c["steps"])+1)])
            for s in c["steps"]:
                if not s["target_refresh"]:
                    self.assertEqual(s["pre_turn_velocity"], s["displacement"])

    def test_output_overwrite_and_changed_world_trace_refused(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                flight.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
        with self.assertRaisesRegex(ValueError, "existing live world receipt"):
            flight.decode("cast-ledge-open: malformed\n", flight.ST03, "old-sha256", [], [])
