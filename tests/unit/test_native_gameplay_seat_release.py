"""Keep the vacancy, its historical debit, and successor admission distinct."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_gameplay_seat_release as release


RECEIPT = Path(__file__).resolve().parents[2]/"docs/api-map/native-gameplay-seat-release.json"


class GameplaySeatReleaseTest(unittest.TestCase):
    def test_both_seats_retire_without_another_debit_or_successor(self):
        report = json.loads(RECEIPT.read_bytes())
        for seat, row in enumerate(report["installed_controls"]):
            self.assertEqual((row["retired_seat"], row["survivor_seat"]), (seat, 1-seat))
            self.assertEqual((row["force_after_ko"], row["outgoing_damage_archived"]), (90, 60))
            self.assertTrue(row["old_gameplay_definition_unbound"])
            self.assertTrue(row["both_retirement_receipts_current"])
            self.assertEqual(row["world_result"], "continuation-required")
            self.assertTrue(row["reserve_body_still_detached"])
            self.assertFalse(row["successor_committed"])

    def test_contact_invalidation_keeps_other_state(self):
        report = json.loads(RECEIPT.read_bytes())
        for row in report["installed_controls"]:
            self.assertEqual((row["spent_windows_closed"], row["numeric_history_edges_invalidated"],
                              row["journal_edges_removed"]), (1, 5, 1))
            self.assertTrue(row["unrelated_journal_events_preserved"])
            self.assertTrue(row["survivor_action_and_damage_preserved"])
        self.assertIn("live carrier from either seat", report["ownership_refusals"])
        self.assertIn("live field", report["ownership_refusals"])
        self.assertIn("partial texture return", report["ownership_refusals"])

    def test_incomplete_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "release changed"):
            release.decode("gameplay-release: 0 145 1 5 1 90 60 2 continuation-required\n")
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already.json"
            output.write_text("keep")
            with self.assertRaises(FileExistsError):
                release.export(None, None, None, output)
            self.assertEqual(output.read_text(), "keep")
