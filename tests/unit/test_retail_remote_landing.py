"""Pin distinct landing, pose and lower-state transitions."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_landing as land


class RemoteLandingTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((land.s.MAPS / "gg4e08-remote-landing.json").read_bytes())

    def test_current_offset_can_delay_the_flat_floor_handoff(self):
        probes = self.receipt["floor_probes"]
        self.assertEqual([(p["visit_from_x"], p["seat"], p["accepted"]) for p in probes],
                         [(49, 1, True), (51, 2, False), (52, 2, True), (57, 0, True)])
        for p in probes:
            self.assertLess(land.f32(p["candidate_root_bits"][1]), 0)
            self.assertEqual(land.f32(p["collider_y_bits"]) <= 0, p["accepted"])
            self.assertTrue(all(p["controls"].values()))
            if p["accepted"]:
                self.assertEqual(land.f32(p["published_root_bits"][1]), -land.f32(p["world_y_offset_bits"]))
        missed = probes[1]
        before, late = missed["offset_writers"]
        self.assertEqual((before["caller_return_pc"], late["caller_return_pc"]), ("80055ED4", "80048704"))
        self.assertEqual(before["offset_bits"], late["previous_bits"])
        self.assertEqual(late["root_y_bits"], missed["candidate_root_bits"][1])
        self.assertEqual(land.f32(missed["with_early_offset_root_bits"][1]), -land.f32(before["offset_bits"]))

    def test_pose_return_is_not_yet_lower_idle(self):
        self.assertEqual(len(self.receipt["recovery"]), 3)
        for p in self.receipt["recovery"]:
            items = p["visits"]
            self.assertEqual(len(items), 15)
            self.assertEqual([a["speed_bits"] == land.ZERO for a in items], [False]*2+[True]*13)
            self.assertEqual([a["from_handoff"] for a in items if a["program_end"] and a["subtype"] == 11], [8, 15])
            self.assertEqual([a["idle_lane_live"] for a in items], [False]*9+[True]*6)
            self.assertEqual([a["lower_state"] for a in items], [62]*14+[1])
        self.assertEqual(len(self.receipt["landing_held_word_controls"]), 3)
        for p in self.receipt["landing_held_word_controls"]:
            self.assertEqual((p["visit_from_handoff"], p["held_word_bits"], p["selected_subtype"]),
                             (4, "00000200", 11))

    def test_prior_receipts_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], land.PRIOR)
        for name, digest in land.PRIOR.items():
            self.assertEqual(sha256((land.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                land.export(None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
