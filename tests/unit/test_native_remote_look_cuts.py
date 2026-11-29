"""Pin the distinct target, matrix and cache findings of the live cut comparison."""
import json
import unittest

from tools.analyze.retail_remote_look_inlets import s


class NativeRemoteLookCutsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((s.MAPS / "gg4e08-native-remote-look-cuts.json").read_bytes())

    def test_pre_pair_pose_is_not_the_completed_tail(self):
        r = self.receipt
        self.assertEqual((r["target_prefix_visits"], r["target_seat_differences"], r["prefix_gate_differences"]),
                         (57, 0, 0))
        self.assertEqual((len(r["cases"]), sum(c["late"] for c in r["cases"]), r["committed_tail_matches"]), (15, 3, 12))
        self.assertTrue(all(float(c["actor_root_error"]) == 0 for c in r["cases"]))
        for name, digest in r["prior_receipts"].items():
            s.read_metadata(s.MAPS / name, digest)

    def test_repeated_tail_reset_only_changes_the_pending_cache(self):
        r = self.receipt
        changed, gates = r["changed_tail_outputs"], r["changed_heading_gate"]
        self.assertEqual((changed["source-tail-reset"], gates["source-tail-reset"]), (5, 0))
        c = next(c for c in r["cases"] if (c["visit_from_x"], c["seat"], c["late"]) == (3, 1, False))
        self.assertEqual(c["applied_max_word_delta"], 0)
        self.assertEqual(float(c["target_point_error"]), 0)
        tail = dict(zip(r["tail_arm_order"], c["tail_counterfactuals"], strict=True))
        self.assertEqual(tail["native"]["output"], ["035D", "F72E"])
        self.assertEqual(tail["source-tail-reset"]["output"], ["01A3", "FBE4"])
        self.assertEqual(c["source_completed"], ["01A6", "FBD3"])

    def test_look_match_is_specific_to_early_receiver_cuts(self):
        r = self.receipt
        remote = [c for c in r["driven_receivers"] if c["seat"] == 1]
        self.assertEqual([c["visit_from_x"] for c in remote], [2, 3, 8, 19])
        self.assertLess(float(remote[0]["live_error"]), .00007)
        self.assertGreater(float(remote[-1]["live_error"]), 9)
        final = next(c for c in r["cases"] if (c["visit_from_x"], c["seat"]) == (19, 1))
        self.assertGreater(float(final["joint12_basis_error_with_source_cache"]), .4)
        self.assertLess(float(final["joint12_basis_error_with_source_cache_yaw_removed"]), .0000003)
