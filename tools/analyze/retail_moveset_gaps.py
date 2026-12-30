"""Join the published GG4E08 unsolved catalog to normal Borg action evidence."""
import argparse
from collections import Counter, defaultdict
import csv
from hashlib import sha256
import io
import json
from pathlib import Path

from tools.analyze.retail_code_atlas import read_bounded
from tools.extract.battle_initial_target import SOURCE_SHA256


MAPS = Path(__file__).resolve().parents[2] / "docs/api-map"
REPORT = MAPS / "gg4e08-moveset-gaps.tsv"
REVIEW_REPORT = MAPS / "gg4e08-moveset-review-10974.tsv"
FLIGHT_REPORT = MAPS / "gg4e08-moveset-review-10977.tsv"
CONTACT_REPORT = MAPS / "gg4e08-moveset-review-10979.tsv"
CONTACT_TALLY = "0ee186f54fc0ce51c56c12bac4c87e6cffa8bdaf05d202d800f6d21cbadeb164"
CONTACT_LINKS = (("sub-4004-v4/result.json", 4004, "800E1B64", 372),
                 ("sub-6082-v3/result.json", 6082, "8013A1FC", 580))
ATLAS = "1bfb0ac7d8885156336b7de2e40e0019daca170b25b4afd762bf172662f36eae"
# Refresh these together from a single verified publication.
TALLY = "8343c402e5327bc241db669a81e6ed3dfc30299302443d127578f665998476cf"
EXPORT = "dc1393a7b11522c378d6a98ecb994b3434808d744368d8cc482cea7356d967b2"
SNAPSHOTS = {
    10410: (TALLY, EXPORT, REPORT),
    10974: ("ee9feefa63f56dc50190f78bce085c67bd46260d6a53ac7eb8e566457fc16994",
            "18c6f999533205e76aca34fdf9279704f9665bbed5da91a825cccb613c99239f", REVIEW_REPORT),
    10977: ("ff9aebc3d58cb5f7def34e1d5083783f0361285046617bafd4f8f6a806d5e422",
            "93d952e969abe99345b2d7938f9aae6b97413165771c7b6f52d7465189d5af53", FLIGHT_REPORT),
    10979: (CONTACT_TALLY, "dd3b259e60f062e6453bc9af18b45b12420a11d67fe6bc85b1e3330979daeb74", CONTACT_REPORT),
}
TIERS = ("scheduled", "fixture", "payload", "installed", "direct", "alternate", "review")
FAMILIES = ("type0", "type2", "small-projectile", "type4", "type5", "type9",
            "type11", "type32", "type76", "type89")


def load(name):
    raw = read_bounded(MAPS / f"gg4e08-{name}.json", 8 << 20)
    data = json.loads(raw)
    if data["source_dol_sha256"] != SOURCE_SHA256:
        raise ValueError(f"wrong DOL: {name}")
    if name == "code-atlas" and sha256(raw).hexdigest() != ATLAS:
        raise ValueError("unexpected atlas")
    return data


def catalog(raw, functions, expected):
    result, ids = {}, set()
    for row in csv.DictReader(io.StringIO(raw.decode("ascii")), delimiter="\t"):
        entry, ident = row["address"], int(row["catalog_id"])
        if (entry in result or ident in ids or row["recovery"] != "unsolved" or
                entry not in functions or functions[entry]["size"] != int(row["retail_bytes"])):
            raise ValueError(f"inconsistent catalog row: {ident} / {entry}")
        result[entry] = ident
        ids.add(ident)
    if len(result) != expected:
        raise ValueError("unsolved count")
    return result


def snapshot(tally, export, functions, credited=10410):
    raw = read_bounded(tally, 4 << 20)
    rows = read_bounded(export, 4 << 20)
    if (sha256(raw).hexdigest(), sha256(rows).hexdigest()) != SNAPSHOTS[credited][:2]:
        raise ValueError("expected the paired tally and unsolved export in the moveset handoff")
    published = json.loads(raw)
    totals = published["published_totals"]
    if published["target_dol_sha256"] != SOURCE_SHA256 or sum(totals) != len(functions) or sum(totals[:-1]) != credited:
        raise ValueError("tally disagrees with atlas")
    return catalog(rows, functions, totals[-1])


