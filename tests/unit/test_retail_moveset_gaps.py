"""Check evidence attribution without requiring the private recovery export."""
from collections import Counter
import csv
import unittest

from tools.analyze import retail_moveset_gaps as gaps


class MovesetGapsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.audit = gaps.audit_maps()
        with gaps.REPORT.open(encoding="ascii") as stream:
            cls.rows = list(csv.DictReader(stream, delimiter="\t"))
        cls.open = {r["entry"]: int(r["catalog_id"]) for r in cls.rows}

    def test_rebuild_links_and_order_for_published_ids(self):
        self.assertEqual(len(self.open), len(set(self.open.values())))
        self.assertEqual(self.audit.render(self.open), gaps.REPORT.read_bytes())
        self.assertEqual(Counter(r["priority"] for r in self.rows),
                         dict(scheduled=4, fixture=5, payload=36, installed=293,
                              direct=40, alternate=3, review=262))

    def test_selector_and_both_slot_tables_are_distinct(self):
        self.assertEqual(self.open["80069DD0"], 1393)
        self.assertEqual(len(self.audit.refs["80069DD0"]["direct"]), 6)
        tables = gaps.load("action-selector")["tick_dispatch"]["tables"]
        self.assertEqual([i for i, t in enumerate(tables["first"]["targets"]) if t in self.open], [9, 22, 23])
        self.assertFalse(self.open.keys() & set(tables["second"]["targets"]))
        self.assertNotIn("8006A104", self.open)

    def test_december_30_review_is_a_strict_subset(self):
        with gaps.REVIEW_REPORT.open(encoding="ascii") as stream:
            rows = list(csv.DictReader(stream, delimiter="\t"))
        self.assertEqual(len(rows), 96)
        self.assertTrue(all(r in self.rows and r["priority"] == "review" for r in rows))
        missing = {r["entry"]: int(r["catalog_id"]) for r in rows}
        self.assertEqual(self.audit.render(missing), gaps.REVIEW_REPORT.read_bytes())
        self.assertEqual([r["catalog_id"] for r in rows if "first-slot" in r["review"]], ["1208", "1231", "1233"])
        self.assertNotIn("80069DD0", missing)
        for entry, ident in (("800B5C5C", 2949), ("800E89D8", 4134), ("80104758", 4793)):
            self.assertEqual(missing.pop(entry), ident)
        self.assertEqual(len(missing), 93)
        self.assertEqual(self.audit.render(missing), gaps.FLIGHT_REPORT.read_bytes())
        for _, ident, entry, size in gaps.CONTACT_LINKS:
            self.assertEqual(missing.pop(entry), ident)
            self.assertEqual(self.audit.functions[entry]["size"], size)
        self.assertEqual(len(missing), 91)
        self.assertEqual(self.audit.render(missing), gaps.CONTACT_REPORT.read_bytes())
        with self.assertRaisesRegex(ValueError, "flight and contact"):
            gaps.contact_update(gaps.FLIGHT_REPORT, gaps.CONTACT_REPORT, missing, self.audit.functions)

    def test_normal_coverage_excludes_shared_and_alternate_paths(self):
        normal = {z: refs["installed"] for z, refs in self.audit.refs.items()
                  if "installed" in refs and ("shared", "-") not in refs["installed"]}
        phases = {z for z, links in normal.items() if any(role == "phase" for role, _ in links)}
        self.assertEqual((len(normal), len(phases)), (1746, 469))
        for entries, count, models in ((normal.keys(), 305, 153), (phases, 233, 113)):
            missing = entries & self.open.keys()
            self.assertEqual(len(missing), count)
            self.assertEqual(len({s[:4] for z in missing for _, s in normal[z]}), models)

    def test_call_owner_and_model_gates(self):
        self.assertEqual(self.audit.calls["800C9634"], ("800C95D8", "8004BEB8"))
        self.assertEqual(self.open["800C95D8"], 3414)
        self.assertIn(("B-check", "0802@8013CEB4"), self.audit.refs["8013CE30"]["scheduled"])
        # The common phase can call a relay whose reviewed model branches
        # cover two siblings. Its third model cannot inherit their release.
        self.assertIn(("phase", "0107:B-shot"), self.audit.refs["801309B8"]["installed"])
        self.assertEqual({s[:4] for _, s in self.audit.refs["801313BC"]["payload"]}, {"0103", "0106"})
        self.assertNotIn("installed", self.audit.refs["8013EDD8"])
        self.assertIn(("phase", "0802:X"), self.audit.refs["8013EDD8"]["alternate"])
        with self.assertRaises(ValueError):
            self.audit.call("800C9634", "fixture", "wrong", callee="8006DBE0")

    def test_catalog_rejects_duplicate_or_stale_rows(self):
        header = b"catalog_id\taddress\tretail_bytes\trecovery\n"
        row = b"1393\t80069DD0\t212\tunsolved\n"
        self.assertEqual(gaps.catalog(header + row, self.audit.functions, 1), {"80069DD0": 1393})
        for data in (row * 2, row.replace(b"212", b"216"), row.replace(b"unsolved", b"solved"),
                     row.replace(b"80069DD0", b"80069DD4"), b""):
            with self.subTest(data=data), self.assertRaises(ValueError):
                gaps.catalog(header + data, self.audit.functions, 1)
