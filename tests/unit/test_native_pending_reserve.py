"""A bound successor has a generation, not either readiness permission."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_pending_reserve as reserve


RECEIPT = Path(__file__).resolve().parents[2]/"docs/api-map/native-pending-reserve.json"


class NativePendingReserveTest(unittest.TestCase):
    def test_both_seats_bind_without_input_or_receiving_targets(self):
        rows = json.loads(RECEIPT.read_bytes())["installed_controls"]
        for seat, row in enumerate(rows):
            self.assertEqual((row["seat"], row["new_generation"], row["survivor_seat"]), (seat, 2, 1-seat))
            self.assertEqual((row["incoming_hp"], row["dormant_stock"], row["future_ko_cost"], row["remaining_force"]),
                             (220, [10, 3], 220, 90))
            self.assertFalse(row["input_admitted"])
            self.assertFalse(row["receiving_target_admitted"])
            self.assertFalse(row["incoming_body_drawn"])
            self.assertTrue(row["retirement_receipts_consumed"])

    def test_failed_upload_leaves_the_vacancy_unchanged(self):
        receipt = json.loads(RECEIPT.read_bytes())
        self.assertTrue(receipt["partial_upload"]["seat_remained_vacant"])
        self.assertTrue(receipt["partial_upload"]["attempted_handles_returned"])
        self.assertTrue(receipt["partial_upload"]["upload_not_replayed"])
        self.assertEqual([r["bound_rigid_parts"] for r in receipt["installed_controls"]], [2, 2])

    def test_incomplete_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "reserve changed"):
            reserve.decode("pending-reserve: 0 145\n")
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already.json"
            output.write_text("keep")
            with self.assertRaises(FileExistsError):
                reserve.export(None, None, None, output)
            self.assertEqual(output.read_text(), "keep")
