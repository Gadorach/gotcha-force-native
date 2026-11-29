"""Guard the composition of the sampled narrow decisions and prior selection."""
from collections import Counter
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type60_narrow as narrow


class RetailType60NarrowTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((narrow.s.MAPS/"gg4e08-type60-narrow.json").read_bytes())
        cls.prior = narrow.s.read_metadata(narrow.s.MAPS/narrow.PARENT, narrow.PARENT_SHA256)

    def test_routes_and_exact_receipt_extent(self):
        r = self.receipt
        self.assertEqual(r["prior_selection_sha256"], narrow.PARENT_SHA256)
        self.assertEqual((r["matched_axis_points"], r["matched_contact_points"]), (65, 12))
        self.assertEqual(r["selected_descriptors"], [None, None, 10, None, 9, None, 12])
        self.assertEqual(Counter((c["route"], c["accepted"]) for c in r["candidates"]),
                         {("sphere-end-cap", True): 9, ("nonparallel-capsules", True): 3,
                          ("nonparallel-capsules", False): 25})

    def test_geometry_lines_preserve_prior_candidate_identity_and_points(self):
        prior = [(case, candidate) for case in self.prior["cases"] for candidate in case["candidates"]]
        for row, (case, candidate) in zip(self.receipt["candidates"], prior, strict=True):
            self.assertEqual((row["stage"], row["case"], row["visit"]), (case["stage"], case["case"], case["visit"]))
            for key in ("slot", "receiver_descriptor"):
                self.assertEqual(row[key], candidate[key])
            self.assertEqual(row["accepted"], candidate["narrow_accepted"])
            self.assertEqual(row["contact_point"], candidate["kernel_selected_point"])
            if candidate["receiver_kind"]==0:
                self.assertEqual(row["attack_axis_point"], candidate["sweep_end"])
                self.assertIsNone(row["receiver_axis_point"])
                self.assertIsNone(row["receiver_direction_words"])
            else:
                self.assertEqual(len(row["receiver_axis_point"]), 3)
                self.assertEqual(len(row["receiver_direction_words"]), 12)

    def test_existing_output_and_changed_prior_report_refused(self):
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already-there"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                narrow.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
        with self.assertRaisesRegex(ValueError, "altered the previous selection report"):
            narrow.decode("type60-geometry: incomplete\n", "st42", self.prior, [])
