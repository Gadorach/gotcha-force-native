"""Keep Force exhaustion, body deactivation and native refusal independent."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_force_round_result as result


RECEIPT = Path(__file__).resolve().parents[2]/"docs/api-map/gg4e08-world-force-result.json"


class ForceRoundResultTest(unittest.TestCase):
    def test_original_lethal_debit_with_force_left_does_not_select_winner(self):
        report = json.loads(RECEIPT.read_bytes())
        case = report["original_unspent_case"]
        self.assertTrue(case["force_debit_enabled"])
        self.assertEqual((case["force_before"], case["defeated_cost"], case["hp_removed"]), (180, 90, 1))
        final = report["original_unspent_observations"][-1]
        self.assertEqual((final["visit"], final["remaining_force"], final["result_mask"]), (130, 90, 0))
        self.assertFalse(final["receiver_active"])
        self.assertTrue(final["retained_archive"])

    def test_native_exhaustion_win_and_refusal_are_not_interchangeable(self):
        report = json.loads(RECEIPT.read_bytes())
        old = report["original_exhausted_with_living_teammate"]
        self.assertEqual((old["force_after"], old["hp_by_seat"][0], old["winning_team"]), ([0, 90], 60, 1))
        win, blocked, continues = report["native_selected_force_rule"]
        self.assertEqual((win["status"], win["living_team1_hp"], win["series_points_team0"]), ("team0", 60, 1))
        self.assertEqual((blocked["status"], blocked["force_after"], blocked["series_points_team0"]),
                         ("continuation-required", [200, 90], 0))
        self.assertEqual((continues["status"], continues["force_after"]), ("fighting", [200, 90]))

    def test_incomplete_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "report extent"):
            result.decode_unspent("world-end-open: 174 180 90 1\n")
        with TemporaryDirectory() as tmp:
            out = Path(tmp)/"existing.json"
            out.write_text("keep")
            with self.assertRaises(FileExistsError):
                result.export(None, None, None, None, None, out)
            self.assertEqual(out.read_text(), "keep")
