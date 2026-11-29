"""Guard scheduled Fly accounting and the exact publication-only exception."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_type2_fly_cohort as fly


class RetailType2FlyCohortTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = json.loads((fly.s.MAPS/"gg4e08-type2-fly-cohort.json").read_bytes())

    def test_returning_exhaustion_and_fresh_press_controls(self):
        r = self.report
        self.assertEqual(r["prior_receipts"], fly.PRIOR)
        self.assertEqual((r["movement_type"], r["resource_policy"], r["matched_resource_visits"], r["actual_debit_calls"]),
                         (2, 2, 58520, 7372))
        self.assertEqual([(p["borg"], p["profile"]) for p in r["pilots"]], [(p.borg, p.profile) for p in fly.glide.PILOTS])
        for p in r["pilots"]:
            cases = p["cases"]
            self.assertEqual([c["observed_meter_charges"] for c in cases], [0, 121, 0, 121, 0, 121, 25])
            for i in (1, 3, 5, 6):
                c = cases[i]
                start, handoff, recovery = (c[k] for k in ("x_start", "handoff", "recovery"))
                self.assertEqual((start, handoff, recovery), (fly.STARTS[i], fly.STARTS[i]+4, 30 if i == 6 else fly.STARTS[i]+125))
                by_visit = {s["visit"]: s for s in c["samples"]}
                self.assertEqual([by_visit[n]["meter_after"] for n in (start, handoff, recovery)], [10000, 9550, 7630 if i == 6 else 0])
                self.assertEqual([v for _, _, v in c["refills"]], [9630, 10000] if i == 6 else [2000, 4000, 6000, 8000, 10000])
                self.assertEqual(by_visit[c["refills"][0][0]]["airborne_cache"], int(not (i == 6 and p["profile"] == "p137")))

    def test_only_beam_wings_publish_and_retire_three_owned_shapes(self):
        observed = set()
        for p in self.report["pilots"]:
            for c in p["cases"]:
                if c["owned_attack_publication_changes"]:
                    observed.add(p["borg"])
                    self.assertEqual(c["owned_attack_publication_changes"], [[c["handoff"]+1, 3], [c["recovery"], 0]])
        self.assertEqual(observed, {"gg4e08:0a03", "gg4e08:0a06"})

    def test_bounded_report_and_existing_output(self):
        with self.assertRaisesRegex(ValueError, "malformed type2-open"):
            fly.decode("", 0, [])
        with TemporaryDirectory() as tmp:
            target = Path(tmp)/"existing"
            target.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                fly.export(None, None, None, None, None, target)
            self.assertEqual(target.read_bytes(), b"keep")
