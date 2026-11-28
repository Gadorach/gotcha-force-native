"""A presentation receipt does not retire a gameplay seat or commit its reserve."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_owned_body_release as release


RECEIPT = Path(__file__).resolve().parents[2]/"docs/api-map/native-owned-body-release.json"


class OwnedBodyReleaseTest(unittest.TestCase):
    def test_both_seats_can_return_only_their_own_textures(self):
        report = json.loads(RECEIPT.read_bytes())
        for seat, row in enumerate(report["installed_controls"]):
            self.assertEqual((row["retired_presentation_seat"], row["surviving_seat"]), (seat, 1-seat))
            self.assertEqual((row["outgoing_texture_count_returned"], row["survivor_texture_count_retained"]), (10, 10))
            self.assertTrue(row["surviving_model_binding_unchanged"])
            self.assertTrue(row["survivor_drew_with_its_own_textures"])
            self.assertFalse(row["outgoing_handle_sampled_after_retirement"])
            self.assertTrue(row["gameplay_old_incumbent_still_bound"])
            self.assertFalse(row["successor_committed"])

    def test_partial_delete_is_not_authority_to_continue(self):
        row = json.loads(RECEIPT.read_bytes())["partial_backend_delete_control"]
        self.assertFalse(row["complete_receipt_issued"])
        self.assertTrue(row["old_body_draws_disabled"])
        self.assertTrue(row["survivor_still_draws"])
        self.assertTrue(row["world_remains_frozen"])

    def test_incomplete_report_and_existing_output_refuse(self):
        with self.assertRaisesRegex(ValueError, "release changed"):
            release.decode("owned-release: 0 145 10 10 1 0 continuation-required\n")
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already.json"
            output.write_text("keep")
            with self.assertRaises(FileExistsError):
                release.export(None, None, None, output)
            self.assertEqual(output.read_text(), "keep")
