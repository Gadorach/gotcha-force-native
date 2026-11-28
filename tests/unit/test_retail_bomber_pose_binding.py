"""Pin logical slot identity independently of the launched pose values."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_bomber_pose_binding as bind


MAPS = Path(__file__).resolve().parents[2] / "docs/api-map"


class BomberPoseBindingTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((MAPS / "gg4e08-bomber-pose-binding.json").read_bytes())
        cls.models = {r["borg"]: r for r in cls.report["witnesses"]}

    def test_normal_bones_keep_exact_descriptor_identity(self):
        for model, member, root, offsets in (
            ("gg4e08:0106", 504, "00012668", ["000126D8", "00012828", "00012988"]),
            ("gg4e08:0107", 505, "00012BC8", ["00012C38", "00012D88", "00012EE8"]),
        ):
            row = self.models[model]
            self.assertEqual((row["variant"], row["afs_member"], row["record_zero_root_offset"], row["joint_count"]),
                             ("normal", member, root, 20))
            bindings = row["bindings"]
            for field in ("source_matrix_slot", "package_logical_bone", "descriptor_preorder_ordinal"):
                self.assertEqual([r[field] for r in bindings], [1, 4, 8])
            self.assertEqual([r["record_zero_descriptor_offset"] for r in bindings], offsets)
            self.assertEqual([r["child_next_parent"] for r in bindings], [[2, 255, 0], [5, 8, 3], [9, 12, 3]])
        left, right = (self.models[f"gg4e08:{m:04x}"]["installed_role_sha256"] for m in (0x0106, 0x0107))
        self.assertEqual(left["rig_prefix"], right["rig_prefix"])
        for role in ("model", "pose_profile"):
            self.assertNotEqual(left[role], right[role])

    def test_every_launch_case_uses_the_same_source_body_publication(self):
        expected = {
            "gg4e08:0106": {(300, "fresh-b", 10, 8), (300, "one-unit-cooldown-inlet", 10, 8), (28, "fresh-b", 10, 8)},
            "gg4e08:0107": {(300, "fresh-b", 12, 4), (300, "one-unit-cooldown-inlet", 12, 4),
                           (300, "declared-even-post-debit", 11, 8), (28, "fresh-b", 12, 4)},
        }
        for model, witness in self.models.items():
            cases = witness["original_publication_cases"]
            self.assertEqual({(r["planar_separation"], r["case"], r["pose"], r["point_slot"]) for r in cases}, expected[model])
            for case in cases:
                self.assertEqual(case["direction_slot"], 1)
                self.assertEqual(case["record_zero_matrices_copied"], 20)
                self.assertEqual(case["tagged_slots"], [1, 4, 8])
                self.assertFalse(case["other_matrices_changed_by_tags"])
        self.assertEqual(self.report["portable_refusals"],
                         ["foreign pose profile with same slot count", "swapped wrapper traversal order"])

    def test_pinned_context_malformed_logs_and_no_overwrite(self):
        for file, digest in self.report["prior_receipt"].items():
            self.assertEqual(sha256((MAPS / file).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "unexpected"):
            bind.decode("unexpected\n", 0x0106, "", [], [])
        with self.assertRaisesRegex(ValueError, "extent"):
            bind.decode("b-pose-map: 0106\n", 0x0106, "", [], [])
        with TemporaryDirectory() as tmp:
            out = Path(tmp) / "existing.json"
            out.write_text("keep")
            with self.assertRaises(FileExistsError):
                bind.export(None, None, None, None, None, None, out)
            self.assertEqual(out.read_text(), "keep")
