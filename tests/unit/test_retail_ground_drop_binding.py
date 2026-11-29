"""Do not promote standalone coefficients to unqualified actor bindings."""
from hashlib import sha256
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.analyze import retail_ground_drop_binding as b, retail_ledge_thresholds as short, retail_support_departure as departure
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
                     (profile+b"scaled-ground-drop-limit=entering-scale-v1|40\n", "member", proof),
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
            with self.assertRaisesRegex(ValueError, "--ground-drop-short-ledge-test requires"):
                roster.convert(None, None, None, dest, ground_drop_short_ledge_test=True)
            self.assertFalse(dest.exists())
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                b.export(None, dest)
            self.assertEqual(dest.read_bytes(), b"keep")

    def test_short_flag_needs_named_discriminating_runtime_crossing(self):
        evidence = b.metadata(b.SHORT_LEDGE, b.SHORT_LEDGE_SHA256)
        classes = {case[0]: {"unit_scale_limit": case[3], "config": case[4], "profile": actor["class_profile"],
                             "class_step_bits": short.d.bits(case[3])}
                   for route in evidence["routes"] for actor in route["actors"]
                   for case in short.cohort.CASES if actor["borg"] == f"gg4e08:{case[0]:04x}"}
        proofs = b.short_witnesses(evidence, classes)
        self.assertEqual({model: (p["observed_step_limit"], p["observed_drop_height"], p["source_keeps_upper_y"])
                          for model, p in proofs.items()}, {10: (40, 45, True), 4: (50, 50, False), 0x501: (70, 70, False)})
        self.assertNotIn(0x0629, proofs)  # witnessed but does not distinguish the default
        evidence["routes"][1]["actors"][1]["native_default_keeps_upper_y"] = False
        with self.assertRaisesRegex(ValueError, "does not distinguish"):
            b.short_witnesses(evidence, classes)

    def test_short_charge_body_binding_preserves_combat_receipt(self):
        spec = bytes(432)
        model, member, hp, limit, config, sizes, _ = short.cohort.CASES[1]
        source = ((model, member, hp, limit, config, sizes, "member"),)
        bind_source = {model: (limit, 446, 50, sha256(spec).hexdigest())}
        profile = (b"variant=normal\nbody-record=0\nhealth=200\n"
                   b"movement=grounded-v1|5.42|13|15\nwalk=0:1\n")
        generated = {"source_profile": {"button": "x", "entry_leaf": "80162804"}, "preview_clip": "none",
                     "retail_behavior_verified": False}
        proof = {"source_evidence": b.SHORT_LEDGE, "source_evidence_sha256": b.SHORT_LEDGE_SHA256,
                 "source_stage_member": 446, "observed_drop_height": 50, "observed_step_limit": 50}
        with patch.object(short.cohort, "CASES", source), patch.object(b, "SHORT_BINDINGS", bind_source):
            receipt = dict(generated)
            self.assertEqual(b.bind(model, "member", spec, profile, receipt, proof), profile+b"ground-drop-limit=50\n")
            self.assertEqual(receipt, generated)
            for bad_receipt in ({**receipt, "source_profile": {"button": "x"}}, {**receipt, "source_level": 2}):
                with self.assertRaises(ValueError):
                    b.bind(model, "member", spec, profile, bad_receipt, proof)
            for wrong in ({**proof, "observed_drop_height": 45}, {**proof, "source_evidence_sha256": "other"}):
                with self.assertRaisesRegex(ValueError, "pinned crossing evidence"):
                    b.bind(model, "member", spec, profile, receipt, wrong)
