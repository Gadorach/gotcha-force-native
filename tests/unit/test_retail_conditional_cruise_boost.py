"""Keep the installer branch, actor record and authored cruise body separate."""
from dataclasses import replace
from hashlib import sha256
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
from unittest.mock import patch

from tools.analyze import retail_cruise_boost_conditional as cruise
from tools.extract import retail_borg_roster as roster


class ConditionalCruiseTest(unittest.TestCase):
    def test_receipt_resolves_type_10_without_binding_a_flyer(self):
        root = Path(__file__).resolve().parents[2]
        raw = (root/cruise.EVIDENCE).read_bytes()
        self.assertEqual(sha256(raw).hexdigest(), cruise.EVIDENCE_SHA256)
        data = json.loads(raw)
        self.assertEqual((data["normal_static_candidates"], data["combined_matched_borgs"],
                          data["matched_visits"], data["combined_matched_visits"]), (11, 10, 1889, 3621))
        rows = {c["borg"]: c for c in data["cases"]}
        for suffix in ("0505", "0511"):
            case = rows["gg4e08:"+suffix]
            self.assertEqual((case["exit_visit"], case["first_post_exit_visit"], case["refill_funded_repress"],
                              case["second_exit_visit"]),
                             (201, {"visit": 202, "meter_after": 2000}, {"visit": 203, "meter_after": 3950}, 283))
        self.assertEqual([rows["gg4e08:"+key]["record"] for key in ("061b", "0620")], [1, 2])
        self.assertEqual((rows["gg4e08:0d07"]["selected_movement_type"], rows["gg4e08:0d07"]["matched_visits"]), (10, 0))
        for key in ("0d06", "0d07"):
            self.assertFalse(rows["gg4e08:"+key]["native_cruise_binding"])

    def test_record_ordinal_is_not_the_visual_body_record(self):
        jet = cruise.BINDINGS[0x061B]
        row = bytearray(432)
        struct.pack_into(">7h", row, 4, 10000, 16, 50, 0, 0, 0, 50)
        struct.pack_into(">f", row, 0x64, 30.0)
        witness = replace(jet, record_sha256=sha256(row).hexdigest())
        absent = bytes(432)
        cruise.common.verify_record(witness, jet.member_sha256, absent+row)
        for bad in (row, row+absent):
            with self.assertRaises(ValueError):
                cruise.common.verify_record(witness, jet.member_sha256, bad)

    def test_requires_exact_animated_body_and_keeps_other_rules(self):
        jet = cruise.BINDINGS[0x0620]
        old = cruise.blue.row(cruise.blue.OLD)
        profile = b"variant=normal\nbody-record=0\ncruise-entry=4:6\n"+old+b"move=keep\n"
        original_receipt = {"source_level": 1, "retail_behavior_verified": False, "native_cruise": cruise.blue.OLD}
        with patch.object(cruise.common, "verify_record"):
            receipt = dict(original_receipt)
            self.assertEqual(cruise.bind(jet.model, "", b"", profile, receipt, {}),
                             profile.replace(old, cruise.blue.row(jet.native_fields)))
            self.assertEqual(receipt[cruise.TEST_KEY]["source_spec_record"], 2)
            for bad in (profile.replace(b"4:6", b"2:0"), profile+b"body-motion=static-cruise\n",
                        profile.replace(b"body-record=0", b"body-record=2")):
                receipt = dict(original_receipt)
                with self.assertRaises(ValueError):
                    cruise.bind(jet.model, "", b"", bad, receipt, {})
                self.assertEqual(receipt, original_receipt)
        for model in (0x0D06, 0x0D07):
            self.assertEqual(cruise.bind(model, "", b"", profile, None, {}), profile)

    def test_flag_refuses_missing_prerequisites(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp)/"new"
            with self.assertRaisesRegex(ValueError, "--conditional-cruise-boost-test requires"):
                roster.convert(None, None, None, dest, conditional_cruise_boost_test=True)
            self.assertFalse(dest.exists())
