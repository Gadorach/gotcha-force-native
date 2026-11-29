"""Distinguish a paid request, owner stock grant and later resource cleanup."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_wire_stock as wire


class RetailLiveWireStockTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((wire.s.MAPS/"gg4e08-live-wire-stock.json").read_bytes())

    def test_refusal_grants_once_without_conflating_reclaim(self):
        r = self.receipt
        self.assertEqual(r["prior_stock_returns_sha256"], wire.PRIOR)
        self.assertEqual((r["matched_world_visits"], r["paid_debits"], r["owner_stock_grants"]), (590, 3, 2))
        quiet, factory, opening, admitted = r["cases"]
        self.assertEqual(quiet["cue_calls"], [])
        self.assertEqual(factory["cue_calls"][-1]["site"], "800DA0AC")
        self.assertEqual(opening["cue_calls"][-1]["site"], "800DA274")
        samples = {row["visit"]: row for row in opening["samples"]}
        self.assertEqual((samples[28]["stock"], samples[28]["published_attacks"]), ([1, 1, "00000000"], 0))
        self.assertEqual(opening["carrier_reclaimed_visit"], 30)
        self.assertEqual([samples[n]["free_descriptors"] for n in (28, 29, 30)], [49, 49, 50])
        self.assertEqual([samples[n]["free_carrier_cells"] for n in (28, 29, 30)], [0, 0, 1])
        self.assertEqual(admitted["cue_calls"][-1]["kind"], "group-8-bind-attempt")
        self.assertEqual((admitted["visits"], admitted["samples"][-1]["stock"], admitted["samples"][-1]["published_attacks"]),
                         (50, [0, 1, "00000000"], 1))

    def test_incomplete_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "report extent"):
            wire.decode("wire-open: 174 4 1 3 50 80310A40\n")
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                wire.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
