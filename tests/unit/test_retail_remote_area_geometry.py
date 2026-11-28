"""Assert the loaded receiver/launch joins without requiring private inputs."""
from hashlib import sha256
import json
import math
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_remote_area_geometry as remote


class RemoteAreaGeometryTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((remote.s.MAPS / "gg4e08-remote-area-geometry.json").read_bytes())

    def test_receiver_registry_and_exact_amount_sources(self):
        receivers = self.report["receiver_descriptors_in_registry_order"]
        self.assertEqual([r["registry_ordinal"] for r in receivers], list(range(20)))
        self.assertEqual([r["seat"] for r in receivers], [0]*9+[1]*9+[2]*2)
        self.assertEqual(sum(r["kind"] == 2 for r in receivers), 8)
        self.assertEqual([r["registry_ordinal"] for r in receivers if r["matrix_selector"] == 0x80], [19])
        hits = self.report["body_hits"]
        self.assertEqual([(h["seat"], h["registry_ordinal"], h["descriptor"], h["matrix_selector"], h["requested_hp"])
                          for h in hits], [(1, 12, 10, 5, 4), (2, 18, 2, 3, 4), (0, 1, 12, 9, 17)])
        for hit, area in zip(hits, self.report["area_samples"][:3], strict=True):
            row = receivers[hit["registry_ordinal"]]
            self.assertEqual(row["kind"], 0)
            self.assertEqual(hit["receiver_core_radius_bits"], row["local_radius_bits"])
            self.assertTrue(int(area["geometric_narrow_mask"], 16) & (1 << hit["registry_ordinal"]))
        late = self.report["area_samples"][-1]
        self.assertEqual((late["area_token"], late["radius_bits"], late["geometric_broad_mask"], late["geometric_narrow_mask"]),
                         (4, "43C1C000", "30B85", "00000"))

    def test_parent_motion_matches_the_observed_positive_speed_window(self):
        self.assertEqual(self.report["speed_step_bits"], remote.SPEED_STEP)
        samples = self.report["parent_samples"]
        for launch, expected_delta in zip(self.report["launches"], (1.5, -1.5), strict=True):
            token = 1 if launch["pose"] == 12 else 2
            direction = remote.values(launch["direction_bits"])
            pos = remote.values(launch["origin_bits"])
            speed = remote.f32(launch["speed_bits"])
            last = next(r for r in samples if r["parent_token"] == token and r["countdown"] == 595)
            for _ in range(5):
                pos, speed = remote.flight_step(pos, direction, speed)
            self.assertEqual(list(map(remote.bits, pos)), last["position_bits"])
            self.assertEqual(remote.bits(speed), last["speed_bits"])
            self.assertEqual(pos[0] - remote.f32(last["constant_speed_comparison_bits"][0]), expected_delta)
            area = next(r for r in self.report["area_samples"] if r["area_token"] == token + 2)
            self.assertEqual(last["position_bits"], area["centre_bits"])

    def test_independent_capsule_math_and_inconsistent_observation_refusal(self):
        desc = {"registry_ordinal": 0, "seat": 0, "descriptor": 13, "kind": 2, "matrix_selector": 10,
                "roles": "0002", "local_center_bits": ["00000000"]*3, "local_extent_bits": ["40A00000", "00000000", "00000000"],
                "local_radius_bits": "40000000"}
        identity = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0]
        observed = [1, *([0]*3), *identity, *([0]*6), 2, 49, -5, 0, 0, 5, 0, 0, -5, 0, 0, 5, 0, 0]
        row = "remote-geometry-body: 19 0 0 13 2 10 0002 " + " ".join(map(remote.bits, observed))
        miss = remote.read_receiver(remote.GeometryReport([row]), 19, desc, (0, 3, 0), 1)
        hit = remote.read_receiver(remote.GeometryReport([row]), 19, desc, (0, 2, 0), 1)
        self.assertTrue(miss["passes_broad"])
        self.assertFalse(miss["inside_narrow"])  # strict original tangency
        self.assertTrue(hit["inside_narrow"])
        self.assertTrue(math.isclose(hit["point_error"], 0))
        for broken in (row.replace(remote.bits(-5), remote.bits(-4), 1), row.replace("10 0002", "9 0002", 1)):
            with self.assertRaises(ValueError):
                remote.read_receiver(remote.GeometryReport([broken]), 19, desc, (0, 2, 0), 1)

    def test_lineage_budget_and_output_refusal(self):
        self.assertEqual(self.report["prior_receipts"], remote.PRIOR)
        for name, digest in remote.PRIOR.items():
            self.assertEqual(sha256((remote.s.MAPS / name).read_bytes()).hexdigest(), digest)
        with self.assertRaisesRegex(ValueError, "extent"):
            remote.decode("x"*48_001, {}, [])
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "keep.json"
            path.write_text("keep")
            with self.assertRaises(FileExistsError):
                remote.export(None, None, None, None, path)
            self.assertEqual(path.read_text(), "keep")
