"""The installed B route and the launch point/basis remain model-scoped."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_bomber_b_context as context


MAPS = Path(__file__).resolve().parents[2] / "docs/api-map"


class BomberBContextTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((MAPS / "gg4e08-bomber-b-context.json").read_bytes())
        cls.models = {r["borg"]: r for r in cls.report["witnesses"]}

    def test_loaded_normal_configs_do_not_choose_close_b_at_either_separation(self):
        for model, cfg, key, pose in (("gg4e08:0106", "80335F48", 2, 10), ("gg4e08:0107", "80336060", 3, 12)):
            row = self.models[model]
            self.assertEqual((row["installed_config"], row["ordinary_b_mode"], row["close_b_mode"]), (cfg, 1, -1))
            self.assertEqual([t["declared_start_planar_separation"] for t in row["layouts"]], [300, 28])
            for layout in row["layouts"]:
                first = layout["cases"][0]
                self.assertTrue(first["processed_pad_b_edge"])
                self.assertEqual(first["factory_request"], {"key": key, "pose": pose})
                self.assertEqual(first["normal_selector_calls_for_owner"], 0)
                self.assertFalse(first["close_callback_ran"])

    def test_counter_and_empty_stock_are_separate_from_range(self):
        for row in self.models.values():
            _, last, blocked, empty, *_ = row["layouts"][0]["cases"]
            self.assertEqual((last["seeded_cooldown"], last["cooldown_at_owner_hook_bits"]), (1, "00000000"))
            self.assertIsNotNone(last["factory_request"])
            self.assertEqual((blocked["seeded_cooldown"], blocked["cooldown_at_owner_hook_bits"]), (2, "3F800000"))
            self.assertEqual(blocked["before_debit_stock"], blocked["after_actor_pass_stock"])
            self.assertIsNone(blocked["factory_request"])
            self.assertEqual(empty["after_actor_pass_stock"], 0)
            self.assertIsNone(empty["factory_request"])
            self.assertEqual(empty["cooldown_after_actor_pass_bits"], "40A00000")
            self.assertFalse(empty["close_callback_ran"])

    def test_mirror_point_and_direction_are_separately_qualified(self):
        _, remote = (self.models[f"gg4e08:{m:04x}"] for m in (0x0106, 0x0107))
        odd, _, _, _, even = remote["layouts"][0]["cases"]
        self.assertEqual((even["seeded_stock"], even["after_actor_pass_stock"], even["factory_request"]["pose"]), (7, 6, 11))
        left, right = odd["origin"], even["origin"]
        self.assertEqual((left["owner_pose_matrix_slot"], right["owner_pose_matrix_slot"]), (4, 8))
        self.assertEqual((left["direction_basis_matrix_slot"], right["direction_basis_matrix_slot"]), (1, 1))
        self.assertEqual((left["yaw_operand"], right["yaw_operand"]), (-16384, 16384))
        self.assertEqual((left["local_point_bits"][0], right["local_point_bits"][0]), ("C20076C9", "420076C9"))
        self.assertEqual((left["unit_direction_bits"][0], right["unit_direction_bits"][0]), ("BF7FFFFF", "3F7FFFFF"))
        control = self.models["gg4e08:0106"]["layouts"][0]["cases"][0]["origin"]["unset_gqr5_control"]
        self.assertEqual(self.report["source_boot_gqr5"], "00070007")
        self.assertTrue(control["same_world_root"])
        self.assertFalse(control["qualified_direction"])
        self.assertEqual(control["direction_bits"], ["39490FDA", "00000000", "3F7FFFFF"])

    def test_source_receipts_and_export_refusals(self):
        for name, digest in self.report["prior_receipts"].items():
            self.assertEqual(sha256((MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            context.decode("b-context-open: 0106\n", 0x0106)
        with self.assertRaisesRegex(ValueError, "changed at row"):
            context.decode("b-context-open: 0106\n"*16, 0x0106)
        with TemporaryDirectory() as tmp:
            out = Path(tmp) / "keep.json"
            out.write_text("keep")
            with self.assertRaises(FileExistsError):
                context.export(None, None, None, None, out)
            self.assertEqual(out.read_text(), "keep")
