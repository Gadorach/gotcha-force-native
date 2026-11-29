"""Guard the ordinary B stock, hit, shape and carrier boundaries."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_b_carrier as carrier


class RetailLiveBCarrierTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((carrier.s.MAPS/"gg4e08-live-b-carrier.json").read_bytes())

    def test_both_refusals_leave_the_same_paid_stock_schedule(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], carrier.PRIOR)
        self.assertEqual((r["matched_stock_world_visits"], r["paid_requests"], r["admitted_hits"]), (2040, 6, 2))
        for pilot, cue, refill in zip(r["pilots"], (23, 21), ([323], []), strict=True):
            no_carrier, no_shape, admitted = pilot["cases"]
            self.assertEqual(pilot["refill_visits"], refill)
            self.assertEqual([case["paid_visit"] for case in pilot["cases"]], [cue]*3)
            self.assertEqual(no_carrier["ending_stock"], admitted["ending_stock"])
            self.assertEqual(no_shape["ending_stock"], admitted["ending_stock"])
            self.assertEqual((no_carrier["carrier_and_descriptor_return_visit"], no_carrier["hp_requested"]), (None, 0))
            self.assertEqual((no_shape["carrier_and_descriptor_return_visit"], no_shape["hp_requested"]), (cue+2, 0))
            self.assertIsNone(no_shape["first_publication_visit"])

    def test_live_hit_is_not_the_shape_or_carrier_return(self):
        for pilot, hit in zip(self.receipt["pilots"], (49, 68), strict=True):
            r = pilot["cases"][2]
            self.assertEqual((r["accepted_hit_visit"], r["hp_requested"], r["shape_return_visit"]), (hit, 17, hit+1))
            self.assertEqual(r["carrier_and_descriptor_return_visit"]-hit, self.receipt["native_opt_in_slot_return_interval"])
            samples = {s["visit"]: s for s in r["samples"]}
            self.assertEqual((samples[hit]["contact_flag"], samples[hit]["published_attacks"]), (16, 1))
            self.assertEqual((samples[hit+1]["free_shapes"], samples[hit+1]["free_carriers"]), (1, 0))
            self.assertEqual((samples[hit+3]["free_shapes"], samples[hit+3]["free_carriers"]), (1, 1))
            self.assertEqual(samples[hit+3]["receiver_hp"], 163)

    def test_incomplete_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "opening scope"):
            carrier.decode("", 1, [])
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                carrier.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
