"""Keep the live cast, support refresh and later correction separate."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_size_ledge as cast


class LiveSizeLedgeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.receipt = json.loads((cast.s.MAPS/"gg4e08-live-size-ledge.json").read_bytes())

    def test_paired_ordinary_walk_has_the_same_two_planes(self):
        self.assertEqual((self.receipt["source_stage_member"], self.receipt["primary_geometric_triangles"],
                          self.receipt["world_visits"], self.receipt["walk_start"], self.receipt["portable_endpoint_verdicts"]),
                         (446, [963, 511], 200, 55, 2))
        self.assertEqual(self.receipt["prior_receipts"], cast.PRIOR)
        control, grown = self.receipt["cases"]
        self.assertEqual((control["contact_visit"], control["queued_size_steps"], grown["release_visit"], grown["contact_visit"],
                          grown["queued_size_steps"], grown["removed_hp"], grown["recipient_effect_allocated"]),
                         (None, 0, 30, 36, 1, 0, False))
        for case, visit, limit, falls in ((control, 74, 40, True), (grown, 69, 56, False)):
            edge = case["crossing"]
            self.assertEqual((edge["visit"], edge["floor_before"], edge["floor_after"], edge["consumed_step_limit"],
                              edge["keeps_upper_y"], edge["actor_root"][1]),
                             (visit, cast.UP, cast.DOWN, cast.d.bits(limit), falls, cast.UP if falls else cast.DOWN))
            self.assertEqual(edge["next_actor_visit"]["selector"], 6 if falls else 3)
        self.assertNotEqual(control["crossing"]["actor_root"][0], grown["crossing"]["actor_root"][0])

    def test_current_sphere_and_support_keep_separate_age(self):
        grown = self.receipt["cases"][1]
        rows = {r["visit"]: r for r in grown["world_samples"]}
        hit = rows[36]
        first = rows[37]
        self.assertEqual((hit["applied_scale"], hit["target_scale"], hit["core_radius"], hit["timer"]),
                         (cast.ONE, cast.TARGET, "41B00000", 900))
        self.assertEqual((first["applied_scale"], first["core_radius"], first["limit"], first["timer"]),
                         ("3F866666", "41B8CCCC", cast.d.bits(40), 899))
        self.assertEqual(grown["crossing"]["next_actor_visit"]["root"][1], cast.DOWN)
        self.assertGreater(cast.d.scalar(rows[70]["root"][1]), 40)
        self.assertEqual(rows[70]["airborne_cache"], 0)

    def test_output_overwrite_and_malformed_trace_refused(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"existing"
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                cast.export(None, None, None, None, None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
        with self.assertRaises(ValueError):
            cast.decode("cast-ledge-open: 174 2 32\n")
