"""Guard the separate birth, contact, return, and support witnesses."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import native_carrier_ledge as carrier


class NativeCarrierLedgeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.proof = json.loads((carrier.s.MAPS/"gg4e08-native-authored-size-carrier.json").read_bytes())
        cls.legacy = carrier.s.read_metadata(carrier.s.MAPS/"gg4e08-native-posed-size-ledge.json", carrier.PRIOR)

    def test_only_powered_arm_changes_size_before_the_common_ledge(self):
        cold, cast, stale = self.proof["cases"]
        self.assertEqual(self.proof["legacy_report_sha256"], self.legacy["native_report_sha256"])
        self.assertEqual([(a["paid_release_visit"], a["contact_visit"], a["first_lower_ground_visit"])
                          for a in (cold, cast, stale)], [(None, None, 105), (30, 36, 92), (30, None, 105)])
        self.assertEqual([a["crossing_visit"] for a in (cold, cast, stale)], [92, 92, 92])
        self.assertEqual(cold["accepted_xz"], cast["accepted_xz"])
        self.assertEqual(stale["accepted_xz"], cast["accepted_xz"])
        geometry = self.proof["carrier"]["geometry"]
        self.assertEqual((geometry["scheduled_refreshes"], geometry["closed_slot_return_visit"]), (2, 39))
        self.assertNotEqual(geometry["carrier_terminal_position"], geometry["current_receiver_centre"])

    def test_existing_output_is_untouched(self):
        with TemporaryDirectory() as tmp:
            dst = Path(tmp)/"already-there"
            dst.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                carrier.export(None, None, None, None, dst)
            self.assertEqual(dst.read_bytes(), b"keep")
