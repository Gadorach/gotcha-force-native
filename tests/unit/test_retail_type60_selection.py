"""Guard the sampled passes, ranking operands and actual chosen receiver."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type60_selection as select


class RetailType60SelectionTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((select.s.MAPS/"gg4e08-type60-selection.json").read_bytes())

    def test_live_admission_keeps_broad_and_narrow_separate(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], select.PRIOR)
        self.assertEqual((r["live_key"], r["nearest_initial_score"], r["narrow_replays"], r["portable_scores"]),
                         (0, "4DBEBC20", 37, 12))
        misses = [c for c in r["cases"] if c["selected_descriptor"] is None]
        self.assertEqual([c["visit"] for c in misses], [27, 35, 40, 35])
        for case in misses:
            self.assertEqual(len(case["candidates"]), 4)
            self.assertEqual(case["broad_accepted"], case["narrow_reached"])
            self.assertEqual(case["narrow_accepted"], "00000000")
            self.assertTrue(all(c["receiver_kind"] == 2 and c["kernel_selected_point"] is None for c in case["candidates"]))

    def test_using_contact_point_would_change_each_winner(self):
        hits = [c for c in self.receipt["cases"] if c["selected_descriptor"] is not None]
        self.assertEqual([(h["selected_descriptor"], h["point_distance_substitute_descriptor"], len(h["rank_order"]))
                          for h in hits], [(10, 6, 3), (9, 4, 3), (12, 6, 6)])
        for hit in hits:
            actual = [r for r in hit["candidates"] if r["narrow_accepted"]]
            self.assertEqual([r["slot"] for r in actual], hit["rank_order"])
            best = min(actual, key=lambda r: select.d.scalar(r["live_squared_score"]))
            self.assertEqual(best["slot"], hit["selected_slot"])
            self.assertNotEqual(best["receiver_centre"], best["kernel_selected_point"])

    def test_existing_output_and_changed_world_trace_refused(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                select.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
        with self.assertRaisesRegex(ValueError, "altered the previous turn/contact report"):
            select.decode("type60-select: incomplete\n", "st42", {"source_reports": {"st42": "old"}}, [])
