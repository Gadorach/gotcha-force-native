"""A stopped seat and an expired CPU model are not retirement receipts."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_reserve_release_audit as audit


RECEIPT = Path(__file__).resolve().parents[2]/"docs/api-map/native-reserve-release-audit.json"


class ReserveReleaseAuditTest(unittest.TestCase):
    def test_actual_incumbent_is_still_bound_with_no_carrier(self):
        report = json.loads(RECEIPT.read_bytes())
        row = report["installed_control"]
        self.assertTrue(row["reserve_body_prepared"])
        self.assertFalse(row["successor_committed"])
        self.assertTrue(row["gameplay"]["incumbent_still_bound"])
        self.assertEqual(row["gameplay"]["retained_carriers"], 0)
        self.assertEqual(row["gameplay"]["survivor_numeric_history_edges_to_seat"], 5)
        self.assertEqual(len(report["authored_carrier_blocker_controls"]), 2)

    def test_cpu_and_texture_owners_have_separate_lifetimes(self):
        view = json.loads(RECEIPT.read_bytes())["installed_control"]["presentation"]
        self.assertEqual(view["retained_shared_body_textures"], 10)
        self.assertTrue(view["private_release_refuses_shared_handle"])
        self.assertTrue(view["whole_view_drop_expires_both_model_bindings"])
        self.assertTrue(view["whole_view_drop_leaves_cached_texture"])
        self.assertTrue(view["renderer_shutdown_is_not_seat_retirement"])

    def test_incomplete_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "audit changed"):
            audit.decode("reserve-audit: 145 1")
        with TemporaryDirectory() as tmp:
            out = Path(tmp)/"existing.json"
            out.write_text("keep")
            with self.assertRaises(FileExistsError):
                audit.export(None, None, None, out)
            self.assertEqual(out.read_text(), "keep")
