"""Keep exact scheduled type-2 movement and bounded refill evidence separate."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type2_glide_cohort as glide


class RetailType2GlideCohortTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((glide.s.MAPS/"gg4e08-type2-glide-cohort.json").read_bytes())

    def test_source_identity_and_observed_controls(self):
        r = self.report
        self.assertEqual(r["prior_receipts"], glide.PRIOR)
        self.assertEqual((r["movement_type"], r["resource_policy"], r["observed_world_visits"],
                          r["matched_bounded_refill_controls"], r["scheduled_meter_debit_calls"]), (2, 2, 17100, 152, 0))
        self.assertEqual([(p["borg"], p["profile"], p["archive"]["member"]) for p in r["pilots"]],
                         [(p.borg, p.profile, 647+i) for i, p in enumerate(glide.PILOTS)])
        for p in r["pilots"]:
            observed = [(item["airborne_cache"], int(item["flags"], 16)&0x80, item["before"], item["after"])
                        for item in p["refill_controls"]]
            self.assertEqual(observed, [(a, f, [4000, delay, 1], [6000 if not (f or delay) else 4000, delay if f else 0, 1])
                                        for a in (1, 0) for f in (0, 128) for delay in (0, 1)])

    def test_returning_idle_does_not_reset_type2_count(self):
        for p in self.report["pilots"]:
            simple, glide_only, dash = p["cases"]
            self.assertEqual([c["ending_air_count"] for c in (simple, glide_only, dash)], [1, 2, 2])
            self.assertEqual([s for _, s, _ in dash["phases"]], [4, 5, 6, 8, 6, 18, 23, 24, 18, 6, 7, 0])
            for c in (simple, glide_only, dash):
                self.assertEqual(c["airborne_cache_cleared"], c["floor_contact"]+1)
                self.assertLessEqual(c["returned_idle"], 240)
                by_visit = {s["visit"]: s for s in c["samples"]}
                touch, cleared, idle = (by_visit[c[k]] for k in ("floor_contact", "airborne_cache_cleared", "returned_idle"))
                self.assertEqual((touch["airborne_cache"], cleared["airborne_cache"], idle["airborne_cache"]), (1, 0, 0))
                self.assertEqual({s["air_count"] for s in (touch, cleared, idle)}, {c["ending_air_count"]})

    def test_bounded_report_and_no_overwrite(self):
        with self.assertRaisesRegex(ValueError, "malformed type2-open"):
            glide.decode("", 0, [])
        with TemporaryDirectory() as tmp:
            target = Path(tmp)/"existing"
            target.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                glide.export(None, None, None, None, None, target)
            self.assertEqual(target.read_bytes(), b"keep")
