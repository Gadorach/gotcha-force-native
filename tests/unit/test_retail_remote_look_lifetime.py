"""Keep the hit, landing, pose reopening and look-tail release distinct."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_look_lifetime as lifetime


class RemoteLookLifetimeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.result = json.loads((lifetime.s.MAPS / "gg4e08-remote-look-lifetime.json").read_bytes())

    def test_look_reset_survives_two_foot_pose_return(self):
        self.assertEqual(self.result["ordinary_publishers"], 300)
        self.assertEqual((self.result["set_store"], self.result["clear_store"], self.result["clear_mask"]),
                         ("8005C468", "8006A4A4", "00FF0003"))
        for case, (hit, landing, idle) in zip(self.result["cases"], [(8, 57, 72), (2, 49, 64), (3, 52, 67)], strict=True):
            events = {m["event"]: m for m in case["milestones"]}
            self.assertFalse(lifetime.enabled(events["accepted-hit"]["ordinary_flags"]))
            self.assertTrue(lifetime.enabled(events["accepted-hit"]["completed_flags"]))
            self.assertEqual(events["two-foot-pose"]["visit"], landing+10)
            self.assertTrue(lifetime.enabled(events["two-foot-pose"]["ordinary_flags"]))
            self.assertEqual(events["two-foot-pose"]["ordinary_pose_mode"], "00")
            self.assertFalse(lifetime.enabled(events["lower-idle-return"]["ordinary_flags"]))
            self.assertEqual(events["lower-idle-return"]["ordinary_lower"], "01")
            self.assertEqual((case["ordinary_reset_visits"], case["last_reset_visit"], case["first_reopened_tail_visit"]),
                             (idle-hit-1, idle-1, idle))

    def test_program_end_not_elapsed_visits(self):
        for c in self.result["cases"]:
            end = c["first_reopened_tail_visit"]
            self.assertEqual(c["program_controls"], [
                {"visit": end-4, "injection": "finish-early", "discarded_branch_keeps_reset": False},
                {"visit": end, "injection": "mask-program-lane", "discarded_branch_keeps_reset": True},
            ])
            self.assertEqual(len(c["tail_controls"]), 4)

    def test_pinned_inputs_and_output_refusal(self):
        self.assertEqual(self.result["prior_receipts"], lifetime.PRIOR)
        for name, digest in lifetime.PRIOR.items():
            lifetime.s.read_metadata(lifetime.s.MAPS / name, digest)
        with TemporaryDirectory() as tmp:
            dest = Path(tmp) / "existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                lifetime.export(None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
