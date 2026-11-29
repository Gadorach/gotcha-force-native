"""Keep the prepared shape target, reset leaf, and detached look math separate."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_look_inlets as inlets


class RemoteLookInletsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((inlets.s.MAPS / "gg4e08-remote-look-inlets.json").read_bytes())

    def test_target_anchor_is_not_the_actor_root(self):
        self.assertEqual(self.receipt["prior_shape_samples"], 57)
        self.assertGreater(float(self.receipt["max_root_substitution_delta"]), 100)
        expected = [(2, 1, 0, 7), (3, 2, 0, 7), (8, 0, 2, 2)]
        actual = []
        for row in self.receipt["target_on_late_hit"]:
            actual.append(tuple(row[key] for key in ("visit_from_x", "seat", "target_seat", "target_descriptor")))
            self.assertNotEqual(row["target_centre_bits"], row["target_root_bits"])
        self.assertEqual(actual, expected)

    def test_reset_and_detached_look_matches(self):
        self.assertEqual(self.receipt["reset_leaf"], "8005C15C")
        self.assertEqual(self.receipt["reset_controls"], [list(row) for row in inlets.RESET])
        self.assertEqual(self.receipt["reset_controls_across_hits"], 12)
        measured = self.receipt["portable_comparison"]
        self.assertEqual(measured["writers"], measured["exact_cache_pairs"])
        self.assertEqual(measured["aimed_writers"], measured["exact_aim_angle_sets"])
        self.assertEqual((measured["writers"], measured["aimed_writers"]), (63, 38))
        self.assertLess(float(measured["max_destination_vector_error"]), .00013)

    def test_fixed_prior_pins_and_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], inlets.PRIOR)
        for name, digest in inlets.PRIOR.items():
            inlets.s.read_metadata(inlets.s.MAPS / name, digest)
        with TemporaryDirectory() as tmp:
            output = Path(tmp) / "existing"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                inlets.export(None, None, None, None, output, look_probe=None)
            self.assertEqual(output.read_bytes(), b"keep")
        with self.assertRaises(ValueError):
            inlets.keyed(["tag: 1 A", "tag: 1 A"], "tag", 1)
