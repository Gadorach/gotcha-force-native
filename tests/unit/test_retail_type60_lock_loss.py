"""Keep the detached sphere-lock controls separate from the live world."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type60_lock_loss as aim


class RetailType60LockLossTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((aim.s.MAPS/"gg4e08-type60-lock-loss.json").read_bytes())
        cls.cases = {row["case"]: row for row in cls.receipt["cases"]}

    def test_inner_clearance_is_inclusive_and_uses_core_radius(self):
        self.assertEqual(self.receipt["prior_flight_sha256"], aim.PARENT_SHA256)
        self.assertEqual(len(self.cases), 16)
        self.assertEqual(sum(r["squared_centre_distance"] is not None for r in self.cases.values()), 10)
        rows = [self.cases[name] for name in ("clearance-49", "clearance-50", "clearance-51", "same-centre-larger-core")]
        self.assertEqual([(r["exact_clearance"], r["shape_lock_after"]) for r in rows],
                         [(49, False), (50, False), (51, True), (49, False)])
        self.assertEqual(rows[-1]["centre"], rows[-2]["centre"])
        self.assertEqual(rows[-1]["squared_centre_distance"], rows[-2]["squared_centre_distance"])

    def test_owner_state_restoration_does_not_reseed_shape_or_advance_countdown(self):
        wait, drop, restored, reseeded = (self.cases[name] for name in (
            "inactive-owner-before-wait", "inactive-owner-before-refresh", "owner-restored-no-shape",
            "owner-restored-shape-reseeded-control"))
        self.assertEqual([r["countdown"] for r in (wait, drop, restored, reseeded)], [[2, 2], [1, 1], [1, 1], [1, 2]])
        self.assertEqual(drop["root_after_motion"], restored["root_before_motion"])
        self.assertEqual(restored["root_before_motion"], reseeded["root_before_motion"])
        self.assertEqual(restored["centre"], reseeded["centre"])
        self.assertEqual(restored["route"], "unlocked-straight")
        self.assertFalse(restored["shape_lock_before"])
        self.assertTrue(restored["owner_pointer_present"])
        self.assertTrue(reseeded["owner_callback"])

    def test_kind_byte_bypasses_only_ordinary_state_path(self):
        match = self.cases["nonordinary-kind-with-state"]
        self.assertTrue(match["shape_lock_after"])
        self.assertEqual(match["route"], "refresh")
        self.assertFalse(match["owner_callback"])
        self.assertFalse(self.cases["ordinary-owner-state"]["shape_lock_after"])
        self.assertFalse(self.cases["nonordinary-inactive"]["shape_lock_after"])
        self.assertFalse(self.cases["nonordinary-too-close"]["shape_lock_after"])

    def test_existing_output_and_changed_flight_report_refused(self):
        with TemporaryDirectory() as tmp:
            output = Path(tmp)/"already-there"
            output.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                aim.export(None, None, None, None, None, output)
            self.assertEqual(output.read_bytes(), b"keep")
        with self.assertRaisesRegex(ValueError, "changed the pinned world flight report"):
            aim.decode("type60-lock-loss: incomplete\n", {"source_reports": {"st42": "old"}}, [])