def contact_update(tally, update, missing, functions):
    """Check the two new links against the preceding export, without modifying it."""
    old = read_bounded(tally, 4 << 20)
    new = read_bounded(update, 4 << 20)
    if sha256(old).hexdigest() != SNAPSHOTS[10977][0] or sha256(new).hexdigest() != CONTACT_TALLY:
        raise ValueError("expected flight and contact tallies")
    current = json.loads(new)
    expected = json.loads(old)["receipt_scope"]
    result = missing.copy()
    for filename, ident, entry, size in CONTACT_LINKS:
        data = read_bounded(update.parent / "challenge" / filename, 1 << 20)
        expected["*/result.json"][filename] = sha256(data).hexdigest()
        receipt = json.loads(data)
        fn, = receipt["functions"]
        if (receipt["target_dol_sha256"] != SOURCE_SHA256 or receipt["classification"] != "exact-link" or
                (fn["id"], fn["vram"], fn["size"], fn["compiled_size"]) != (ident, int(entry, 16), size, size) or
                not fn["verified_original_split_equals_DOL"] or not fn["linked_bytes_equal"] or
                fn["original_sha256"] != fn["linked_sha256"] or functions[entry]["size"] != size or
                result.pop(entry, None) != ident):
            raise ValueError(f"invalid contact link: {entry}")
    if (expected != current["receipt_scope"] or current["target_dol_sha256"] != SOURCE_SHA256 or
            current["published_totals"][-1] != len(result)):
        raise ValueError("unexpected receipt changes in contact tally")
    return result


