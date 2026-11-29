"""Keep cast release, zero-HP contact and shape growth separately scoped."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_type60 as live
from tools.analyze import retail_size_lease as lease


class LiveType60Test(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((live.s.MAPS/"gg4e08-live-type60.json").read_bytes())

    def test_input_cast_and_contact_are_not_one_phase(self):
        self.assertEqual((self.receipt["stock_channel"], self.receipt["world_visits"]), (2, 189))
        miss, ground, jump = self.receipt["cases"]
        self.assertIsNone(miss["size_contact"])
        self.assertEqual((miss["fresh_x_visit"], miss["release_visit"]), (1, 19))
        self.assertEqual((ground["spawn_layout"], jump["spawn_layout"]), (1, 1))
        self.assertEqual((ground["receiver_jump_held_visits"], jump["receiver_jump_held_visits"]), (0, 32))
        for row, hit in ((ground, 36), (jump, 41)):
            self.assertEqual((row["fresh_x_visit"], row["release_visit"]), (12, 30))
            self.assertEqual((row["bind"]["group"], row["bind"]["descriptor"], row["bind"]["radius"]), (6, 7, "42480000"))
            self.assertEqual(row["size_contact"], {
                "visit": hit, "receiver": "gg4e08:000a", "requested_hp": 0, "receiver_hp": 180, "token": 1,
                "size_delta": 1, "recipient_effect_requested": True, "recipient_effect_allocated": False,
            })

    def test_step_refresh_uses_an_earlier_sample_than_collision(self):
        self.assertEqual((self.receipt["portable_step_limits"], self.receipt["portable_core_radii"]), (189, 189))
        for case in self.receipt["cases"][1:]:
            hit = case["size_contact"]["visit"]
            rows = {r["visit"]: r for r in case["samples"]}
            self.assertEqual((rows[hit]["target_scale"], rows[hit]["applied_scale"], rows[hit]["core_radius"]),
                             (live.TARGET, live.ONE, "41B00000"))
            self.assertEqual((rows[hit+1]["collider_scale"], rows[hit+1]["step_limit"], rows[hit+1]["core_radius"]),
                             ("3F866666", "42200000", "41B8CCCC"))
            self.assertEqual((rows[hit+2]["step_limit"], rows[hit+9]["core_radius"]), ("42280000", "41F66666"))
            self.assertGreater(live.d.scalar(rows[hit+1]["broad_radius"]), live.d.scalar(rows[hit+1]["core_radius"]))
            self.assertEqual(rows[hit+1]["carrier_phase"], 2)
            self.assertIsNone(rows[hit+3]["carrier_phase"])

    def test_pinned_inputs_and_output_refusal(self):
        self.assertEqual(self.receipt["prior_receipts"], live.PRIOR)
        for name, digest in live.PRIOR.items():
            live.s.read_metadata(live.s.MAPS/name, digest)
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                live.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")

    def test_detached_lease_packet_preserves_zero_batch_vs_retained_contact(self):
        scale = lease.vm.read_metadata(lease.vm.MAPS/lease.SCALE_RECEIPT, lease.refresh.SCALE_SHA256)
        refresh = lease.vm.read_metadata(lease.vm.MAPS/lease.REFRESH_RECEIPT, lease.REFRESH_SHA256)
        packet = list(lease.detached_packet(scale["cases"], refresh["cases"]))
        self.assertEqual(len(packet), 30)
        repeat = dict(zip((row["case"] for row in refresh["cases"]), packet[20:], strict=True))
        self.assertEqual(repeat["batch-grow-and-cancel"][:7], (1, -1, 0, 0, 1, 0, 0))
        self.assertEqual(repeat["retained-token"][:7], (1, 0, 3, 897, 0, 0, 1))
        self.assertEqual(repeat["grow-then-cancel"][6:9], (0, 16, 897))
        with self.assertRaises(ValueError):
            list(lease.detached_packet(scale["cases"][:-1], refresh["cases"]))
