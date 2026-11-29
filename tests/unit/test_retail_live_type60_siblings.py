"""Guard the scope of the matched source paths and independent signed results."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_type60_siblings as siblings


class RetailLiveType60SiblingsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((siblings.s.MAPS/"gg4e08-live-type60-siblings.json").read_bytes())

    def test_each_key_keeps_its_own_signed_result(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], siblings.PRIOR)
        self.assertEqual((r["matched_launches"], r["matched_powered_visits"], r["matched_contact_root_cuts"],
                          r["matched_size_visits"]), (12, 100, 8, 756))
        for row, (model, key, steps) in zip(r["cases"], siblings.cohort.MODELS, strict=True):
            self.assertEqual((row["caster"], row["key"], row["signed_steps"]), ("gg4e08:"+model, key, steps))
            self.assertEqual(row["effect_selector"], 2 if steps<0 else 1)
            miss, grounded, jumping = row["cases"]
            self.assertEqual([q["release_visit"] for q in (miss, grounded, jumping)], [19, 30, 30])
            self.assertIsNone(miss["size_contact"])
            self.assertEqual([(q["size_contact"]["visit"], q["size_contact"]["size_delta"]) for q in (grounded, jumping)],
                             [(36, steps), (41, steps)])
            self.assertTrue(all(not q["size_contact"]["recipient_effect_allocated"] for q in (grounded, jumping)))

    def test_bounded_signed_rows_and_existing_output_refusal(self):
        signed = siblings.d.Report("size: -2\n", 1)
        self.assertEqual(signed.take("size", (), "i"), (-2,))
        with self.assertRaisesRegex(ValueError, "report extent"):
            siblings.decode("", 1, "3F4F5C29", [])
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                siblings.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
