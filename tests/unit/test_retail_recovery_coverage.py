"""A scoped witness must not promote a whole Borg or another form."""
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_recovery_coverage as tracker


class RetailRecoveryCoverageTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.report = tracker.build()
        cls.rows = {row["id"]: row for row in cls.report["borgs"]}

    def test_generated_roster_and_separate_totals(self):
        report = self.report
        self.assertEqual(tracker.OUTPUT.read_bytes(), tracker.encode(report, expanded=("borgs",)))
        total = report["summary"]
        self.assertEqual((total["normal_borgs"], total["authored_playable"], total["retail_complete"],
                          total["retail_remaining"], total["selected_controller_profiles"]), (206, 206, 0, 206, 158))
        self.assertTrue(all(row["variant"] == "normal" and row["native_authored_capability"] and not row["retail_complete"]
                            for row in self.rows.values()))

    def test_cohort_counts_keys_separately_and_receivers_are_not_shooters(self):
        def linked(ref):
            return [(row["id"], claim) for row in self.rows.values() for claim in row["evidence"] if claim["ref"] == ref]

        cohort = linked("type0-detached-tail")
        self.assertEqual(len({(ident, row["type0_key"]) for ident, row in cohort}), 31)
        self.assertEqual(len({ident for ident, _ in cohort}), 25)
        self.assertEqual(len(linked("type0-native-slot-interval")), 15)
        live = linked("ordinary-b-live-tail")
        self.assertEqual({i for i, claim in live if claim.get("role") != "receiver"}, {"gg4e08:0801", "gg4e08:0802"})
        self.assertEqual({i for i, claim in live if claim.get("role") == "receiver"}, {"gg4e08:000a"})
        self.assertEqual(self.report["summary"]["distinct_subjects_by_axis_and_grade"]["combat"]["source-live"], 27)
        p125 = linked("p125-b-live-tail")
        self.assertEqual({(i, row["type0_key"]) for i, row in p125 if row.get("role") != "receiver"},
                         {("gg4e08:0900", 24), ("gg4e08:0908", 99), ("gg4e08:090d", 100)})
        p076 = linked("p076-rifle-live-tail")
        self.assertEqual({i: row["ordered_type2_keys"] for i, row in p076 if row.get("role") != "receiver"},
                         {"gg4e08:0600": [21], "gg4e08:0608": [51, 52], "gg4e08:0616": [62], "gg4e08:061c": [63, 64]})
        self.assertEqual({i for i, _ in linked("p076-native-continuation")}, {i for i, row in p076 if row.get("role") != "receiver"})
        self.assertEqual(self.report["summary"]["distinct_subjects_by_axis_and_grade"]["combat"]["native-matched"], 19)
        movement = linked("p076-native-drop-verdict")
        self.assertEqual(len(movement), 8)
        self.assertEqual({i for i, _ in movement}, {i for i, row in p076 if row.get("role") != "receiver"})
        p125_movement = linked("p125-native-drop-verdict")
        self.assertEqual({i for i, _ in p125_movement}, {i for i, row in p125 if row.get("role") != "receiver"})
        self.assertTrue(all(step["source_falls"] for _, step in p125_movement))
        accounting = linked("p125-native-air-accounting")
        self.assertEqual({i for i, _ in accounting}, {i for i, _ in p125_movement})
        self.assertEqual({r["jump_points"] for _, r in accounting}, {3})
        dragons = linked("type4-dragon-meter")
        self.assertEqual({i for i, _ in dragons}, {"gg4e08:0500", "gg4e08:0509", "gg4e08:050a", "gg4e08:050c", "gg4e08:0515", "gg4e08:0516"})
        self.assertEqual({r["meter_capacity"] for _, r in dragons}, {10000})
        fall = linked("type4-dragon-fall-contact")
        self.assertEqual({i for i, r in fall if r.get("role") == "receiver"}, {"gg4e08:000a"})
        self.assertEqual({i for i, r in fall if r.get("role") != "receiver"}, {i for i, _ in dragons})
        self.assertEqual({r["attack_group"] for _, r in fall if r.get("role") != "receiver"}, {6})
        cohort = linked("type4-dragon-cohort-meter")
        first = {i for i, _ in dragons}
        second = {i for i, _ in cohort}
        self.assertFalse(first & second)
        self.assertEqual(first | second, {i for i, row in self.rows.items() if row["static_movement_type_candidates"] == [4]})
        self.assertEqual({i for i, r in cohort if r["meter_costs"] == [150, 50, 200, 25]}, {"gg4e08:050f", "gg4e08:0512"})
        glide = linked("type2-scheduled-glide")
        refill = linked("type2-bounded-refill")
        self.assertEqual({i for i, _ in glide}, {i for i, row in self.rows.items() if row["static_movement_type_candidates"] == [2]})
        self.assertEqual({i: r["bounded_refill_controls"] for i, r in refill}, {i: 8 for i, _ in glide})
        self.assertEqual({i for i, _ in linked("type2-physical-x-fly")}, {i for i, _ in glide})
        self.assertEqual({i for i, _ in linked("type2-fly-meter")}, {i for i, _ in glide})
        self.assertEqual({i: r["owned_attack_shapes"] for i, r in linked("beam-wing-fly-publication")},
                         {"gg4e08:0a03": 3, "gg4e08:0a06": 3})
        self.assertEqual(self.report["summary"]["distinct_subjects_by_axis_and_grade"]["movement"]["native-matched"], 49)
        new_wings = {i: c["attack_group"] for i, c in linked("type4-dragon-cohort-fall-contact") if c.get("role") != "receiver"}
        self.assertEqual(new_wings.keys(), second)
        self.assertEqual({i for i, group in new_wings.items() if group == 4}, {"gg4e08:0504", "gg4e08:0510"})
        self.assertEqual({i: r for i, r in linked("cosmic-fall-token-rehit") if r.get("role") != "receiver"},
                         {"gg4e08:0504": {"ref": "cosmic-fall-token-rehit", "observed_tokens": [2, 3, 4]}})

    def test_nonzero_normal_record_and_forms_do_not_leak(self):
        row = self.rows["gg4e08:0620"]
        self.assertEqual(row["selected_actor_spec_record"], 2)
        self.assertIn("cruise-boost-conditional", {r["ref"] for r in row["evidence"]})
        self.assertEqual({(r["type0_key"], r["excluded_spec_record"]) for r in row["evidence"]
                          if r["ref"] == "type0-alternate-spec-refusal"}, {(93, 2), (94, 2)})
        self.assertNotIn("type0-detached-tail", {r["ref"] for r in row["evidence"]})

        gold = tracker.query(self.report, "Gold Hero")
        self.assertEqual(gold, tracker.query(self.report, "GG4E08:0802"))
        self.assertEqual(gold, tracker.query(self.report, "0802"))
        self.assertIn("ordinary-b-live-cue", gold["claims"])
        self.assertIn({"ref": "gold-form-prefix", "participant_models": ["0802"], "destination_models": ["0803"]},
                      gold["borg"]["evidence"])
        for model in ("050f", "0602", "0619"):
            claims = tracker.query(self.report, model)["claims"]
            self.assertFalse(any(row["axis"] == "forms" for row in claims.values()))
        with self.assertRaisesRegex(ValueError, "exact normal Borg"):
            tracker.query(self.report, "0803")

    def test_pinned_metadata_and_output_no_overwrite(self):
        with TemporaryDirectory() as tmp:
            root = Path(tmp)
            maps = root/"api-map"
            maps.mkdir()
            (maps/"gg4e08-borg-api-map.json").write_text("{}", encoding="ascii")
            with self.assertRaisesRegex(ValueError, "receipt identity mismatch"):
                tracker.build(root)
            target = root/"existing"
            target.write_text("keep", encoding="ascii")
            with self.assertRaises(FileExistsError):
                tracker.main(["--output", str(target)])
            self.assertEqual(target.read_text(encoding="ascii"), "keep")
