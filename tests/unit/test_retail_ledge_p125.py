"""Keep an actual selected floor distinct from the geometric ledge."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.analyze import retail_ground_drop_binding as binding, retail_ledge_p125 as ledge


class P125LedgeTest(unittest.TestCase):
    def setUp(self):
        self.evidence = binding.metadata(binding.P125_LEDGE, binding.P125_LEDGE_SHA256)
        self.classes = {p.model: {"profile": "p125", "config": ledge.live.CONFIG, "unit_scale_limit": 40,
                                  "class_step_bits": ledge.d.bits(40)} for p in ledge.live.INLETS}

    def test_identical_edge_is_not_an_identical_step(self):
        a, b = self.evidence["cases"]
        self.assertEqual((a["start"], b["start"]), ([997, 50, 4100], [993, 50, 4100]))
        self.assertEqual(self.evidence["native_matched_flat_endpoints"], 4)
        for ramp, flat in zip(a["cases"][:3], b["cases"][:3], strict=True):
            self.assertEqual(ramp["borg"], flat["borg"])
            self.assertFalse(ramp["source_keeps_upper_y"])
            self.assertTrue(flat["source_keeps_upper_y"])
            self.assertEqual((ramp["crossing"]["to_floor"], flat["crossing"]["to_floor"]), ("423F95E6", "40A00000"))
            self.assertEqual((flat["first_static_landing"], flat["returned_idle"]), (44, 62))
            touch = next(row for row in flat["world_samples"] if row["visit"] == 44)
            self.assertLess(ledge.d.scalar(touch["root"][1]), 0)
            self.assertEqual(ledge.d.bits(ledge.d.scalar(touch["root"][1])+ledge.d.scalar(touch["pose_clearance"])), "40A00000")
        self.assertTrue(a["cases"][3]["source_keeps_upper_y"])  # Sasuke takes the other footprint
        self.assertFalse(b["cases"][3]["source_keeps_upper_y"])

    def test_fixed_opt_in_refuses_other_profiles_and_replayed_slope(self):
        evidence = binding.p125_witnesses(self.evidence, self.classes)
        self.assertEqual(set(evidence), set(binding.P125_SPEC_SHA))
        pilot = ledge.live.INLETS[0]
        proof = evidence[pilot.model]
        spec = bytes(432)
        rows = b"variant=normal\nbody-record=0\nhealth=150\nmovement=grounded-v1|3.00|13|15\nwalk=0:1\n"
        authored = {"source_level": 1, "retail_behavior_verified": False}
        with patch.dict(binding.P125_SPEC_SHA, {pilot.model: sha256(spec).hexdigest()}):
            self.assertEqual(binding.bind(pilot.model, pilot.member_digest, spec, rows, authored, proof),
                             rows+b"ground-drop-limit=40\n")
            for change in (rows.replace(b"variant=normal", b"variant=edited"), rows+b"ground-drop-limit=45\n",
                           rows+b"scaled-ground-drop-limit=entering-scale-v1|40\n"):
                with self.assertRaises(ValueError):
                    binding.bind(pilot.model, pilot.member_digest, spec, change, authored, proof)
        self.assertEqual(binding.bind(0x0902, pilot.member_digest, spec, rows, authored, proof), rows)
        self.evidence["cases"][1]["cases"][0]["source_keeps_upper_y"] = False
        with self.assertRaisesRegex(ValueError, "flat-drop verdict"):
            binding.p125_witnesses(self.evidence, self.classes)

    def test_refuses_overwriting_output(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                ledge.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
