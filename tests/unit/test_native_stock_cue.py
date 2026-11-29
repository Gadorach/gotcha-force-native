"""Keep the authored entry gate and release debit independent."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_stock_cue as cue


class NativeStockCueTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((cue.s.MAPS/"gg4e08-native-stock-cue.json").read_bytes())

    def test_only_entry_gate_changes_start_under_matched_operands(self):
        self.assertEqual(self.receipt["live_b_stock_sha256"], cue.PRIOR)
        self.assertEqual(self.receipt["refusal_boundary"], "native-missing-socket-not-source-carrier-pool")
        _, authored, retimed, paid, no_press, too_early, same_visit = self.receipt["cases"]
        self.assertEqual((authored["cap_refill_visit"], authored["entry_refused"]), (720, 718))
        self.assertEqual((retimed["trial_press"], retimed["cap_refill_visit"]), (paid["trial_press"], paid["cap_refill_visit"]))
        self.assertEqual((retimed["entry_refused"], retimed["trial_marker"], paid["trial_paid"]), (839, 0, 848))
        self.assertEqual(paid["trial_paid"]-paid["cap_refill_visit"], 7)
        self.assertEqual((no_press["trial_paid"], too_early["cue_debit_refused"], same_visit["trial_paid"]), (0, 838, 841))
        self.assertEqual(same_visit["trial_paid"], same_visit["cap_refill_visit"])

    def test_short_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "report extent"):
            cue.decode("native-stock-cue: incomplete\n", {})
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                cue.export(None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
