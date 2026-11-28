"""Restrict the authored placement recipes to two qualified normal packages."""
from hashlib import sha256
import json
import os
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from tools.analyze import retail_bomber_placement as placement
from tools.extract.retail_borg_roster import convert


MAPS = Path(__file__).resolve().parents[2] / "docs/api-map"


class BomberPlacementTest(unittest.TestCase):
    def test_source_scope_is_not_a_bomber_family_or_close_b_alias(self):
        for name, digest in placement.RECEIPTS.items():
            self.assertEqual(sha256((MAPS / name).read_bytes()).hexdigest(), digest)
        contexts = json.loads((MAPS / "gg4e08-bomber-b-context.json").read_bytes())["witnesses"]
        self.assertEqual(set(placement.SCOPES), {"gg4e08:0106", "gg4e08:0107"})
        for scope, key, pose, witness in zip((placement.TIME, placement.REMOTE), (2, 3), (10, 12), contexts, strict=True):
            self.assertEqual((witness["borg"], witness["close_b_mode"]), (scope.borg, -1))
            self.assertEqual([r["cases"][0]["factory_request"] for r in witness["layouts"]],
                             [{"key": key, "pose": pose}]*2)
            self.assertTrue(all(g == 0 for _, _, g, _, _, _ in scope.roles))
        self.assertNotEqual(placement.TIME.roles, placement.REMOTE.roles)

    def test_extractor_rejects_missing_inputs_conflict_and_overwrite(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            with self.assertRaisesRegex(ValueError, "requires --source-pace and --action-clips"):
                convert(None, None, None, root/"out", time_bomber_placement_test=True)
            with self.assertRaisesRegex(ValueError, "--remote-bomber-placement-test requires --source-pace and --action-clips"):
                convert(None, None, None, root/"out", remote_bomber_placement_test=True)
            with self.assertRaisesRegex(ValueError, "conflicts with --time-bomber-reserve-test"):
                convert(None, None, None, root/"out", time_bomber_placement_test=True, time_bomber_reserve_test=True,
                        ko_force_cost_test=True, basic_melee=True, role_clips=True, source_pace=True, action_clips=True)
            with self.assertRaises(FileExistsError):
                convert(None, None, None, root, time_bomber_placement_test=True)
            with patch("tools.extract.retail_borg_roster.read_catalog", return_value=()):
                with self.assertRaisesRegex(ValueError, "requires normal Time Bomber in the catalogue"):
                    convert(None, None, None, root/"out", role_clips=True, source_pace=True,
                            action_clips=True, time_bomber_placement_test=True)
            with patch("tools.extract.retail_borg_roster.read_catalog", return_value=(SimpleNamespace(id=placement.TIME.borg),)):
                with self.assertRaisesRegex(ValueError, "requires normal Remote Bomber in the catalogue"):
                    convert(None, None, None, root/"out", role_clips=True, source_pace=True, action_clips=True,
                            basic_melee=True, ko_force_cost_test=True, time_bomber_reserve_test=True,
                            remote_bomber_placement_test=True)
            self.assertFalse(list(root.iterdir()))

    @unittest.skipUnless(os.environ.get("GF_RETAIL_ROOT"), "requires a local qualified DOL")
    def test_qualified_recipe_uses_exact_inputs(self):
        dol = Path(os.environ["GF_RETAIL_ROOT"]) / "sys/main.dol"
        s = placement.s
        image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
        receipt = placement.qualify(image, placement.TIME)
        self.assertEqual(receipt["source_stock"], {"channel": 0, "capacity": 10, "cost": 1})
        self.assertEqual(receipt["launch"], {"point_bone": 8, "local_xyz": [32.116, 25.874, 0], "direction_bone": 1,
                                             "signed_yaw": 16384})
        self.assertEqual(receipt["native_policy"]["pose"], "locomotion only")
        self.assertEqual(receipt["native_policy"]["input_cooldown_visits"], 5)
        for key in ("source_slowdown", "terminal_area", "x"):
            self.assertFalse(receipt["native_policy"][key])
        self.assertFalse(receipt["retail_behavior_verified"])

    @unittest.skipUnless(os.environ.get("GF_RETAIL_ROOT"), "requires a local qualified DOL")
    def test_remote_qualified_recipe_is_b_only_and_keys_both_parities(self):
        dol = Path(os.environ["GF_RETAIL_ROOT"]) / "sys/main.dol"
        s = placement.s
        receipt = placement.qualify(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256), placement.REMOTE)
        self.assertEqual((receipt["afs_member"], receipt["variant"]), (505, "normal"))
        self.assertEqual(receipt["source_factory"]["post_debit_pose_tokens"], {"odd": 12, "even": 11})
        self.assertEqual(receipt["source_stock"], {"channel": 0, "capacity": 8, "cost": 1})
        self.assertEqual(receipt["launch"], {"point_bone": 4, "local_xyz": [-32.116, 25.874, 0], "direction_bone": 1,
                                             "signed_yaw": -16384})
        self.assertEqual(receipt["launch_even"], {"point_bone": 8, "local_xyz": [32.116, 25.874, 0], "direction_bone": 1,
                                                  "signed_yaw": 16384})
        self.assertEqual(receipt["source_parent"]["view_record"], 5)
        self.assertEqual(receipt["native_policy"]["body_material"], "immutable-highlight")
        self.assertEqual(receipt["native_policy"]["input_cooldown_visits"], 5)
        for key in ("source_slowdown", "terminal_area", "x"):
            self.assertFalse(receipt["native_policy"][key])
        self.assertFalse(receipt["retail_behavior_verified"])
