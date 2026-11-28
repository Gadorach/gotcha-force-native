"""Pin the scoped slot, receiver gate and release-gap observations."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_receiver_binding as remote


class RemoteReceiverBindingTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((remote.s.MAPS / "gg4e08-remote-receiver-binding.json").read_bytes())
        cls.geometry = json.loads((remote.s.MAPS / remote.GEOMETRY).read_bytes())

    def test_logical_identity_does_not_substitute_bone_zero_for_the_root(self):
        rigs = {r["borg"]: r for r in self.report["rigs"]}
        for rig in rigs.values():
            rows = rig["joint_bindings"]
            self.assertEqual([r["logical_bone"] for r in rows], list(range(20)))
            self.assertEqual(sorted(r["preorder_ordinal"] for r in rows), list(range(20)))
            self.assertEqual(len({r["descriptor_offset"] for r in rows}), 20)
        self.assertEqual(len({r["root_offset"] for r in rigs.values()}), 3)
        shapes = self.report["descriptor_bindings"]
        self.assertEqual(len(shapes), 20)
        root = self.report["tau_root_control"]
        for row in shapes:
            slot = row["source_matrix_selector"]
            if slot != 0x80:
                self.assertEqual(row["native_bone"], slot)
                self.assertEqual(row["normal_joint_descriptor_offset"],
                                 rigs[row["borg"]]["joint_bindings"][slot]["descriptor_offset"])
            else:
                self.assertEqual(row["registry_ordinal"], root["registry_ordinal"])
                self.assertEqual(row["basis"], "separate-source-root")
                self.assertIsNone(row["native_bone"])
        self.assertFalse(root["bone_zero_changes_receiver"])
        self.assertTrue(root["special_root_changes_receiver"])

    def test_pair_gates_are_not_descriptor_or_geometry_replacements(self):
        rows = self.report["observed_pair_masks"]
        keys = ("visit_from_x", "relation_mask", "broad_mask_before_relation", "sphere_attempt_mask", "capsule_attempt_mask")
        self.assertEqual(tuple(tuple(row[k] for k in keys) for row in rows), remote.MASKS)
        self.assertEqual([int(r["relation_mask"], 16).bit_count() for r in rows], [20, 11, 9, 20])
        for row in rows:
            relation, broad, sphere, capsule = (int(row[k], 16) for k in
                ("relation_mask", "broad_mask_before_relation", "sphere_attempt_mask", "capsule_attempt_mask"))
            self.assertEqual(sphere & capsule, 0)
            self.assertEqual((sphere | capsule) & ~(relation & broad), 0)
        control = self.report["tau_mask_control"]
        self.assertEqual(control["masked_relation_mask"], "001FF")
        self.assertTrue(control["registry_unchanged"])
        self.assertEqual((control["body_hp_writes"], control["tau_hp_after"]), (0, 60))

    def test_native_launch_report_rejects_an_identity_or_clock_change(self):
        rigs = self.report["rigs"]
        witnesses = self.report["native_installed_launch_comparison"]
        rows = []
        for rig in rigs:
            model = rig["borg"][-4:].upper()
            rows.append(f"package-receiver-rig: {model} {rig['root_offset']} 20")
            for joint in rig["joint_bindings"]:
                fields = (model, joint["logical_bone"], joint["preorder_ordinal"], joint["descriptor_offset"], *joint["links"])
                rows.append("package-receiver-joint: " + " ".join(map(str, fields)))
        for witness, source in zip(witnesses, self.geometry["launches"], strict=True):
            self.assertGreater(float(witness["origin_distance"]), 50)
            self.assertGreater(float(witness["direction_vector_distance"]), 1)
            fields = (witness["native_marker_visit"], source["stock_after_debit"], source["point_slot"], source["direction_slot"],
                      *witness["native_origin_bits"], *witness["native_direction_bits"])
            rows.append("package-receiver-launch: " + " ".join(map(str, fields)))
        report = "\n".join(rows)
        self.assertEqual(remote.decode_native(report, rigs, self.geometry["launches"]), witnesses)
        for changed in (report.replace("rig: 000A 00011328 20", "rig: 000A 00012BC8 20"),
                        report.replace("launch: 2 7 4 1", "launch: 1 7 4 1")):
            with self.assertRaises(ValueError):
                remote.decode_native(changed, rigs, self.geometry["launches"])

    def test_receipt_lineage_and_refusal_to_overwrite(self):
        for name, digest in self.report["prior_receipts"].items():
            self.assertEqual(sha256((remote.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            remote.decode_loaded("x"*64_001, {}, [], [])
        with TemporaryDirectory() as tmp:
            target = Path(tmp) / "keep.json"
            target.write_text("keep")
            with self.assertRaises(FileExistsError):
                remote.export(None, None, None, None, None, None, None, target)
            self.assertEqual(target.read_text(), "keep")
