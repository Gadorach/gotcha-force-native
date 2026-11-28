"""A KO debit is not a reserve purchase, and preparation is not activation."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_funded_handoff as handoff


RECEIPT = Path(__file__).resolve().parents[2]/"docs/api-map/gg4e08-world-funded-handoff.json"


class FundedHandoffTest(unittest.TestCase):
    def test_original_cost_debits_once_before_declared_delivery(self):
        report = json.loads(RECEIPT.read_bytes())
        old, new = report["original_ko"], report["original_declared_delivery"]
        self.assertTrue(report["force_debit_enabled"])
        self.assertFalse(report["reserve_spend_enabled"])
        self.assertEqual((old["force_after_writer_leaf"], old["force_after_world_visit_27"]), (180, 90))
        self.assertEqual((new["force_at_delivery"], new["force_after_ready"], new["incoming_cached_future_ko_cost"]),
                         (90, 90, 220))
        self.assertEqual(report["declared_queue"], ["0807", "0106"])
        self.assertEqual((new["old_generation"], new["new_generation"]), (1, 2))
        self.assertEqual((new["first_processed_input_visit"], new["first_ordinary_receivers_visit"]), (83, 140))
        self.assertFalse(new["disc_call_resumed"])

    def test_native_preparation_leaves_the_old_actor_and_refusal_in_place(self):
        report = json.loads(RECEIPT.read_bytes())["native_exact_package_preparation"]
        self.assertTrue(report["body_prepared"])
        self.assertEqual(report["admitted_roster_slots"], 2)
        self.assertEqual((report["seat"], report["old_hp_at_boundary"], report["reserve_profile_hp"]), (1, 0, 220))
        self.assertFalse(report["old_owner_released"])
        self.assertFalse(report["new_generation_committed"])
        self.assertFalse(report["reserve_pad_or_collision_published"])
        self.assertEqual(report["result"], "continuation-required")

    def test_partial_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "report extent"):
            handoff.decode("world-ko-funded-open: 180 1\n")
        with TemporaryDirectory() as tmp:
            out = Path(tmp)/"already.json"
            out.write_text("keep")
            with self.assertRaises(FileExistsError):
                handoff.export(None, None, None, None, None, None, out)
            self.assertEqual(out.read_text(), "keep")
