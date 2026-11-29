"""Keep the original rotation and selected-pair root write separately scoped."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type60_turn_contact as action


class RetailType60TurnContactTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((action.s.MAPS/"gg4e08-type60-turn-contact.json").read_bytes())

    def test_actual_refreshes_stay_below_the_cap(self):
        r = self.receipt
        self.assertEqual(r["prior_receipts"], action.PRIOR)
        self.assertEqual((r["live_key"], r["turn_cap_degrees"], r["turn_cap_radians"], r["component_error_bound"]),
                         (0, 3, "3D567750", .000002))
        self.assertEqual(len(r["turns"]), 11)
        self.assertEqual([t["visit"] for t in r["turns"]], [32, 34, 36, 32, 34, 36, 38, 40, 32, 34, 36])
        for row in r["turns"]:
            self.assertLess(action.d.scalar(row["applied_radians"]), action.d.scalar(action.CAP))
            self.assertNotEqual(row["heading"], row["rotated_before_normalization"])

    def test_selected_pair_root_is_not_the_lock_or_broad_centre(self):
        r = self.receipt
        self.assertEqual((r["root_writer_call"], r["centre_writer_call"]), ("8002DE90", "8002DEB0"))
        self.assertEqual([(c["visit"], c["aim_lock_descriptor"], c["contact_receiver_descriptor"])
                          for c in r["contacts"]], [(36, 7, 10), (41, 7, 9), (36, 7, 12)])
        for c in r["contacts"]:
            self.assertEqual(c["swept_shape_kind"], 2)
            self.assertEqual(c["sweep_end_before"], c["root_before"])
            self.assertEqual(c["selected_point"], c["root_after"])
            self.assertEqual(c["world_root"], c["root_after"])
            self.assertNotEqual(c["centre_after"], c["root_after"])
            self.assertNotEqual(c["root_before"], c["root_after"])

    def test_existing_output_and_changed_flight_trace_refused(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                action.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
        prior = {"source_reports": {"st42": "old-sha256"}}
        with self.assertRaisesRegex(ValueError, "altered the prior flight report"):
            action.decode("type60-flight: malformed\n", "st42", (), prior, [], [])
