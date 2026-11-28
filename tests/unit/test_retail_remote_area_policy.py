"""Pin the loaded type-5 shape window, recipient policy and separate view tail."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_area_policy as area


class RemoteAreaPolicyTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((area.s.MAPS / "gg4e08-remote-area-policy.json").read_bytes())
        cls.single, cls.two = (case["visits"] for case in cls.report["cases"])

    def test_both_keys_have_exact_shared_operands_but_keep_separate_group_and_amount_rows(self):
        self.assertEqual([(r["key"], r["group"], r["descriptor"], r["amount_row"], r["raw_power"])
                          for r in self.report["static_area_rows"]],
                         [(19, 179, 246, "802C49D0", 20), (20, 180, 247, "802C49E8", 20)])
        self.assertEqual(self.report["shape_clock"], {
            "raw_radius": 310, "initial_scale_bits": "3C23D70A", "gain_bits": "3DCCCCCD",
            "cap_bits": "3FA00000", "hold_operand": 4, "first_publish": 2,
            "shape_return": 18, "carrier_and_view_return": 51,
        })
        self.assertEqual([(s["visit"], s["matched_scale_bits"], s["bound_shape_radius_bits"])
                          for s in self.single if s["bound_shape_radius_bits"]], list(area.shape_clock()))
        self.assertNotEqual(area.bits(area.f32(self.single[2]["bound_shape_radius_bits"])+31),
                            self.single[3]["bound_shape_radius_bits"])
        self.assertEqual([s["visit"] for s in self.single if s["shape_published"]], list(range(2, 18)))

    def test_shape_and_view_cell_returns_are_distinct_from_paid_parent_return(self):
        first, refunded, retired = self.single[:3]
        self.assertEqual([s["stock_after_world"] for s in (first, refunded, retired)], [7, 8, 8])
        self.assertEqual([s["parent_phase"] for s in (first, refunded, retired)], [2, 3, None])
        drop, tail, final = self.single[17], self.single[49], self.single[50]
        self.assertFalse(drop["shape_published"])
        self.assertEqual(drop["child_phase"], 1)
        self.assertEqual(drop["free_cells"], {"carriers": 2, "shapes": 3, "views": 40})
        self.assertEqual(tail["child_phase"], 3)
        self.assertEqual(tail["free_cells"], drop["free_cells"])
        self.assertIsNone(final["child_phase"])
        self.assertEqual(final["free_cells"], {"carriers": 3, "shapes": 3, "views": 42})

    def test_self_ally_and_opponent_writes_use_separate_credit(self):
        hits = [(s["visit"], s["body_hit"]) for s in self.single if s["body_hit"]]
        self.assertEqual([(n, h["recipient_seat"], h["relation"], h["requested_hp"], h["caster_credit"]) for n, h in hits],
                         [(2, 1, "self", 4, [0, 0]), (3, 2, "ally", 4, [0, 4]), (8, 0, "opponent", 17, [17, 4])])
        self.assertEqual({h["token"] for _, h in hits}, {2})
        self.assertTrue(all(h["requested_hp"] == h["received_ledger"] for _, h in hits))
        fork = self.single[2]["same_inlet_opponent_fork"]
        self.assertTrue(fork["same_published_pair_inlet"])
        self.assertEqual((fork["recipient_seat"], fork["declared_team"], fork["hp_after"], fork["caster_credit"]),
                         (2, 0, 43, [17, 0]))
        self.assertIsNone(self.single[3]["same_inlet_opponent_fork"])

    def test_sibling_group_is_not_just_another_body_recipient(self):
        self.assertEqual(len(self.two), 5)
        self.assertEqual(self.report["cases"][0]["area_root_bits"], self.report["cases"][1]["area_root_bits"])
        last = self.two[-1]
        self.assertTrue(last["shape_published"])
        self.assertEqual(last["stock_after_world"], 7)
        self.assertEqual(last["sibling_hit"], {
            "requested_hp": 4, "hp_after": 0, "hp_removed": 1, "incoming_latch": 1,
            "caster_credit": [0, 4], "next_terminal_visit_joined": False,
        })

    def test_lineage_and_fail_closed_export(self):
        self.assertEqual(self.report["prior_receipts"], area.PRIOR)
        for name, digest in area.PRIOR.items():
            self.assertEqual(sha256((area.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            area.decode("remote-area-open: 174\n")
        with self.assertRaisesRegex(ValueError, "changed at row 2"):
            area.decode("remote-area-open: 174 20 42 00070007\n" + "invalid\n" * 70)
        with TemporaryDirectory() as tmp:
            target = Path(tmp) / "keep.json"
            target.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                area.export(None, None, None, None, target)
            self.assertEqual(target.read_bytes(), b"keep")
