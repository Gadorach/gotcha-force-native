import unittest
from pathlib import Path

from tools.extract import borg_api_map as api

ROSTER = Path("local/retail-roster-dive-v17/borgs")


class BorgApiMapTest(unittest.TestCase):
    def test_operands_select_the_bound_record_and_keep_labelled_values(self):
        summary = {"movement_operands": {
            "class_installer_binding": {"selected_record": 1},
            "records": [{"record_sha256": "a", "operands": {"004": {"value": 1}}},
                        {"record_sha256": "b", "operands": {"02C": {"value": 10.0}}}]}}
        self.assertEqual(api._operands(summary),
                         {"record": 1, "record_sha256": "b", "values": {"02C": 10.0}})

    def test_operands_refuse_an_unbound_record(self):
        self.assertIsNone(api._operands({"movement_operands": {"class_installer_binding": {}}}))

    def test_actions_keep_only_the_neutral_rows(self):
        summary = {"action_candidates": {"profiles": [{
            "config": "1", "context_table": "2", "main_handler": "3",
            "groups": [{"group": "B-shot", "rows": [
                {"state": 0, "substate": 0, "selector": 44, "handler_pair": [61, 0],
                 "class_callback_candidate": "AA", "contexts": [[0, 0], [1, 1]]},
                {"state": 1, "substate": 2, "selector": 45, "handler_pair": [61, 0],
                 "class_callback_candidate": None, "contexts": [[3, 0]]}]}]}]}}
        groups = api._actions(summary)
        self.assertEqual(len(groups), 1)
        self.assertEqual(groups[0]["group"], "B-shot")
        self.assertEqual([row["selector"] for row in groups[0]["neutral_rows"]], [44])

    def test_capability_prefers_the_structured_sources(self):
        self.assertEqual(api._capability({"flying_field_source": {}}), "flying-field")
        self.assertEqual(api._capability({"staged_field_source": {}}), "staged-field")
        self.assertEqual(api._capability({"basic_melee_battle_test": {}}), "basic-melee")
        self.assertEqual(api._capability(
            {"basic_shot_battle_test": {"kind": "authored shot"}}), "authored shot")
        self.assertIsNone(api._capability({}))

    def test_audio_records_the_landing_file_and_unresolved_actions(self):
        import tempfile
        summary = {"sfx_bindings": {"landing_candidate": {"bank": "b", "tone": 3,
                                                          "trigger_qualified": False,
                                                          "lab_pcm": "audio/x.pcm"},
                                    "other": "unresolved"}}
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)
            missing = api._audio(summary, folder)
            self.assertFalse(missing["landing"]["pcm_present"])
            (folder / "audio").mkdir()
            (folder / "audio" / "x.pcm").write_bytes(b"1")
            present = api._audio(summary, folder)
            self.assertTrue(present["landing"]["pcm_present"])
            self.assertEqual(present["other_sfx"], "unresolved")
            self.assertFalse(present["landing"]["trigger_qualified"])

    def test_audio_counts_recovered_action_routes(self):
        cues = [{"routes": [{"a": 1}, {"b": 2}]}, {"routes": [{"c": 3}]}]
        out = api._audio({}, Path("."), cues)
        self.assertEqual(out["recovered_action_cues"], 2)
        self.assertEqual(out["recovered_action_routes"], 3)
        self.assertEqual(api._audio({}, Path("."), ())["recovered_action_routes"], 0)

    def test_binding_reports_authored_fields_for_both_receipt_shapes(self):
        shaped = api._binding({"basic_shot_battle_test": {
            "authored": {"damage": 8, "note": "authored"},
            "source_profile": {"callback": "8000AAAA"},
            "retail_behavior_verified": False}})
        self.assertEqual(shaped["authored_fields"], ["damage", "note"])
        self.assertEqual(shaped["source_fields"], ["callback"])
        self.assertFalse(shaped["retail_behavior_verified"])
        plain = api._binding({"basic_shot_battle_test": {"authored": "plain note"}})
        self.assertEqual(plain["authored_fields"], [])
        self.assertEqual(plain["authored_note"], "plain note")
        self.assertIsNone(api._binding({})["capability"])

    def test_declared_int_reads_an_emitted_gameplay_rule(self):
        import tempfile
        with tempfile.TemporaryDirectory() as name:
            path = Path(name) / "gameplay.txt"
            self.assertIsNone(api._declared_int(path, "pose-ground-offset"))
            path.write_text("movement=grounded-v1|4.17|13|15\npose-ground-offset=83\n")
            self.assertEqual(api._declared_int(path, "pose-ground-offset"), 83)
            path.write_text("pose-ground-offset=oops\n")
            self.assertIsNone(api._declared_int(path, "pose-ground-offset"))

    def test_bound_audio_reads_the_declared_keys(self):
        import tempfile
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)
            self.assertEqual(api._bound_audio(folder),
                             {"landing": None, "action": [], "launch": [], "release": [], "impact": []})
            (folder / "gameplay.txt").write_text(
                "movement-sound=landing|audio/lab-landing.pcm\n"
                "action-sound=basic-shot|audio/action-0.pcm\n"
                "launch-sound=shot|audio/launch.pcm\n")
            bound = api._bound_audio(folder)
            self.assertEqual(bound["landing"], "audio/lab-landing.pcm")
            self.assertEqual(bound["action"], ["basic-shot|audio/action-0.pcm"])
            self.assertEqual(bound["launch"], ["shot|audio/launch.pcm"])
            self.assertEqual(bound["release"], [])
            self.assertEqual(bound["impact"], [])
            (folder / "gameplay.txt").write_text(
                "ground-entry-sound=jump|audio/jump.pcm\n"
                "air-dash-sound=audio/burst.pcm\n"
                "ground-entry-sound=landing|audio/land.pcm\n")
            bound = api._bound_audio(folder)
            self.assertIsNone(bound["landing"])
            self.assertEqual(bound["air_dash"], "audio/burst.pcm")
            self.assertEqual(bound["ground_entries"], ["jump|audio/jump.pcm", "landing|audio/land.pcm"])

    def test_stock_channels_summarise_the_recovered_operands(self):
        self.assertIsNone(api._stock_channels(None))
        self.assertIsNone(api._stock_channels([]))
        rows = [{"channel": 0, "levels": [{"initial": 10, "limit": 10, "mode": 0, "preset": 90},
                                         {"initial": 10, "limit": 10, "mode": 0, "preset": 90}]},
                {"channel": 1, "levels": [{"initial": 5, "limit": 5, "mode": 0, "preset": 300}]}]
        self.assertEqual(api._stock_channels(rows),
                         [{"channel": 0, "initial": 10, "limit": 10, "mode": 0, "preset": 90},
                          {"channel": 1, "initial": 5, "limit": 5, "mode": 0, "preset": 300}])

    @unittest.skipUnless(ROSTER.is_dir(), "local roster export")
    def test_map_states_that_it_carries_no_asset_bytes(self):
        data = api.build(ROSTER)
        self.assertGreaterEqual(data["borg_count"], 206)
        self.assertIn("no model, texture or audio bytes", data["kind"])
        entry = next(item for item in data["borgs"] if item["id"] == "gg4e08:0e01")
        self.assertEqual(entry["movement"]["operands"]["values"]["004"], 10000)
        self.assertEqual(entry["capability"], "flying-field")
        self.assertTrue(entry["actions"])


if __name__ == "__main__":
    unittest.main()
