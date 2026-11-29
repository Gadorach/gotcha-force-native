"""Guard the normal p076 range control and one-debit rifle fanout."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_b_p076 as study


class RetailLiveBP076Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((study.s.MAPS/"gg4e08-live-b-p076.json").read_bytes())

    def test_close_is_not_rifle_and_ordered_followup_uses_first_available_cell(self):
        r = self.report
        self.assertEqual(r["prior_receipts"], study.PRIOR)
        self.assertEqual((r["controller_profile"], r["matched_stock_world_visits"], r["paid_debits"], r["factory_requests"]),
                         ("p076", 2800, 12, 18))
        for p, keys in zip(r["pilots"], ([21], [51, 52], [62], [63, 64]), strict=True):
            self.assertEqual([c["key"] for c in p["ordered_requests"]], keys)
            close, dry, one, two = p["cases"]
            self.assertEqual((close["action_cuts"][0]["group"], close["paid_visit"], close["admitted_keys"]), (1, None, []))
            self.assertEqual((dry["action_cuts"][0]["group"], dry["paid_visit"], dry["admitted_keys"]), (0, 28, []))
            self.assertEqual([dry["hits"], one["admitted_keys"], two["admitted_keys"]], [[], keys[:1], keys])
            self.assertEqual([c["samples"][-1]["stock"] for c in (dry, one, two)], [[4, 5, "00000000"]]*3)
            self.assertEqual([h["cell_slot"] for h in two["hits"]], list(range(len(keys))))
            self.assertEqual([h["requested_hp"] for h in two["hits"]], [8]*len(keys))

    def test_each_hit_outlives_contact_publication_and_returns_later(self):
        for p in self.report["pilots"]:
            two = p["cases"][-1]
            hits = two["hits"]
            hit, off, returned = (68, 134, 162) if len(hits) == 2 else (55, 109, 144)
            self.assertEqual({h["visit"] for h in hits}, {hit})
            self.assertEqual((two["shape_return_visit"], two["carrier_and_descriptor_return_visit"]), (off, returned))
            sample = {r["visit"]: r for r in two["samples"]}
            self.assertEqual(sample[hit+1]["published_attacks"], len(hits))
            self.assertEqual(sample[off]["published_attacks"], 0)
            self.assertEqual((sample[returned]["free_carriers"], sample[returned]["receiver_hp"]), (2, 180-8*len(hits)))

    def test_report_and_output_refusal(self):
        with self.assertRaisesRegex(ValueError, "loaded normal opening"):
            study.decode("", study.INLETS[0], True, [])
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"existing"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                study.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
