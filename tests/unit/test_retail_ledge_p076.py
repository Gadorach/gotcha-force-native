"""Keep the p076 downward decision separate from later recovery and other classes."""
from dataclasses import replace
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.analyze import retail_ground_drop_binding as binding, retail_ledge_p076 as ledge


class P076LedgeTest(unittest.TestCase):
    def setUp(self):
        self.report = binding.metadata(binding.P076_LEDGE, binding.P076_LEDGE_SHA256)
        self.classes = {p.model: {"profile": "p076", "config": ledge.rifle.CONFIG, "unit_scale_limit": 140,
                                  "class_step_bits": ledge.d.bits(140)} for p in ledge.rifle.INLETS}

    def test_both_source_planes_and_later_dispatch(self):
        low, high = self.report["routes"]
        self.assertEqual((low["stage"], low["drop_height"], low["native_changes_from_default"]), ("st42", 100, 4))
        self.assertEqual((high["stage"], high["drop_height"], high["native_changes_from_default"]), ("st01", 185, 0))
        self.assertEqual(self.report["native_matched_endpoints"], 8)
        for pilot, snap, fall in zip(ledge.rifle.INLETS, low["cases"], high["cases"], strict=True):
            self.assertEqual((snap["borg"], fall["borg"]), (pilot.borg, pilot.borg))
            self.assertEqual([r["crossing"]["visit"] for r in (snap, fall)], [11, 11])
            self.assertEqual([r["following_actor_pass"]["selector"] for r in (snap, fall)], [3, 6])
            self.assertEqual((snap["returned_idle_visit"], fall["static_landing_visit"], fall["returned_idle_visit"]), (22, 29, 55))
            self.assertNotEqual(snap["following_actor_pass"]["actor_root"], snap["world_samples"][3]["root"])

    def test_new_binding_refuses_other_bodies_and_wrong_witnesses(self):
        proofs = binding.p076_witnesses(self.report, self.classes)
        self.assertEqual(set(proofs), {0x0608, 0x0616, 0x061c})
        spec = bytes(432)
        pilot = replace(ledge.rifle.INLETS[1], spec_sha=sha256(spec).hexdigest())
        text = b"variant=normal\nbody-record=0\nhealth=500\nmovement=grounded-v1|7.50|13|15\nwalk=0:1\n"
        with patch.object(ledge.rifle, "INLETS", (pilot,)):
            meta = {"source_level": 1, "retail_behavior_verified": False}
            proof = proofs[pilot.model]
            self.assertEqual(binding.bind(pilot.model, pilot.member_sha, spec, text, meta, proof),
                             text+b"ground-drop-limit=140\n")
            self.assertEqual(meta[binding.TEST_KEY], proof)
            for wrong_rows, wrong_spec, wrong_proof in (
                    (text.replace(b"variant=normal", b"variant=edited"), spec, proof),
                    (text, bytes(431), proof), (text, spec, {**proof, "observed_step_limit": 45})):
                with self.assertRaises(ValueError):
                    binding.bind(pilot.model, pilot.member_sha, wrong_spec, wrong_rows,
                                 {"source_level": 1, "retail_behavior_verified": False}, wrong_proof)
            self.assertEqual(binding.bind(0x0629, pilot.member_sha, spec, text, meta, proof), text)
        self.report["routes"][1]["cases"][1]["source_falls"] = False
        with self.assertRaisesRegex(ValueError, "over-limit controls"):
            binding.p076_witnesses(self.report, self.classes)

    def test_output_refuses_overwrite(self):
        with TemporaryDirectory() as tmp:
            out = Path(tmp)/"existing"
            out.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                ledge.export(None, None, None, None, None, out)
            self.assertEqual(out.read_bytes(), b"keep")
