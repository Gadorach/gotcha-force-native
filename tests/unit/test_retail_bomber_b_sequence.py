"""Preserve the joined normal B clock, debit and refusal boundaries."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_bomber_b_sequence as sequence


class BomberBSequenceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        maps = sequence.s.MAPS
        cls.report = json.loads((maps / "gg4e08-bomber-b-sequence.json").read_bytes())
        cls.cases = {w["borg"]: {c["case"]: c for c in w["cases"]} for w in cls.report["witnesses"]}

    def test_reopen_checks_fresh_edge_after_spending_incoming_rate(self):
        self.assertEqual(set(self.cases), {"gg4e08:0106", "gg4e08:0107"})
        for cases in self.cases.values():
            held = cases["blocked-then-held-past-reopen"]["visits"]
            self.assertEqual([v["counter_at_hook"] for v in held], [0, 4, 3, 2, 1, 0, 0, 0])
            self.assertEqual([v["incoming_secondary_rate"] for v in held], [1] * 8)
            self.assertTrue(held[4]["fresh_b"])
            self.assertTrue(held[5]["held_b"])
            self.assertFalse(held[5]["fresh_b"])
            self.assertEqual([v["visit"] for v in held if v["factory_request"]], [1, 8])
            earliest = cases["fresh-at-earliest-reopen"]["visits"]
            self.assertEqual([v["visit"] for v in earliest if v["factory_request"]], [1, 6])
            self.assertEqual(earliest[-1]["counter_before"], 1)
            self.assertEqual(earliest[-1]["counter_after_world"], 5)

    def test_remote_uses_paid_stock_not_a_request_toggle(self):
        cases = self.cases["gg4e08:0107"]
        for name, case in cases.items():
            paid = [v for v in case["visits"] if v["factory_request"]]
            refused = name.startswith("first-no-")
            self.assertEqual([v["stock_at_actor_boundary"] for v in paid], [7, 7 if refused else 6])
            self.assertEqual([v["factory_request"] for v in paid],
                             [{"key": 3, "pose": 12}, {"key": 3, "pose": 12 if refused else 11}])
            self.assertEqual(paid[-1]["active_pose_tokens"], [12] if refused else [11, 12])
            self.assertEqual(paid[-1]["published_dual_role_shapes"], 1 if refused else 2)
        for case in self.cases["gg4e08:0106"].values():
            self.assertEqual([v["factory_request"] for v in case["visits"] if v["factory_request"]],
                             [{"key": 2, "pose": 10}] * 2)

    def test_returns_restore_stock_without_resetting_the_clock(self):
        for borg, capacity in (("gg4e08:0106", 10), ("gg4e08:0107", 8)):
            immediate = self.cases[borg]["first-no-carrier"]["visits"]
            self.assertEqual(immediate[0]["stock_at_actor_boundary"], capacity - 1)
            self.assertEqual(immediate[0]["stock_after_world"], capacity)
            self.assertEqual(immediate[0]["active_carriers"], 0)
            delayed = self.cases[borg]["first-no-shape"]["visits"]
            self.assertEqual([v["stock_after_world"] for v in delayed[:3]], [capacity - 1, capacity, capacity])
            self.assertEqual([v["active_carriers"] for v in delayed[:3]], [1, 1, 0])
            self.assertEqual([v["published_dual_role_shapes"] for v in delayed[:3]], [0, 0, 0])
            for rows in (immediate, delayed):
                self.assertEqual([v["counter_after_world"] for v in rows], [5, 4, 3, 2, 1, 5])
                self.assertIsNotNone(rows[-1]["factory_request"])

    def test_receipt_lineage_and_fail_closed_controls(self):
        self.assertEqual(self.report["prior_receipts"], sequence.PRIOR)
        for name, digest in sequence.PRIOR.items():
            self.assertEqual(sha256((sequence.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            sequence.decode("b-sequence-open: 0106\n", 0x0106)
        with self.assertRaisesRegex(ValueError, "changed at row 2"):
            header = "b-sequence-open: 0106 174 80335F48 10 18 00070007\n"
            sequence.decode(header + "unexpected\n" * sequence.VISITS, 0x0106)
        with TemporaryDirectory() as tmp:
            out = Path(tmp) / "keep.json"
            out.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                sequence.export(None, None, None, None, out)
            self.assertEqual(out.read_bytes(), b"keep")
