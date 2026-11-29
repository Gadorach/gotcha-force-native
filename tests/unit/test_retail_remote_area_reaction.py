"""Pin the accepted angle inputs and make the origin/shape distinction testable."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_area_reaction as reaction


class RemoteAreaReactionTest(unittest.TestCase):
    def setUp(self):
        self.receipt = json.loads((reaction.s.MAPS / "gg4e08-remote-area-reaction.json").read_bytes())

    def test_detached_projection_uses_quantized_origin_angles(self):
        cases = self.receipt["cases"]
        self.assertEqual([(c["visit_from_x"], c["seat"]) for c in cases], [(2, 1), (3, 2), (8, 0)])
        self.assertEqual(sum(len(c["arms"])-1 for c in cases), 20)
        for c in cases:
            arms = c["arms"]
            actual = arms[0]
            self.assertEqual(arms[1:3], [actual, actual])
            self.assertEqual(arms[3]["yaw_pitch_bits"][0], actual["yaw_pitch_bits"][0])
            self.assertNotEqual(arms[3]["yaw_pitch_bits"][1], actual["yaw_pitch_bits"][1])
            self.assertEqual(arms[5]["yaw_pitch_bits"], ["7FFF", "E000"])
            self.assertNotEqual(arms[6]["yaw_pitch_bits"], actual["yaw_pitch_bits"])
            if c["seat"] != 1:
                self.assertEqual(arms[7], actual)
            self.assertEqual(c["quantized_projection_root_bits"], c["first_air_root_bits"])
            self.assertGreater(float(c["fixed_45_outward_error"]), .1)

    def test_fallback_and_signed_angle_boundaries(self):
        self.assertEqual(reaction.direction((0., 0., 0.), (.09, 0., 0.)), (0., -1., 0., 1.))
        self.assertEqual(reaction.binary_angle(0., -1.), 32767)
        self.assertEqual(reaction.binary_angle(-0., -1.), -32768)
        self.assertEqual(reaction.signed(reaction.angle_word(32767+256)), -32513)
        with self.assertRaises(ValueError):
            reaction.signed("00000")

    def test_pinned_inputs_and_existing_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], reaction.PRIOR)
        for name, digest in reaction.PRIOR.items():
            reaction.s.read_metadata(reaction.s.MAPS / name, digest)
        with TemporaryDirectory() as tmp:
            output = Path(tmp) / "existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                reaction.export(None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
