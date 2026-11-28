"""The native acceptance, publication and processing boundaries stay distinct."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_reserve_readiness as readiness


RECEIPT = Path(__file__).resolve().parents[2]/"docs/api-map/native-reserve-readiness.json"
REPORT = ("reserve-readiness: 0 2 145 145 146 183 759 90 220 team1\n"
          "reserve-readiness: 1 2 145 145 146 183 759 90 220 team0\n")


class NativeReserveReadinessTest(unittest.TestCase):
    def test_native_gates_and_original_visits_are_not_interchangeable(self):
        receipt = json.loads(RECEIPT.read_bytes())
        self.assertEqual(receipt["installed_controls"], readiness.decode(REPORT))
        for row in receipt["installed_controls"]:
            self.assertTrue(row["receiver_closed_at_input_acceptance"])
            self.assertEqual(row["first_fresh_input_accepted_update"], row["first_receiving_query_update"])
            self.assertLess(row["first_receiving_query_update"], row["first_shared_input_processed_update"])
        original = receipt["original_after_declared_delivery"]
        self.assertEqual((original["first_processed_input_visit"], original["first_ordinary_receivers_visit"]), (83, 140))
        self.assertFalse(original["used_as_native_timer"])

    def test_two_generations_keep_distinct_debits(self):
        for row in readiness.decode(REPORT):
            previous, successor = row["archived_tau_ko"], row["time_bomber_ko"]
            self.assertEqual(previous, {"update": 145, "cost": 90, "before": 180, "after": 90})
            self.assertEqual(successor, {"update": 759, "cost": 220, "before": 90, "after": 0})
            self.assertEqual(row["force_result"], f"team{1-row['seat']}")

    def test_reject_partial_or_changed_reports_and_existing_output(self):
        for text in (REPORT.splitlines()[0], REPORT.replace("146", "145"), REPORT.replace("759", "760"),
                     REPORT.replace("team1", "team0"), REPORT.rstrip()):
            with self.assertRaises(ValueError):
                readiness.decode(text)
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"existing.json"
            output.write_text("keep")
            with self.assertRaises(FileExistsError):
                readiness.export(None, None, None, output)
            self.assertEqual(output.read_text(), "keep")
