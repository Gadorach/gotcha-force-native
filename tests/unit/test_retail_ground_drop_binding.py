"""Do not promote standalone coefficients to unqualified actor bindings."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.analyze import retail_ground_drop_binding as b, retail_support_departure as departure
from tools.extract import retail_borg_roster as roster


class GroundDropBindingTest(unittest.TestCase):
    def test_census_is_not_a_roster_wide_policy(self):
        report = json.loads((b.MAPS/"gg4e08-ground-step-census.json").read_bytes())
        self.assertEqual(report["standalone_normal_count"], 206)
        self.assertEqual(report["selected_movement_types"]["0"], 138)
        self.assertFalse(report["runtime_scale_verified_for_census"])
        buckets = {r["unit_scale_limit"]: r for r in report["type_0_unit_scale_candidates"]}
        self.assertEqual({limit: r["count"] for limit, r in buckets.items()},
                         {35: 2, 40: 70, 50: 26, 60: 3, 70: 2, 80: 13, 140: 14, 150: 4, 200: 4})
        self.assertIn("gg4e08:0102", buckets[40]["members"])
        self.assertIn("gg4e08:0600", buckets[140]["members"])
        self.assertEqual(sum(r["count"] for r in buckets.values() if r["strict_100_unit_drop_at_unit_scale"]), 116)
        self.assertEqual(b.BINDINGS, {0x0102: 40, 0x0600: 140})

    def test_exact_normal_profile_and_source_identity(self):
        spec = bytes(432)
        invented_source = ((0x0102, 500, 250, "member", ((0, 432, sha256(spec).hexdigest()),)),)
        profile = (b"variant=normal\nbody-record=0\nhealth=250\n"
                   b"movement=grounded-v1|4.17|13|15\nwalk=0:1\n")
        original = {"source_level": 1, "retail_behavior_verified": False}
        proof = {"observed_step_limit": 40}
        with patch.object(departure, "ORDINARY", invented_source):
            receipt = dict(original)
            self.assertEqual(b.bind(0x0102, "member", spec, profile, receipt, proof),
                             profile+b"ground-drop-limit=40\n")
            self.assertEqual(receipt[b.TEST_KEY], proof)
            for bad, digest, values in (
                    (profile.replace(b"normal", b"edited"), "member", proof),
                    (profile.replace(b"0:1", b"0:1\nbody-motion=static-grounded"), "member", proof),
                    (profile+b"ground-drop-limit=40\n", "member", proof),
                    (profile, "other-member", proof), (profile, "member", {"observed_step_limit": 140})):
                receipt = dict(original)
                with self.assertRaises(ValueError):
                    b.bind(0x0102, digest, spec, bad, receipt, values)
                self.assertEqual(receipt, original)
        self.assertEqual(b.bind(0x0D03, "", b"", profile, {}, {}), profile)

    def test_preflight_and_output_refusal(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"new"
            with self.assertRaisesRegex(ValueError, "--ground-drop-limit-test requires"):
                roster.convert(None, None, None, dest, ground_drop_limit_test=True)
            self.assertFalse(dest.exists())
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                b.export(None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")