class Audit:
    def __init__(self, functions):
        self.functions = functions
        self.refs = defaultdict(lambda: defaultdict(set))
        self.calls = {}
        for entry, fn in functions.items():
            for offset, target, kind in fn.get("direct", ()):
                if kind != "call":
                    continue
                site = f"{int(entry, 16) + offset:08X}"
                if site in self.calls or not 0 <= offset < fn["size"]:
                    raise ValueError(f"invalid call site {site}")
                self.calls[site] = (entry, target)

    def add(self, entry, tier, role, context="-"):
        if entry not in self.functions:
            raise ValueError(f"unknown {role} entry {entry}")
        self.refs[entry][tier].add((role, context))

    def call(self, site, tier, role, actor=None, *, caller=None, callee=None):
        owner, target = self.calls[site]
        if (caller and owner != caller) or (callee and target != callee):
            raise ValueError(f"unexpected edge at {site}")
        context = f"{actor[7:]}@" if actor else ""
        self.add(owner, tier, role, context + site)
        self.add(target, tier, role + "-target", context + site)

    def profile(self, profile, model, tier):
        self.add(profile["main_handler"], tier, "main", model)
        for group in profile["groups"]:
            for row in group["rows"]:
                if row["classification"] != "selector-candidate":
                    continue
                route = row["code_path"]
                context = f"{model}:{group['group']}"
                for arm in route.get("guarded_families", [route]):
                    for key in ("family", "substate_entry", "direct_entry"):
                        if key in arm:
                            self.add(arm[key], tier, key, context)
                    for entry, _ in arm.get("phase_candidates", ()):
                        self.add(entry, tier, "phase", context)

    def actors(self, atlas, installed):
        for borg in atlas["borgs"]:
            chosen = installed[borg["id"]]
            model = borg["id"][7:]
            if chosen["installer"] != borg["installer"] or chosen["profile"] not in borg["profiles"]:
                raise ValueError(f"inconsistent installer: {model}")
            for key in ("installer", "pre_callback", "post_callback"):
                self.add(chosen[key], "installed", key, model)
            for name in borg["profiles"]:
                tier = "installed" if name == chosen["profile"] else "alternate"
                self.profile(atlas["profiles"][name], model, tier)

    def direct(self):
        # Do not propagate model identity through conditional calls, or
        # recursively include unrelated services under common callees.
        roots = [entry for entry, refs in self.refs.items()
                 if "installed" in refs or "payload" in refs or "fixture" in refs
                 or any(role.endswith("-update") for role, _ in refs.get("review", ()))]
        for entry in roots:
            for _, target, kind in self.functions[entry].get("direct", ()):
                if kind in ("call", "branch") and target in self.functions:
                    self.add(target, "direct", "callee-of", entry)

    def shared(self, atlas):
        controls = load("action-input")
        selector = load("action-selector")
        vm = load("program-cues")["vm"]
        stock = load("stock-lifecycle")["entries"]
        for entry in (controls["packet"]["consumer"], controls["conditioner"]["entry"],
                      controls["charge"]["entry"], controls["arbitration"]["entry"],
                      *(p["entry"] for p in controls["arbitration"]["probes"]),
                      *selector["functions"].values(), load("action-phase-gate")["entry"],
                      *(v for k, v in vm.items() if k != "opcode_table"),
                      *(v for k, v in stock.items() if k != "wrapper_refill_call"),
                      *(r["function"] for r in atlas["battle_roots"].values()),
                      "8008893C", "80088AA0", "8008AC80", "8008A65C"):
            self.add(entry, "installed", "shared")
        for lane, table in selector["tick_dispatch"]["tables"].items():
            for slot, entry in enumerate(table["targets"]):
                # All ordinary nonzero candidate pairs are [61,0].
                self.add(entry, "review", f"{lane}-slot", str(slot))
        for row in load("action-phase-gate")["callers"]:
            self.call(row["call"], "review", "gate", caller=row["function"], callee="80066838")
        for row in load("stock-returns")["indexed_return_calls"]:
            self.call(row["site"], "review", "return", caller=row["function"], callee=stock["direct_return"])
        # The VM and some unrelated systems also call these helpers. A
        # caller without an actor link is a lead, not an attributed move.
        for site, (entry, target) in self.calls.items():
            if target == stock["check_and_debit"]:
                self.add(entry, "review", "stock", site)
            if target == "8008AC80":
                self.add(entry, "review", "shape", site)

    def payloads(self, installed):
        for name in FAMILIES:
            data = load(name + "-roster")
            if data["code_atlas_sha256"] != ATLAS:
                raise ValueError(f"wrong call graph: {name}")
            sites = {row["site"]: row["function"] for row in data["call_sites"]}
            for site, owner in sites.items():
                self.call(site, "review", name, caller=owner)
            for row in data["candidates"]:
                actor = row["borg"]
                if row["profile"] != installed[actor]["profile"]:
                    raise ValueError(f"wrong release profile: {actor}")
                # The area/segment maps start at a parent factory. Only
                # the descendant site belongs to their indexed call list.
                if name in ("type4", "type5", "type9", "type11"):
                    parent = row.get("parent_call") or row["parent"]["site"]
                    self.call(parent, "payload", name + "-parent", actor)
                    if name == "type4":
                        selected = row["descendant_sites"]
                    elif name == "type5":
                        selected = row["descendant"]["sites"]
                    elif name == "type9":
                        selected = [row["descendant_site"]]
                    else:
                        selected = [row["segment_site"]]
                else:
                    selected = [row["site"]]
                for site in selected:
                    self.call(site, "payload", name, actor, caller=sites[site])
            for domain in [data, *data.get("domains", [])]:
                if "update" in domain:
                    self.add(domain["update"], "review", name + "-update")
                for field in ("phase_entries", "exit_subphase_entries"):
                    for entry in domain.get(field, ()):
                        self.add(entry, "review", name + "-update")
            for family, info in data.get("families", {}).items():
                self.add(info["selector"]["initializer"], "review", family + "-update")
            for link in data.get("parent_dispatch_links", []):
                for key in ("update", "callback"):
                    self.add(link[key], "review", f"type{link['type']}-update")
            for entry in (data.get("dispatch", {}).get("phases", []) +
                          data.get("type9_dispatch", {}).get("phase_entries", [])):
                self.add(entry, "review", name + "-update")

    def witnessed(self):
        self.add(load("action-selector")["functions"]["normal-selector"], "fixture", "normal-selector")
        for case in load("live-b-stock")["cases"]:
            for visit in case["snapshots"]:
                for call in visit["calls_after_refill"]:
                    self.call(call["caller"], "scheduled", "B-" + call["kind"], case["borg"])
        wire = load("live-wire-stock")
        for case in wire["cases"]:
            for call in case["cue_calls"]:
                self.call(call["site"], "scheduled", "wire-" + call["kind"], wire["pilot"])
        for name in ("live-b-p076", "live-b-p125"):
            data = load(name)
            for pilot in data["pilots"]:
                self.call(data.get("debit_site") or data["stock_debit_site"], "scheduled",
                          "B-debit", pilot["borg"], callee="8006DBE0")
                for site in ([r["site"] for r in pilot["ordered_requests"]]
                             if "ordered_requests" in pilot else [pilot["factory_site"]]):
                    self.call(site, "scheduled", "B-factory", pilot["borg"])
        # First observed calls in the original action input fixture.
        for actor, site, target in (("0600", "800C9634", "8004BEB8"), ("000a", "800FEEA4", "8004BEB8"),
                                    ("062a", "8016CC50", "80088AA0"), ("062a", "800677F0", "8003E0A8")):
            self.call(site, "fixture", "input", "gg4e08:" + actor, callee=target)
        rifle = load("attack-transactions")["machine_red"]
        self.add(rifle["release"], "fixture", "release", rifle["id"][7:])
        bucket = load("rifle-bucket")
        for field in ("bucket_pass", "carrier_callback", "class4_pass", "late_list_insert", "launch", "shape_callback"):
            self.add(bucket["dispatch"][field], "fixture", field, bucket["borg"][7:])
        beam = load("type71-contact")["source"]
        self.add(beam["factory"], "fixture", "type71", beam["borg"][7:])
        self.call(beam["parent_active_call"], "fixture", "segment", beam["borg"], callee="80139A6C")

    def render(self, missing):
        rows = []
        for entry in sorted(self.refs.keys() & missing.keys()):
            refs = self.refs[entry]
            tier = next(t for t in TIERS if t in refs)
            columns = []
            for t in TIERS:
                by_role = defaultdict(list)
                for role, context in sorted(refs.get(t, ())):
                    by_role[role].append(context)
                columns.append(";".join(f"{k}={','.join(v)}" for k, v in by_role.items()))
            rows.append((TIERS.index(tier), missing[entry], entry, columns))
        lines = ["\t".join(("catalog_id", "entry", "priority", *TIERS))]
        for index, ident, entry, columns in sorted(rows):
            lines.append("\t".join((str(ident), entry, TIERS[index], *(c or "-" for c in columns))))
        return ("\n".join(lines) + "\n").encode("ascii")


