"""Keep the live normalization cut, numeric replay and controls distinct."""
from collections import Counter
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type60_normalization as norm


class RetailType60NormalizationTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((norm.s.MAPS/"gg4e08-type60-normalization.json").read_bytes())

    def test_normalization_calls_are_not_collapsed(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], norm.PRIOR)
        self.assertEqual(Counter(row["phase"] for row in r["normalizations"]),
                         {"locked-birth-aim": 3, "birth-final": 4, "ramp": 31,
                          "steer-entry": 31, "refresh-heading": 11, "refresh-final": 11})
        locked = {(row["stage"], row["case"]): row for row in r["normalizations"] if row["phase"]=="locked-birth-aim"}
        finals = {(row["stage"], row["case"]): row for row in r["normalizations"] if row["phase"]=="birth-final"}
        for key, row in locked.items():
            self.assertEqual(row["unit"], finals[key]["input"])
        self.assertEqual(sum(finals[key]["unit"]!=row["unit"] for key, row in locked.items()), 2)
        self.assertEqual(len(r["steering_inputs"]), 11)

    def test_controls_and_host_approximation_have_separate_scope(self):
        r = self.receipt
        right, antiparallel, coincident = r["detached_turns"]
        self.assertEqual([x["case"] for x in (right, antiparallel, coincident)],
                         ["right-angle", "antiparallel", "coincident"])
        self.assertEqual(right["applied_radians"], norm.contact.CAP)
        self.assertEqual(antiparallel["applied_radians"], norm.contact.CAP)
        self.assertEqual(antiparallel["axis"], ["00000000", "3F800000", "00000000"])
        self.assertIsNone(coincident["axis"])
        self.assertEqual(coincident["direction"], coincident["heading"])
        self.assertLess(r["host_sqrt_exact_units"], len(r["normalizations"]))
        self.assertLess(r["host_sqrt_exact_angles"], len(r["steering_inputs"]))
        self.assertLess(norm.d.scalar(r["host_sqrt_max_angle_error"]), .00008)

    def test_existing_output_and_changed_prior_report_refused(self):
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already-there"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                norm.export(None, None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
        with self.assertRaisesRegex(ValueError, "changed prior turn and contact report"):
            norm.collect("type60-birth-aim: incomplete\n", "st42", (), {norm.TURN: {"source_reports": {"st42": "old"}}}, [], [])
