"""Keep Remote X input, selection, child allocation and stock boundaries separate."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_x_sequence as remote


class RemoteXSequenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((remote.s.MAPS / "gg4e08-remote-x-sequence.json").read_bytes())
        cls.cases = {row["case"]: row for row in cls.report["cases"]}

    def test_processed_x_at_cap_and_while_b_counter_is_positive(self):
        cap = self.cases["x-at-full-stock"]["visits"]
        self.assertTrue(cap[0]["fresh_x"])
        self.assertTrue(cap[1]["held_x"])
        self.assertTrue(all(not v["owner_latch_at_actor_pass_end"] and not v["area_request"] and
                            v["stock_after_world"] == 8 for v in cap))
        for case in self.cases.values():
            for v in case["visits"]:
                self.assertEqual(v["stock_before"], v["stock_after_actor_pass"])
                self.assertFalse(v["owner_latch_at_world_end"])
            if case["b_prelude_visits"]:
                first = case["visits"][0]
                self.assertEqual(first["b_counter_at_actor_pass_end_bits"], "40800000")  # 4
                self.assertTrue(first["owner_latch_at_actor_pass_end"])
                self.assertFalse(first["area_request"]["owner_latch_at_request"])
                self.assertEqual(case["b_stock_after_debit"], [7, 6])

    def test_first_parent_in_both_cell_orders_and_fresh_retry(self):
        ordinary = self.cases["admitted"]
        reversed_cells = self.cases["admitted-reversed-cells"]
        self.assertFalse(ordinary["reverse_parent_cell_offer"])
        self.assertTrue(reversed_cells["reverse_parent_cell_offer"])
        self.assertEqual(ordinary["visits"], reversed_cells["visits"])
        rows = self.cases["no-area-cell-then-new-press"]["visits"]
        self.assertEqual([v["fresh_x"] for v in rows], [True, False, False, False, True, False, False])
        requests = [(v["visit_from_first_x"], v["area_request"]["selected_parent_in_placement_order"])
                    for v in rows if v["area_request"]]
        self.assertEqual(requests, [(1, 1), (5, 2)])
        self.assertEqual([v["stock_after_world"] for v in rows], [6, 7, 7, 7, 7, 8, 8])
        self.assertEqual(rows[4]["active_area_cell"], 2)  # first parent's original cell reused
        self.assertEqual(rows[-1]["parent_phase_by_placement_order"], [None, None])

    def test_resource_refusals_do_not_change_parent_return(self):
        for name in ("admitted", "no-area-cell-then-new-press", "no-area-descriptor-pair", "no-area-shape"):
            first, returned, released = self.cases[name]["visits"][:3]
            self.assertEqual([v["parent_phase_by_placement_order"] for v in (first, returned, released)],
                             [[2, 1], [3, 1], [None, 1]])
            self.assertEqual([v["ordinary_receivers"] for v in (first, returned, released)], [19] * 3)
            self.assertIsNone(first["retirement_writer"])
            self.assertEqual(returned["retirement_writer"], {"caller": "800E0E7C", "channel": 0, "seat": 1})
            self.assertIsNone(released["retirement_writer"])
            self.assertIsNone(returned["area_request"])
        cell = self.cases["no-area-cell-then-new-press"]["visits"][0]
        desc = self.cases["no-area-descriptor-pair"]["visits"][0]
        shape = self.cases["no-area-shape"]["visits"][:3]
        self.assertEqual(cell["area_request"]["free_carrier_cells"], 0)
        self.assertEqual((desc["area_request"]["free_carrier_cells"], desc["area_request"]["free_view_descriptors"]), (1, 1))
        self.assertIsNone(cell["active_area_cell"])
        self.assertIsNone(desc["active_area_cell"])
        self.assertEqual(shape[0]["area_request"]["free_shape_cells"], 0)
        self.assertEqual([v["area_phase"] for v in shape], [2, 3, None])
        self.assertTrue(all(not v["area_shape_bound"] for v in shape))

    def test_area_is_separate_attack_only_and_first_publish_self_hit_is_scoped(self):
        self.assertEqual(self.report["area"]["common_group"], 180)
        bound, hit, later = self.cases["admitted"]["visits"]
        self.assertTrue(bound["area_shape_bound"])
        self.assertFalse(bound["area_shape_published"])
        self.assertTrue(hit["area_shape_published"])
        self.assertEqual((bound["attack_shapes"], hit["attack_shapes"]), (1, 2))
        self.assertEqual(bound["ordinary_receivers"], hit["ordinary_receivers"])
        self.assertEqual(hit["self_contact"], {"recipient_seat": 1, "hp_requested": 4, "hp_removed": 4,
                                               "accepted_area_token": 3})
        self.assertEqual((hit["owner_received_damage"], hit["owner_outgoing_damage_credit"]), (4, 0))
        self.assertIsNone(later["self_contact"])

    def test_receipt_inputs_and_fail_closed_export(self):
        self.assertEqual(self.report["prior_receipts"], remote.PRIOR)
        self.assertEqual(sum(len(case["visits"]) for case in self.cases.values()), 21)
        for name, digest in remote.PRIOR.items():
            self.assertEqual(sha256((remote.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            remote.decode("remote-x-open: 174\n")
        with self.assertRaisesRegex(ValueError, "changed at row 2"):
            remote.decode("remote-x-open: 174 80336060 8 18 00070007\n" + "invalid\n" * 30)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep.json"
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                remote.export(None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