def audit_maps():
    atlas = load("code-atlas")
    installed = {b["id"]: b for b in load("standalone-installers")["borgs"]}
    audit = Audit(atlas["functions"])
    audit.actors(atlas, installed)
    audit.shared(atlas)
    audit.payloads(installed)
    audit.witnessed()
    audit.direct()
    return audit


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tally", type=Path)
    parser.add_argument("unsolved", type=Path)
    parser.add_argument("--credited", type=int, choices=sorted(SNAPSHOTS), default=10410,
                        help="select the matching published tally, export and report")
    parser.add_argument("--contact-tally", type=Path, help="verify the 10979 receipt delta on the 10977 pair")
    parser.add_argument("--output", type=Path, help="create a new report; default: check published report")
    args = parser.parse_args()
    audit = audit_maps()
    missing = snapshot(args.tally, args.unsolved, audit.functions, args.credited)
    reference = SNAPSHOTS[args.credited][2]
    if args.contact_tally:
        if args.credited != 10977:
            parser.error("--contact-tally requires the 10977 pair")
        missing = contact_update(args.tally, args.contact_tally, missing, audit.functions)
        reference = CONTACT_REPORT
    report = audit.render(missing)
    if args.output:
        with args.output.open("xb") as output:
            output.write(report)
    elif report != read_bounded(reference, 2 << 20):
        raise SystemExit("published moveset gap report differs")
    tiers = Counter(row.split("\t")[2] for row in report.decode().splitlines()[1:])
    print(f"{sum(tiers.values())} open functions by strongest link: {dict(tiers)}")


if __name__ == "__main__":
    main()
