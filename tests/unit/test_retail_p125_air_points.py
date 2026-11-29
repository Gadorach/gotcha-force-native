"""Guard the p125 point chronology and exact normal package opt-in."""
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_p125_air as source, retail_p125_air_point_policy as binding
from tools.analyze import retail_sasuke_air_point_policy as shared
from tools.extract.retail_borg_roster import convert


class CountStores:
    sha256 = shared.SOURCE_SHA256
    text = {
        0x8006137C: bytes.fromhex("887F07477C6007754082000C38030001981F0747"),
        0x80055DE0: bytes.fromhex("800305E05400D7FE98030087"),
        0x80055A9C: bytes.fromhex("38000000981F0747"),
    }

    def read(self, at, size, kind):
        if kind != "text" or size != len(self.text[at]):
            raise ValueError("unexpected source proof extent")
        return self.text[at]


def authored():
    return {"source_level": 1, "retail_behavior_verified": False, "body_binding": "strict record zero",
            "air_action_budget": {"operand": "09F", "value": 3, "source": "combined jump and air-dash cap",
                                  "retail_behaviour_verified": False}}


class RetailP125AirPointTest(unittest.TestCase):
    def test_live_count_stays_through_landing_until_next_grounded_update(self):
        proof = source.s.read_metadata(source.s.MAPS/"gg4e08-p125-air-points.json", binding.EVIDENCE_SHA256)
        self.assertEqual((proof["bounded_branch_observations"], proof["returning_world_visits"]), (201, 324))
        jump = proof["live_jump"]
        self.assertEqual((jump["first_spend"], jump["static_contact"], jump["landing_entry"], jump["first_grounded_reset"]),
                         (13, 77, 78, 79))
        samples = {r["visit"]: r for r in jump["samples"]}
        self.assertEqual([samples[n]["points_used"] for n in (1, 12, 13, 77, 78, 79)], [0, 0, 1, 1, 1, 0])
        self.assertEqual([samples[n]["airborne_cache"] for n in (77, 78, 79)], [True, False, False])
        self.assertEqual({r["meter"] for r in samples.values()}, {10000})
        self.assertEqual(len({r["live_world_report_sha256"] for r in proof["pilots"]}), 1)

    def test_opt_in_only_replaces_the_exact_normal_point_rows(self):
        choices = binding.qualify(CountStores())
        self.assertEqual(set(choices), {0x0900, 0x0908, 0x090d})
        p = choices[0x0900]
        # Independent authored text input; the host smoke exercises the
        # real archived record and the actual installed gameplay text.
        spec = bytes(0x9F)+b"\x03"+bytes(432-0xA0)
        proof = {**p, "normal_spec_sha256": sha256(spec).hexdigest()}
        rows = b"variant=normal\nbody-record=0\nhealth=150\nmovement=grounded-v1|3|13|15\nair-action-budget=3\n"
        r = authored()
        self.assertEqual(binding.bind(0x0900, proof["normal_member_sha256"], spec, rows, r, proof),
                         rows.replace(shared.OLD+b"\n", b"\n".join(shared.POINT_ROWS)+b"\n"))
        self.assertFalse(r[binding.KEY]["retail_behavior_verified"])
        self.assertNotIn("air_action_budget", r)
        for changed, wrong_spec, member in (
                (rows.replace(b"variant=normal", b"variant=edited"), spec, proof["normal_member_sha256"]),
                (rows+b"air-dash=none\n", spec, proof["normal_member_sha256"]),
                (rows, bytes(432), proof["normal_member_sha256"]),
                (rows, spec, "0"*64)):
            r = authored()
            with self.assertRaises(ValueError):
                binding.bind(0x0900, member, wrong_spec, changed, r, proof)
            self.assertEqual(r, authored())
        self.assertEqual(binding.bind(0x0902, proof["normal_member_sha256"], spec, rows, r, proof), rows)

    def test_extraction_preflight_and_output_no_overwrite(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp)/"missing"
            with self.assertRaisesRegex(ValueError, "requires --basic-shot-test"):
                convert(None, None, None, path, p125_air_points_test=True)
            path.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                source.export(None, None, None, None, None, path)
            self.assertEqual(path.read_bytes(), b"keep")
