"""Scope the shared p125 cue without conflating its normal factory keys."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_b_p125 as study


class RetailLiveBP125Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((study.s.MAPS/"gg4e08-live-b-p125.json").read_bytes())

    def test_shared_timeline_keeps_distinct_normal_keys_and_steering(self):
        r = self.report
        self.assertEqual(r["prior_receipts"], study.PRIOR)
        self.assertEqual((r["controller_profile"], r["stock_debit_site"]), ("p125", "80079C8C"))
        self.assertEqual((r["matched_stock_world_visits"], r["paid_requests"], r["admitted_hits"]), (3060, 9, 3))
        self.assertEqual([(p["borg"], p["key"], p["factory_site"], p["static_steering_operand"]) for p in r["pilots"]],
                         [("gg4e08:0900", 24, "80079CC8", 1), ("gg4e08:0908", 99, "80079CD8", 1),
                          ("gg4e08:090d", 100, "80079CE8", 2)])
        self.assertEqual(len({p["source_report_sha256"] for p in r["pilots"]}), 3)
        for p in r["pilots"]:
            refused, no_shape, hit = p["cases"]
            self.assertEqual(p["refill_visits"], [])
            self.assertEqual([c["ending_stock"] for c in p["cases"]], [[9, 10, "00000000"]]*3)
            self.assertIsNone(refused["carrier_and_descriptor_return_visit"])
            self.assertEqual((no_shape["carrier_and_descriptor_return_visit"], no_shape["hp_requested"]), (21, 0))
            self.assertEqual((hit["accepted_hit_visit"], hit["hp_requested"], hit["shape_return_visit"],
                              hit["carrier_and_descriptor_return_visit"]), (41, 17, 42, 44))
            self.assertEqual(p["cases"], r["pilots"][0]["cases"])

    def test_normalization_is_identity_only_and_output_refuses_overwrite(self):
        pilot = study.INLETS[0]
        report = "stock-open: 0900 remaining fields\n"+("stock-call: 3 80079CC8 snapshot\n"*3)+"bullet-visit: 80079CC8\n"
        self.assertEqual(study.normalized_report(report, pilot), "stock-open: MODEL remaining fields\n"+
                         "stock-call: 3 FACTORY snapshot\n"*3+"bullet-visit: 80079CC8\n")
        with self.assertRaisesRegex(ValueError, "identity rows"):
            study.normalized_report(report, study.INLETS[1])
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                study.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
