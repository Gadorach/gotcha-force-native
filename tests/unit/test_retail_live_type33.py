"""Guard the independent return clocks in the funded live type-33 receipt."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_type33 as fx


class RetailLiveType33Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((fx.s.MAPS/"gg4e08-live-type33.json").read_bytes())

    def test_hiding_is_not_resource_return_or_lease_expiry(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], fx.PRIOR)
        self.assertEqual(r["returning_visits_compared"], 222)
        for case in r["cases"]:
            rows = {row["visit"]: row for row in case["samples"]}
            start, opened, hidden, retired = (rows[i] for i in (
                case["hit_visit"], case["anchor"]["visit"], case["hidden_visit"], case["return_visit"]))
            self.assertFalse(start["heap_parts_retained"])
            self.assertTrue(opened["heap_parts_retained"])
            self.assertEqual(case["return_visit"]-case["carrier_return_visit"], 29)
            self.assertEqual((hidden["phase"], hidden["draw_enabled"], hidden["effect_cell_free"]), (3, False, False))
            self.assertTrue(hidden["heap_parts_retained"])
            self.assertTrue(retired["effect_cell_free"])
            self.assertFalse(retired["heap_parts_retained"])
            self.assertEqual(retired["free_part_wrappers"], hidden["free_part_wrappers"]+1)
            self.assertEqual(retired["free_descriptors"], hidden["free_descriptors"]+3)
            self.assertEqual(retired["receiver_size_lease"], 868)

    def test_models_and_socket_are_owned_by_the_effect(self):
        for case in self.receipt["cases"]:
            rows = {row["visit"]: row for row in case["samples"]}
            opened = rows[case["anchor"]["visit"]]
            wave = rows[case["second_wave_visit"]]
            self.assertEqual(opened["parts"], [{"record": 12, "age": 0, "life": 15}, None, None])
            self.assertEqual([p["record"] for p in wave["parts"]], [12, 13, 13])
            self.assertEqual([p["age"] for p in wave["parts"]], [15, 1, 1])
            self.assertEqual(wave["playing_mask"], 6)
            self.assertEqual(case["anchor"]["joint"], 1)
            self.assertEqual(case["anchor"]["local_offset"], [fx.d.ZERO, fx.d.bits(20), fx.d.ZERO])
            self.assertEqual(case["anchor"]["scale"], fx.d.bits(1.05))

    def test_short_world_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "missing returning world visits"):
            fx.split("type33-visit: incomplete\n")
        with self.assertRaisesRegex(ValueError, "contact allocation did not match"):
            fx.split("live-size-hit: 1 36 8002F1D8 0 8002F848 1 1 0 8002C5D0 1 1 3F800000 3F800000\n", funded=True)
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already-there"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                fx.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
