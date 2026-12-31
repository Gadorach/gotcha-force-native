"""Movement ownership and stage dependencies in the interactive installer."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase
from unittest.mock import patch

from tools.extract import interactive_battle_demo as demo
from tools.analyze.retail_ninja_presentation import held_bomb_rows, throw_rows
from tools.extract.portable_borg_preview import TEST_BATTLES


class InteractiveDemoTest(TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.source = Path(temp.name)
        (self.source/"visual").mkdir()
        hashes = {}
        pins = []
        for suffix in ("hsd", "prefix", "pose", "motions"):
            name = "visual/body."+suffix
            content = suffix.encode()
            (self.source/name).write_bytes(content)
            hashes[name] = sha256(content).hexdigest()
            pins.append(hashes[name])
        self.ident = "gg4e08:000a"
        self.practice = TEST_BATTLES["sasuke"].encode()
        self.ground = (b"ground-walk=10|9.5|9|8.5|8|12|0.04|11|19|clear\nwalk-cycle=0|25\n"
                       b"walk-stop=10|120\nwalk-stick=30\nground-drive=10|12|30\ndash-left=0:4\ndash-back=0:3\ndash-right=0:5\n")
        self.rules = (b"GFBORG-GAMEPLAY 1\nvariant=normal\nmovement=grounded-v1|5.00|13|15\n"
                      b"body-record=0\nidle=0:0\nwalk=0:1\ndash=0:2\n"+self.ground+
                      b"air-dash=none\nground-jump-clips=0:7|0:8\nlanding-clip=0:9\n"
                      b"move=basic-shot|b|10|grounded|10|3:0\n")
        roles = ["ground-takeoff", "landing", "ground-dash-backward", "ground-dash-left",
                 "ground-dash-right", "air-dash-active"]
        self.index = dict(id=self.ident, member=495, variant=0, selectable_variants=["normal"],
                          asset_sha256=hashes, role_preview_clips=[[role, 0, i+10] for i, role in enumerate(roles)],
                          raw_animation_slots=[[0, i+10, i*16] for i in range(len(roles))],
                          local_clip_timing=[dict(archive_offset=i*16, aobj_timing="indexed",
                                                  animated_joint_count=1, authored_end_frames=[25])
                                             for i in range(len(roles))])
        for key, value in (("ART", {"sasuke": (None, None, None, pins)}),
                           ("PRACTICE_GROUND_SHA256", sha256(self.ground).hexdigest())):
            change = patch.object(demo, key, value)
            change.start()
            self.addCleanup(change.stop)
        self.bind(self.rules)

    def bind(self, rules):
        (self.source/"gameplay.txt").write_bytes(rules)
        self.index["asset_sha256"]["gameplay.txt"] = sha256(rules).hexdigest()
        (self.source/"source-index.json").write_text(json.dumps(self.index))

    def generate(self):
        return demo.source_movement_rules(self.source, self.ident, self.practice, generated=True)

    def test_only_integrated_remote_enters_picker(self):
        bank = self.source/"borgs"
        bank.mkdir()
        remote = dict(borg="gg4e08:0107", variant="normal")

        def check_receipt(policy, error):
            receipt = dict(revision="GG4E08", remote_bomber_placement_test=dict(remote, native_policy=policy))
            (bank/"roster-extraction.json").write_text(json.dumps(receipt))
            with self.assertRaisesRegex(ValueError, error):
                demo.prepare(self.source, self.source/"gameplay.txt", self.source, self.source/"out")
            self.assertFalse((self.source/"out").exists())

        check_receipt(dict(x=False, terminal_area=False), "playable roster ID")
        check_receipt(dict(x=True, terminal_area=False, x_close_only={}), "playable roster ID")
        check_receipt(dict(x=True, terminal_area=True), "owned package directory: gg4e08:0107")
        check_receipt(dict(x=True, terminal_area=True, x_close_only={}), "inconsistent Remote")
        check_receipt([], "unexpected Remote")
        remote["variant"] = "edited"
        check_receipt(dict(x=True, terminal_area=True), "unexpected Remote")

    def test_owned_clips_and_jump_pair_precede_preview_roles(self):
        self.assertEqual(demo.source_movement_rules(self.source, self.ident, self.rules), self.rules)
        metered = self.rules.replace(b"ground-jump-clips=0:7|0:8", b"metered-lift-clips=0:6|4|0:7|0:8|1|15|25")
        self.bind(metered)
        self.assertEqual(demo.source_movement_rules(self.source, self.ident, metered), metered)
        partial = self.rules.replace(b"dash-left=0:4\n", b"").replace(b"landing-clip=0:9\n", b"")
        self.bind(partial)
        self.assertEqual(demo.source_movement_rules(self.source, self.ident, partial),
                         partial+b"landing-clip=0:11\ndash-left=0:13\n")

    def test_practice_only_imports_ground_bindings(self):
        result = self.generate()
        self.assertEqual(result, self.practice+self.ground+b"takeoff-clip=0:10\nlanding-clip=0:11\nair-dash=0:15|0\n")
        self.assertIn(b"move=close-b-test|", result)
        self.assertNotIn(b"move=basic-shot|", result)
        self.bind(self.rules.replace(self.ground, b""))
        self.assertTrue(self.generate().startswith(self.practice+b"takeoff-clip="))

    def test_changed_gameplay_and_changed_index(self):
        (self.source/"gameplay.txt").write_bytes(self.rules+b"# edited\n")
        with self.assertRaisesRegex(ValueError, "differs"):
            self.generate()
        with self.assertRaisesRegex(ValueError, "does not match"):
            demo.source_movement_rules(self.source, self.ident, self.rules+b"\n")
        for rules in (self.rules+b"walk-stop=10|120\n", self.rules.replace(b"|12|30", b"|12|31")):
            self.bind(rules)
            with self.assertRaisesRegex(ValueError, "ground bindings"):
                self.generate()

    def test_qualified_throw_preserves_practice_moves(self):
        self.index["basic_shot_battle_test"] = {"ninja_throw": {}}
        self.bind(self.rules+throw_rows())
        data = self.generate()
        self.assertIn(throw_rows("shuriken-test", "shuriken", 24), data)
        self.assertIn(b"repeat=shuriken-test|5\n", data)
        self.assertIn(b"release=shuriken-test|3|shuriken-stock|1|shuriken\n", data)
        self.assertIn(b"move=close-b-test|", data)
        self.assertNotIn(b"projectile-animation=shuriken", data)
        self.assertNotIn(b"look=shuriken", data)
        self.index["basic_shot_battle_test"]["ninja_bomb_test"] = {"held_bomb": {}}
        self.bind(self.rules+throw_rows()+held_bomb_rows())
        self.assertEqual(self.generate(), data)
        self.bind(self.rules+throw_rows()+held_bomb_rows().replace(b"21|14", b"22|14"))
        with self.assertRaisesRegex(ValueError, "throw bindings"):
            self.generate()
        del self.index["basic_shot_battle_test"]["ninja_bomb_test"]
        self.bind(self.rules+throw_rows().replace(b"-4096", b"4096"))
        with self.assertRaisesRegex(ValueError, "throw bindings"):
            self.generate()
        self.bind(self.rules+throw_rows())
        (self.source/"visual/body.pose").write_bytes(b"other")
        with self.assertRaisesRegex(ValueError, "throw bindings"):
            self.generate()

    def test_practice_star_requires_the_qualified_source_and_practice_socket(self):
        self.index["basic_shot_battle_test"] = {"ninja_throw": {}, "star_flight": {}}
        rows = (self.rules+throw_rows()+b"projectile=shot|shuriken|1|40|0|0|0|12|599|8|stop-on-stage\n"
                b"origin=shot|7|-50|0|20|target-height\nrelease=basic-shot|9|shot-stock|1|shot\n"
                b"throw-aim=basic-shot|-x|85|4864|30\n")
        self.bind(rows)
        result = self.generate()
        self.assertIn(b"projectile=shuriken|shuriken|1|40|0|0|0|8|599|9|stop-on-stage\n", result)
        self.assertIn(b"throw-aim=shuriken-test|-x|85|4864|30\n", result)
        self.assertIn(b"release=shuriken-test|9|shuriken-stock|1|shuriken\n", result)
        self.assertIn(b"repeat=shuriken-test|5\n", result)
        self.assertNotIn(b"projectile-team-material=", result)
        flight = self.index["basic_shot_battle_test"]["star_flight"]
        retained = rows.replace(b"|4864|30\n", b"|4864|30|retain\n")
        self.bind(retained)
        with self.assertRaisesRegex(ValueError, "star flight"):
            self.generate()
        flight["retained_target"] = "ordinary preferred anchor; native owner selection"
        self.bind(retained)
        self.assertEqual(self.generate(), result)
        del flight["retained_target"]
        flight.update(record=15, viewer_material=[0, 1])
        palette = b"projectile-team-material=shot|0|1\n"
        self.bind(rows+palette)
        self.assertIn(b"projectile-team-material=shuriken|0|1\n", self.generate())
        for bad in (b"", palette+palette, palette.replace(b"0|1", b"1|0")):
            self.bind(rows+bad)
            with self.assertRaisesRegex(ValueError, "palette"):
                self.generate()
        flight.clear()
        for old, new in ((b"stop-on-stage", b"ignore-floor"), (b"|85|", b"|60|"), (b"|9|shot-stock", b"|6|shot-stock")):
            self.bind(rows.replace(old, new))
            with self.assertRaisesRegex(ValueError, "star flight"):
                self.generate()
        self.bind(rows)
        self.practice = self.practice.replace(b"|7|-50|", b"|6|-50|")
        with self.assertRaisesRegex(ValueError, "star flight"):
            self.generate()

    def test_mismatched_normal_profile_or_clips(self):
        for rules in (self.rules+b"variant=other\n", self.rules+b"body-record=1\n",
                      self.rules+b"idle=0:0\n", self.rules.replace(b"walk=0:1\n", b"walk=0:2\n")):
            self.bind(rules)
            with self.assertRaises(ValueError):
                self.generate()
        self.bind(self.rules)
        self.practice += b"walk-cycle=0|25\n"
        with self.assertRaisesRegex(ValueError, "normal profiles"):
            self.generate()

    def test_actual_art_and_index_must_both_match(self):
        for suffix in ("hsd", "prefix", "motions"):
            key = "visual/body."+suffix
            path = self.source/key
            original = path.read_bytes()
            path.write_bytes(b"wrong")
            with self.assertRaisesRegex(ValueError, "exact normal"):
                self.generate()
            path.write_bytes(original)
            with patch.dict(self.index["asset_sha256"], {key: "0"*64}):
                self.bind(self.rules)
                with self.assertRaisesRegex(ValueError, "exact normal"):
                    self.generate()
            self.bind(self.rules)

    def test_st42_projectile_grids_required_before_install(self):
        path = self.source/"gameplay.txt"
        files = [(path, path, 0, self.ident)]
        demo.projectile_stage_inputs(self.source, None, files)
        for floor in (b"clip-on-stage", b"stop-on-stage"):
            path.write_bytes(b"projectile=test|orb|1|1|0|0|0|60|40|8|"+floor+b"\n")
            with self.assertRaisesRegex(ValueError, "--source-ground-assets"):
                demo.projectile_stage_inputs(self.source, None, files)
        grids = []
        for name in ("floor.stih", "secondary.stih", "tertiary.stih"):
            (self.source/name).write_bytes(name.encode())
            grids.append((len(name), sha256(name.encode()).hexdigest(), 1))
        with patch("tools.analyze.retail_st42_wall.GRIDS", grids):
            demo.projectile_stage_inputs(self.source, self.source, files)
            (self.source/"tertiary.stih").write_bytes(b"wrong")
            with self.assertRaisesRegex(ValueError, "mismatched ST42"):
                demo.projectile_stage_inputs(self.source, self.source, files)
