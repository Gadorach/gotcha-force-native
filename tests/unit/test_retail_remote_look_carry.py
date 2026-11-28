"""Pin prefix damping, late writes and their separate receiver boundary."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_look_carry as look


class RemoteLookCarryTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((look.s.MAPS / "gg4e08-remote-look-carry.json").read_bytes())
        cls.ordinary = {(a["visit_from_x"], a["seat"]): a for a in cls.receipt["ordinary_publishers"]}

    def test_current_body_uses_damped_cache_not_the_new_look_write(self):
        self.assertEqual(len(self.ordinary), 57)
        self.assertEqual(sum(a["prefix_damped"] for a in self.ordinary.values()), 13)
        for (visit, seat), row in self.ordinary.items():
            if visit > 1:
                self.assertEqual(row["previous_completed"], self.ordinary[visit-1, seat]["completed_angles"])
        a = self.ordinary[2, 1]
        self.assertEqual(a["previous_completed"], ["0901", "E793", "0000"])
        self.assertEqual(a["input_angles"], ["081A", "EA05", "0000"])
        self.assertEqual(a["written_angles"], ["08F5", "E793", "0000"])
        self.assertEqual(a["aim_delta"], [219, -626])

    def test_late_publishers_replace_completed_cache_after_the_hit(self):
        late = self.receipt["late_hit_publishers"]
        self.assertEqual([(a["visit_from_x"], a["seat"], a["surviving_hp"]) for a in late],
                         [(2, 1, 216), (3, 2, 56), (8, 0, 163)])
        for a in late:
            v, seat = a["visit_from_x"], a["seat"]
            self.assertEqual(a["hit_reaction_caller"], "8002C6C4")
            self.assertEqual(a["input_angles"], look.ZERO)
            self.assertEqual(a["pair_angles"], self.ordinary[v, seat]["written_angles"])
            self.assertEqual(a["written_angles"], self.ordinary[v+1, seat]["input_angles"])
        self.assertEqual(late[0]["written_angles"], ["01BA", "FB4A", "0000"])
        self.assertEqual(late[1]["written_angles"], ["FFF8", "FBFE", "0000"])

    def test_discarded_damp_no_target_and_clear_controls(self):
        a, b, c, d = self.receipt["discarded_controls"]
        self.assertEqual((a["branch"], b["branch"], c["branch"]), ("damped", "no-target", "skipped"))
        self.assertEqual(a["written_angles"], b["written_angles"])
        self.assertEqual(c["written_angles"], self.ordinary[2, 1]["input_angles"])
        self.assertEqual((d["kind"], d["receiver_registry_ordinal"]), ("clear-previous-cache", 16))
        self.assertAlmostEqual(float(d["centre_displacement"]), 3.438225466, places=8)

    def test_prior_receipts_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], look.PRIOR)
        for name, digest in look.PRIOR.items():
            self.assertEqual(sha256((look.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                look.export(None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
