"""Exercise opt-in qualification without retail assets or a running host."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.extract import battle_fly_presets as fly


class BattleFlyPresetsTest(unittest.TestCase):
    def package(self, root, ident="gg4e08:0a00", extra=b""):
        source = fly.fly.s.read_metadata(fly.fly.s.MAPS/fly.GLIDE, fly.fly.PRIOR[fly.GLIDE])
        member = next(p["archive"]["member_sha256"] for p in source["pilots"] if p["borg"] == ident)
        package = root/ident.replace(":", "-")
        package.mkdir()
        data = b"GFBORG-GAMEPLAY 1\nvariant=normal\nbody-record=0\nmovement=grounded-v1|3|13|15\n"
        data += b"air-action-budget=6\nmove=slash|b|10|grounded|24|1:1\n"+extra
        (package/"gameplay.txt").write_bytes(data)
        (package/"borg.manifest").write_text(f"GFBORG 2\nid={ident}\nname=WING SOLDIER\n", encoding="ascii")
        index = {"id": ident, "variant": 0, "member_sha256": member, "asset_sha256": {"gameplay.txt": sha256(data).hexdigest()}}
        (package/"source-index.json").write_text(json.dumps(index), encoding="ascii")
        return package, data

    def test_exact_proof_plans_separate_nonmutating_opt_in(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            pilot, data = self.package(root)
            rules, presets = fly.plan(root, {"gg4e08:0a00"})
            self.assertEqual(list(presets), ["opt-fly-0a00-wing-soldier"])
            text = next(iter(presets.values()))
            self.assertIn("fighter=0|gg4e08:0a00|normal|pilot", text)
            initial, source, row = rules["gg4e08:0a00"]
            self.assertEqual(row, b"fly-toggle=10000|2000|450|80|4|31|3\n")
            self.assertEqual(initial, sha256(data).hexdigest())
            raw = (pilot/"source-index.json").read_bytes()
            result = json.loads(fly.annotate(raw, source, data+row, row))
            self.assertFalse(result[fly.KEY]["retail_behavior_verified"])
            self.assertEqual(result["asset_sha256"]["gameplay.txt"], sha256(data+row).hexdigest())
            self.assertEqual((pilot/"gameplay.txt").read_bytes(), data)
            self.assertEqual((pilot/"source-index.json").read_bytes(), raw)
            with self.assertRaisesRegex(ValueError, "changed during"):
                fly.annotate(raw+b" ", source, data+row, row)

    def test_refuses_edits_and_an_existing_x_move(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            pilot, data = self.package(root, extra=b"move=existing|x|10|grounded|24|1:1\n")
            with self.assertRaisesRegex(ValueError, "cannot replace"):
                fly.plan(root, {"gg4e08:0a00"})
            (pilot/"gameplay.txt").write_bytes(data+b"# changed\n")
            with self.assertRaisesRegex(ValueError, "exact unedited"):
                fly.plan(root, {"gg4e08:0a00"})
