"""Restrict the authored placement recipe to one qualified normal package."""
from hashlib import sha256
import json
import os
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.analyze import retail_time_bomber_placement as time
from tools.extract.retail_borg_roster import convert


MAPS = Path(__file__).resolve().parents[2] / "docs/api-map"


class TimeBomberPlacementTest(unittest.TestCase):
    def test_source_scope_is_not_a_bomber_family_or_close_b_alias(self):
        for name, digest in time.RECEIPTS.items():
            self.assertEqual(sha256((MAPS / name).read_bytes()).hexdigest(), digest)
        contexts = json.loads((MAPS / "gg4e08-bomber-b-context.json").read_bytes())["witnesses"]
        self.assertEqual(contexts[0]["borg"], time.BORG)
        self.assertEqual(contexts[0]["close_b_mode"], -1)
        self.assertEqual([r["cases"][0]["factory_request"] for r in contexts[0]["layouts"]],
                         [{"key": 2, "pose": 10}]*2)
        self.assertTrue(all(g == 0 for _, _, g, _, _, _ in time.ROLES))  # locomotion, not either close-B cue

    def test_extractor_rejects_missing_inputs_conflict_and_overwrite(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            with self.assertRaisesRegex(ValueError, "requires --source-pace and --action-clips"):
                convert(None, None, None, root/"out", time_bomber_placement_test=True)
            with self.assertRaisesRegex(ValueError, "conflicts with --time-bomber-reserve-test"):
                convert(None, None, None, root/"out", time_bomber_placement_test=True, time_bomber_reserve_test=True,
                        ko_force_cost_test=True, basic_melee=True, role_clips=True, source_pace=True, action_clips=True)
            with self.assertRaises(FileExistsError):
                convert(None, None, None, root, time_bomber_placement_test=True)
            with patch("tools.extract.retail_borg_roster.read_catalog", return_value=()):
                with self.assertRaisesRegex(ValueError, "requires normal Time Bomber in the catalogue"):
                    convert(None, None, None, root/"out", role_clips=True, source_pace=True,
                            action_clips=True, time_bomber_placement_test=True)
            self.assertFalse(list(root.iterdir()))

    @unittest.skipUnless(os.environ.get("GF_RETAIL_ROOT"), "requires a local qualified DOL")
    def test_qualified_recipe_uses_exact_inputs(self):
        dol = Path(os.environ["GF_RETAIL_ROOT"]) / "sys/main.dol"
        image = time.s.DolImage(time.s.read_bounded(dol, 8 << 20), time.s.SOURCE_SHA256)
        receipt = time.qualify(image)
        self.assertEqual(receipt["source_stock"], {"channel": 0, "capacity": 10, "cost": 1})
        self.assertEqual(receipt["launch"], {"point_bone": 8, "local_xyz": [32.116, 25.874, 0], "direction_bone": 1,
                                             "signed_yaw": 16384})
        self.assertEqual(receipt["native_policy"]["pose"], "locomotion only")
        self.assertEqual(receipt["native_policy"]["input_cooldown_visits"], 5)
        for key in ("source_slowdown", "terminal_area", "x"):
            self.assertFalse(receipt["native_policy"][key])
        self.assertFalse(receipt["retail_behavior_verified"])
