"""Restrict the authored placement recipes to two qualified normal packages."""
from hashlib import sha256
from io import BytesIO
import json
import os
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from tools.analyze import retail_bomber_placement as placement
from tools.analyze.retail_ninja_presentation import bind_split_explosion_bank
from tools.extract import retail_borg_roster as roster
from tools.extract.retail_borg_roster import convert


MAPS = Path(__file__).resolve().parents[2] / "docs/api-map"


class BomberPlacementTest(unittest.TestCase):
    def test_source_scope_is_not_a_bomber_family_or_close_b_alias(self):
        for name, digest in (placement.RECEIPTS | placement.REMOTE_BATTLE_RECEIPTS).items():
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
            with self.assertRaisesRegex(ValueError, "--remote-bomber-x-close-test requires --remote-bomber-placement-test"):
                convert(None, None, None, root/"out", remote_bomber_x_close_test=True)
            with self.assertRaisesRegex(ValueError, "--remote-bomber-audio requires --remote-bomber-battle-test"):
                convert(None, None, None, root/"out", remote_bomber_placement_test=True, remote_audio_decoder=root/"decoder")
            with self.assertRaisesRegex(ValueError, "conflicts with --remote-bomber-x-close-test"):
                convert(None, None, None, root/"out", remote_bomber_battle_test=True, remote_bomber_x_close_test=True)
            with self.assertRaisesRegex(ValueError, "requires --source-pace and --action-clips"):
                convert(None, None, None, root/"out", remote_bomber_battle_test=True)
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
                with self.assertRaisesRegex(ValueError, "requires normal Remote Bomber in the catalogue"):
                    convert(None, None, None, root/"out", role_clips=True, source_pace=True,
                            action_clips=True, remote_bomber_battle_test=True)
                with self.assertRaisesRegex(ValueError, "requires normal Time Bomber in the catalogue"):
                    convert(None, None, None, root/"out", role_clips=True, source_pace=True,
                            action_clips=True, time_bomber_placement_test=True)
            with patch("tools.extract.retail_borg_roster.read_catalog", return_value=(SimpleNamespace(id=placement.TIME.borg),)):
                with self.assertRaisesRegex(ValueError, "requires normal Remote Bomber in the catalogue"):
                    convert(None, None, None, root/"out", role_clips=True, source_pace=True, action_clips=True,
                            basic_melee=True, ko_force_cost_test=True, time_bomber_reserve_test=True,
                            remote_bomber_placement_test=True)
                with self.assertRaisesRegex(ValueError, "requires normal Remote Bomber in the catalogue"):
                    convert(None, None, None, root/"x", role_clips=True, source_pace=True, action_clips=True,
                            remote_bomber_placement_test=True, remote_bomber_x_close_test=True)
            self.assertFalse(list(root.iterdir()))

    def test_remote_command_receipt_is_pinned_and_time_has_no_command_scope(self):
        self.assertEqual(sha256((MAPS / placement.REMOTE_X_RECEIPT).read_bytes()).hexdigest(), placement.REMOTE_X_SHA256)
        placement.verify_remote_x_close()
        with self.assertRaisesRegex(ValueError, "exact normal Remote Bomber"):
            placement.qualify(None, placement.TIME, x_close_test=True)
        receipt = json.loads((MAPS / placement.REMOTE_X_RECEIPT).read_bytes())
        receipt["cases"][2]["visits"][1]["retirement_writer"] = None
        with patch.object(placement.s, "read_metadata", return_value=receipt):
            with self.assertRaisesRegex(ValueError, "return schedule changed"):
                placement.verify_remote_x_close()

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
    def test_qualified_remote_command_is_close_only_and_does_not_change_b(self):
        dol = Path(os.environ["GF_RETAIL_ROOT"]) / "sys/main.dol"
        s = placement.s
        image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
        original = placement.qualify(image, placement.REMOTE)
        enabled = placement.qualify(image, placement.REMOTE, x_close_test=True)
        for key in ("launch", "launch_even", "source_stock", "source_parent", "source_factory", "installed_role_sha256"):
            self.assertEqual(enabled[key], original[key])
        self.assertNotIn(placement.REMOTE_X_RECEIPT, original["source_receipts"])
        self.assertFalse(original["native_policy"]["x"])
        self.assertEqual(enabled["source_receipts"][placement.REMOTE_X_RECEIPT], placement.REMOTE_X_SHA256)
        self.assertTrue(enabled["native_policy"]["x"])
        self.assertEqual(enabled["native_policy"]["x_close_only"], placement.X_CLOSE_POLICY)
        self.assertEqual(enabled["native_policy"]["x_close_only"]["terminal_child"], "not requested")
        self.assertFalse(enabled["native_policy"]["terminal_area"])
        self.assertFalse(enabled["retail_behavior_verified"])

    @unittest.skipUnless(os.environ.get("GF_RETAIL_ROOT"), "requires a local qualified DOL and AFS")
    def test_remote_battle_binds_exact_mounts_and_key_20_once(self):
        root = Path(os.environ["GF_RETAIL_ROOT"])
        s = placement.s
        image = s.DolImage(s.read_bounded(root/"sys/main.dol", 8 << 20), s.SOURCE_SHA256)
        source = placement.qualify(image, placement.REMOTE)
        art = roster.dragon_art
        with (root/"files/afs_data.afs").open("rb") as inp:
            retail = roster.RetailArchive(inp)
            member = retail.payload(art.EFFECT_MEMBER, roster.MEMBER_LIMIT)
            shared,index = retail.shared_assets()
        tones = roster.normal_tone_banks(image,shared,index["audio_bank_members"])
        self.assertEqual(placement.remote_sound_pair(image,tones),[("snd_com02",42),("snd_com01",12)])
        for slot in (0,1):
            corrupt = list(tones)
            corrupt[slot] = corrupt[slot] | {"tone_bytes":bytes(2048)}
            with self.assertRaisesRegex(ValueError,"tone mismatch"):
                placement.remote_sound_pair(image,corrupt)
        archive = roster.PzzArchive(roster.RangeFile(BytesIO(member), 0, len(member)))
        bank = archive.read(1, art.EFFECT_BLOCKS[1][0])[0]
        files = {"gameplay.txt": b""}
        with self.assertRaisesRegex(ValueError, "exact common effect bank"):
            placement.bind_remote_battle(image, files, source, bank[:-1])
        self.assertEqual(files, {"gameplay.txt": b""})
        self.assertFalse(source["native_policy"]["x"])
        for broken in ((b"x",bytes(4)),(bytes(4),bytes(4*48000*4+4))):
            with self.assertRaisesRegex(ValueError,"invalid Remote PCM"):
                placement.bind_remote_battle(image,files,source,bank,broken)
            self.assertEqual(files, {"gameplay.txt": b""})
        placement.bind_remote_battle(image, files, source, bank, (bytes(4),bytes(8)))
        self.assertEqual(files["audio/placement.pcm"],bytes(4))
        self.assertEqual(files["audio/explosion.pcm"],bytes(8))
        self.assertEqual(source["placement_audio"]["sites"],["801305F4","8008623C"])
        rows = files["gameplay.txt"].decode("ascii").splitlines()
        self.assertEqual(rows.count("placement-sounds=parent|audio/placement.pcm|audio/explosion.pcm"),1)
        self.assertEqual(rows.count(placement.X_CLOSE_ROW), 1)
        for line in ("part-record=left-bomb|4|5", "part-record=right-bomb|8|5", "part-material=5|0|0|9|loop",
                     "part-placement=left-bomb|odd|0.05", "part-placement=right-bomb|even|0.05",
                     "placement-flight=parent|speed-first-bob-v1|0.1|0|384|40|150|0.125",
                     "placement-terminal-area-scaled=parent|command-damage-expiry|310|0.01|0.1|1.25|16|20",
                     "placement-terminal-area-tail=parent|33"):
            self.assertEqual(rows.count(line), 1)
        self.assertEqual({r.split("|")[1] for r in rows if r.startswith("area-visual-key=parent|")}, {"18", "22", "23"})
        self.assertIs(files["visual/impact.hsd"], bank)
        self.assertFalse(source["retail_behavior_verified"])
        self.assertTrue(source["native_policy"]["terminal_area"])
        with self.assertRaisesRegex(ValueError, "unextended"):
            placement.bind_remote_battle(image, files, source, bank)
        split = archive.read(2, art.EFFECT_BLOCKS[2][0])[0]
        for wrong in (None, bank, split[:-1]):
            with self.assertRaisesRegex(ValueError, "exact common effect bank"):
                bind_split_explosion_bank(files, wrong)
            self.assertNotIn("visual/impact-split.hsd", files)
        bind_split_explosion_bank(files, split)
        self.assertIs(files["visual/impact-split.hsd"], split)
        with self.assertRaisesRegex(ValueError, "unclaimed archive"):
            bind_split_explosion_bank(files, split)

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
