from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest import TestCase

from tools.extract import battle_recovery_presets as presets


class RecoveryPresets(TestCase):
    def package(self, bank, model, extra=b"", *, shot=None, top=None):
        borg = f"gg4e08:{model:04x}"
        package = bank/borg.replace(":", "-")
        package.mkdir()
        rules = b"GFBORG-GAMEPLAY 1\nvariant=normal\nbody-record=0\n"+extra
        (package/"borg.manifest").write_text(f"GFBORG 2\nid={borg}\n", encoding="ascii")
        (package/"gameplay.txt").write_bytes(rules)
        (package/"source-index.json").write_text(json.dumps({
            "id": borg, "variant": 0, "member_sha256": presets.rifle.MEMBER_SHA256,
            "asset_sha256": {"gameplay.txt": sha256(rules).hexdigest()},
            "basic_shot_battle_test": shot or {}, **(top or {}),
        }), encoding="ascii")
        return borg, package

    def proof(self, digest, **extra):
        return dict(source_evidence_sha256=digest, retail_behavior_verified=False, **extra)

    def test_same_identity_and_distinct_aligned_and_offset_markers(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            borg, package = self.package(root, 0x0600)
            plan = presets.plan(root, {borg})
            self.assertEqual(set(plan), {"base-machine-red-rifle-line", "base-machine-red-rifle-offset",
                                         "base-machine-red-drop-100", "base-machine-red-drop-185"})
            self.assertIn(f"fighter=0|{borg}|normal|pilot", plan["base-machine-red-rifle-line"])
            self.assertIn("fighter=1|test:target|normal|second", plan["base-machine-red-rifle-line"])
            self.assertIn("fighter=1|test:target|normal|offset", plan["base-machine-red-rifle-offset"])
            (package/"gameplay.txt").write_bytes(b"variant=normal\n# edited\n")
            with self.assertRaisesRegex(ValueError, "unedited exact normal"):
                presets.plan(root, {borg})

    def test_proof_must_match_the_rows_and_is_not_reapplied(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            borg, package = self.package(root, 0x0600,
                presets.rifle.POLICY+b"\nground-drop-limit=140\n", shot={
                    "projectile_continuation_test": self.proof(presets.rifle.EVIDENCE_SHA256),
                    presets.drop.TEST_KEY: self.proof(presets.drop.LEDGE_SHA256, observed_step_limit=140),
                })
            rules = package/"gameplay.txt"
            before = rules.read_bytes()
            plan = presets.plan(root, {borg})
            self.assertTrue(all(name.startswith("opt-") for name in plan))
            self.assertEqual(rules.read_bytes(), before)
            presets.install(root, plan)
            stage = (root/"stages/drop-100/stage.manifest").read_text(encoding="ascii")
            self.assertIn("spawn=pilot|0|110|-115", stage)
            self.assertIn("stage=example:drop-185", plan["opt-machine-red-drop-185"])
            with self.assertRaises(FileExistsError):
                presets.install(root, plan)
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            borg, _ = self.package(root, 0x0600, presets.rifle.POLICY+b"\n")
            with self.assertRaisesRegex(ValueError, "mismatched rules or extracted proof"):
                presets.plan(root, {borg})

    def test_jump_points_and_drop_carry_separate_opt_in_labels(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            borg, _ = self.package(root, 0x0908, b"\n".join(presets.points.POINT_ROWS)+b"\n", shot={
                presets.p125.KEY: self.proof(presets.p125.EVIDENCE_SHA256,
                                             normal_member_sha256=presets.rifle.MEMBER_SHA256),
            })
            plan = presets.plan(root, {borg})
            self.assertEqual(set(plan), {"opt-angel-rescue-jump-points", "base-angel-rescue-drop-45"})
            self.assertIn("locals=1", plan["opt-angel-rescue-jump-points"])
