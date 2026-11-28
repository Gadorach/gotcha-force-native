"""Keep the loaded sibling's request, stock and second area independent."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_area_cascade as remote


class RemoteCascadeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((remote.s.MAPS / "gg4e08-remote-area-cascade.json").read_bytes())
        cls.cases = {row["case"]: row for row in cls.report["cases"]}

    def test_fresh_x_wins_only_the_tested_same_state_branch(self):
        ordinary = self.cases["all-resources"]
        commanded = self.cases["fresh-x-at-zero-hp"]
        self.assertEqual((ordinary["terminal_caller"], commanded["terminal_caller"]), ("800E0B18", "800E0AAC"))
        self.assertFalse(ordinary["owner_latch_at_actor_end"])
        self.assertTrue(commanded["owner_latch_at_actor_end"])
        self.assertFalse(commanded["owner_latch_at_factory"])
        for field in ("offered_resources", "samples", "second_area_root_bits", "sibling_return",
                      "sibling_cell_return_visit", "second_area_pair_probe"):
            self.assertEqual(ordinary[field], commanded[field])
        self.assertEqual(ordinary["live_sibling_hp_at_request"], 0)
        self.assertEqual(ordinary["sibling_countdown_at_terminal"], 595)

    def test_pool_failures_do_not_charge_or_shift_the_siblings_return(self):
        for row in self.cases.values():
            self.assertEqual(row["sibling_return"], {"caller": "800E0E7C", "channel": 0, "visit": 7, "before": 7, "after": 8})
            self.assertEqual(row["sibling_cell_return_visit"], 8)
            self.assertEqual([(v["visit"], v["sibling_phase"], v["stock_after_world"]) for v in row["samples"][:3]],
                             [(6, 2, 7), (7, 3, 8), (8, None, 8)])
        no_cell = self.cases["no-carrier-cell"]
        no_pair = self.cases["no-descriptor-pair"]
        no_shape = self.cases["no-shape"]
        self.assertEqual(no_cell["offered_resources"]["carrier_cells"], 0)
        self.assertEqual(no_pair["offered_resources"]["view_descriptors"], 1)
        self.assertFalse(no_cell["second_area_allocated"])
        self.assertFalse(no_pair["second_area_allocated"])
        self.assertTrue(no_shape["second_area_allocated"])
        self.assertEqual(no_shape["offered_resources"]["shapes"], 0)
        self.assertFalse(no_shape["second_area_bound"])
        self.assertEqual(no_shape["second_area_cell_return_visit"], 8)

    def test_second_area_has_its_own_lifecycle_without_body_hp_credit(self):
        row = self.cases["all-resources"]
        self.assertEqual((self.report["sibling_token"], self.report["first_area_token"], row["second_area_token"]), (2, 3, 4))
        self.assertEqual(row["second_area_shape_return_visit"], 23)
        self.assertEqual(row["second_area_cell_return_visit"], 56)
        events = [(s["visit"], s["body_hit"]) for s in row["samples"] if s["body_hit"]]
        self.assertEqual(events, [(8, {"area_token": 3, "recipient_seat": 0, "hp_before": 180,
                                        "hp_requested": 17, "hp_removed": 17})])
        self.assertEqual(row["samples"][-1]["caster_body_credit"], [17, 4])
        self.assertEqual(row["samples"][-1]["free_cells"], {"carriers": 3, "shapes": 3, "views": 42})
        self.assertEqual(row["second_area_body_hp_writes"], 0)
        pair = row["second_area_pair_probe"]
        self.assertEqual((pair["visit"], pair["passing_both_by_seat"], pair["body_hp_writes_this_visit"]), (19, [4, 4, 0], 0))
        self.assertFalse(pair["narrow_or_later_gate_resolved"])

    def test_source_lineage_and_fail_closed_receipt(self):
        self.assertEqual(self.report["prior_receipts"], remote.PRIOR)
        for name, digest in remote.PRIOR.items():
            self.assertEqual(sha256((remote.s.MAPS / name).read_bytes()).hexdigest(), digest)
        prior = json.loads((remote.s.MAPS / "gg4e08-remote-area-policy.json").read_bytes())
        with self.assertRaisesRegex(ValueError, "extent"):
            remote.decode("x" * 8193, prior)
        with self.assertRaisesRegex(ValueError, "changed at row 2"):
            remote.decode("remote-area-open: 174 20 42 00070007\ninvalid\n", prior)
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep.json"
            path.write_text("keep")
            with self.assertRaises(FileExistsError):
                remote.export(None, None, None, None, path)
            self.assertEqual(path.read_text(), "keep")
