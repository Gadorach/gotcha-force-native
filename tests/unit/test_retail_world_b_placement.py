"""Keep the shared paid placement and the two refusal schedules separate."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_world_b_placement as placement


MAPS = Path(__file__).resolve().parents[2] / "docs/api-map"


class LoadedBomberPlacementTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((MAPS / "gg4e08-world-b-placement.json").read_bytes())
        cls.witnesses = {w["borg"]: w for w in cls.receipt["witnesses"]}

    def test_prior_receipts_and_exact_normal_owners(self):
        for name, digest in self.receipt["prior_receipts"].items():
            self.assertEqual(sha256((MAPS / name).read_bytes()).hexdigest(), digest)
        self.assertEqual(set(self.witnesses), {"gg4e08:0106", "gg4e08:0107"})
        for borg, member in (("gg4e08:0106", 504), ("gg4e08:0107", 505)):
            row = self.witnesses[borg]
            self.assertEqual((row["variant"], row["afs_member"], row["debit_channel"], row["debit_cost"]),
                             ("normal", member, 0, 1))
            self.assertEqual((row["owner_seat"], row["parent_type"], row["original_factory"]), (1, 41, "800E058C"))

    def test_admission_keeps_model_specific_pose_lifetime_and_no_repeat(self):
        rows = ((10, 2, 10, 180, 3, 3360), (8, 3, 12, 600, 5, 3440))
        for witness, (cap, key, pose, lifetime, record, offset) in zip(self.witnesses.values(), rows, strict=True):
            for control, delay in zip(witness["controls"], (0, 10), strict=True):
                neutral, _, _, admitted = control["cases"]
                self.assertEqual(control["active_scene_opened_visit"], 174+delay)
                self.assertEqual(admitted["first_held_input_visit"], 175+delay)
                self.assertIsNone(neutral["factory_key"])
                self.assertEqual([s["factory_calls"] for s in neutral["samples"]], [0, 0, 0])
                self.assertEqual((admitted["stock_at_factory_entry"], admitted["factory_key"], admitted["factory_pose"]),
                                 (cap-1, key, pose))
                self.assertEqual(admitted["processed_pad_order_before_factory"], [0, 1])
                self.assertIsNone(admitted["return_writer"])
                samples = admitted["samples"]
                self.assertEqual([s["factory_calls"] for s in samples], [1, 0, 0])
                self.assertEqual([s["held_b"] for s in samples], [True, True, False])
                self.assertEqual([s["remaining_countdown_if_active"] for s in samples], list(range(lifetime, lifetime-3, -1)))
                self.assertTrue(all(s["same_parent_shape_in_both_lists"] for s in samples))
                self.assertEqual((samples[0]["owning_view_record"], samples[0]["owner_bank_descriptor_offset"]),
                                 (record, offset))
                self.assertFalse(admitted["body_hp_or_hit_ledger_changed"])

    def test_no_carrier_and_no_shape_debit_the_same_channel_but_return_differently(self):
        for witness in self.witnesses.values():
            for control in witness["controls"]:
                _, no_carrier, no_shape, _ = control["cases"]
                cap = no_carrier["before_press_stock"]
                for row, visit in ((no_carrier, 1), (no_shape, 2)):
                    self.assertEqual(row["stock_at_factory_entry"], cap-1)
                    self.assertEqual(row["return_writer"], {"visit": visit, "channel": 0, "caller": "800E0E7C",
                                                            "before": cap-1, "after": cap})
                    self.assertTrue(all(s["ordinary_receivers"] == 18 and not s["attack_shapes"] for s in row["samples"]))
                self.assertEqual([s["carrier_active"] for s in no_carrier["samples"]], [False]*3)
                self.assertEqual([s["carrier_active"] for s in no_shape["samples"]], [True, True, False])
                self.assertEqual([s["stock_after_world"] for s in no_shape["samples"]], [cap-1, cap, cap])

    def test_short_and_wrong_reports_and_output_overwrite_refuse(self):
        with self.assertRaisesRegex(ValueError, "extent"):
            placement.decode("placement-open: 0106 0 174 10 18\n", 0x0106)
        with self.assertRaisesRegex(ValueError, "changed at row"):
            placement.decode("placement-open: 0107 0 174 8 18\n"*36, 0x0106)
        with TemporaryDirectory() as tmp:
            output = Path(tmp) / "already.json"
            output.write_text("keep")
            with self.assertRaises(FileExistsError):
                placement.export(None, None, None, None, output)
            self.assertEqual(output.read_text(), "keep")
