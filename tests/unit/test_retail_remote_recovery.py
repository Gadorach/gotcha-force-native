"""Keep the scoped recovery evidence distinct from timers and input."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_recovery as rec


class RemoteRecoveryTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((rec.s.MAPS / "gg4e08-remote-recovery.json").read_bytes())

    def test_regular_events_are_not_one_timer(self):
        expected = [(2, ["program-end"], "stop"),
                    (8, ["program-end"], "recovery-entry"),
                    (10, ["idle-lane-open", "ground-pose"], "recovery-wait"),
                    (15, ["program-end"], "complete")]
        self.assertEqual(self.receipt["matched_handler_visits"], 45)
        for seat in self.receipt["seats"]:
            self.assertEqual(seat["first_slide_floor_bits"], "00000000")
            self.assertEqual([(a["from_handoff"], a["events"], a["result"])
                              for a in seat["observed_events"]], expected)

    def test_discarded_controls_split_pose_mode_from_lane_and_lower_state(self):
        self.assertEqual([seat["seat"] for seat in self.receipt["seats"]], [0, 1, 2])
        self.assertEqual(self.receipt["matched_discarded_controls"], 21)
        for seat in self.receipt["seats"]:
            controls = seat["discarded_controls"]
            self.assertEqual(len(controls), 7)
            split, = (a for a in controls if a["from_handoff"] == 10)
            self.assertEqual((split["events"], split["result"], split["idle_lane_live"], split["pose_ground_mode"]),
                             (["idle-lane-open"], "recovery-wait", True, 1))
            shortcut, = (a for a in controls if a["injection"] == "inject-held-word")
            self.assertEqual((shortcut["events"], shortcut["result"]), (["landing-exit-request"], "recovery-entry"))
            self.assertEqual([(a["from_handoff"], a["result"]) for a in controls if a["injection"] == "seed-program-end"],
                             [(4, "recovery-entry"), (11, "complete")])

    def test_prior_receipts_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], rec.PRIOR)
        for name, digest in rec.PRIOR.items():
            self.assertEqual(sha256((rec.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                rec.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
