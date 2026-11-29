"""Keep receiver centre history, the broad field and later contacts distinct."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_broad_history as broad


class RemoteBroadHistoryTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.result = json.loads((broad.s.MAPS / "gg4e08-remote-broad-history.json").read_bytes())

    def test_capsule_field_units_and_history_have_independent_controls(self):
        self.assertEqual(self.result["arm_order"], list(broad.ARMS))
        cases = self.result["cases"]
        self.assertEqual([(c["visit_from_x"], c["area_token"]) for c in cases], [(2, 3), (3, 3), (8, 3), (19, 4)])
        self.assertEqual([c["broad_masks"][-1] for c in cases], ["01800", "41800", "E08C3", "00000"])
        self.assertEqual([c["hp_writes_in_each_pair_replay"] for c in cases], [1, 1, 1, 0])
        self.assertEqual(cases[-1]["downstream_capsule_masks"], ["30B85", "30B85", "20000", "00000"])
        self.assertEqual(cases[-1]["hp_after_each_pair_replay"], [163, 216, 56])
        self.assertEqual(cases[-1]["receiver_tokens_after_each_pair_replay"], [3, 3, 3])
        self.assertEqual(sum(int(c["travel_changed_field_mask"], 16).bit_count() for c in cases), 78)

    def test_direct_broad_boundary(self):
        self.assertEqual(self.result["axis_boundaries"], [list(r) for r in broad.BOUNDARIES])
        for attack, receiver, x, verdict in broad.BOUNDARIES:
            f32 = broad.geometry.f32
            self.assertEqual(broad.broad_test((0, 0, 0), (f32(x), 0, 0), f32(attack), f32(receiver)), bool(verdict))

    def test_pinned_inputs_and_existing_output_refusal(self):
        self.assertEqual(self.result["prior_receipts"], broad.PRIOR)
        for name, digest in broad.PRIOR.items():
            broad.s.read_metadata(broad.s.MAPS / name, digest)
        with TemporaryDirectory() as tmp:
            output = Path(tmp) / "existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                broad.export(None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
