"""Join published GG4E08 evidence into a scoped, normal-roster progress index."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re

from tools.analyze.retail_projectile_census import ATLAS_SHA256, INSTALLERS_SHA256, encode, read_metadata
from tools.analyze.retail_code_atlas import read_bounded
from tools.analyze.retail_projectile_contact_tail import ROUTES as TYPE0_OPT_IN
from tools.extract.battle_initial_target import SOURCE_SHA256


DOCS = Path(__file__).resolve().parents[2]/"docs"
OUTPUT = DOCS/"api-map/gg4e08-recovery-coverage.json"
COUNT = 206
AXES = ("movement", "action", "combat", "resources", "forms")
GRADES = ("static", "source-bounded", "source-live", "native-authored", "native-matched", "blocked")
NORMAL = re.compile(r"gg4e08:[0-9a-f]{4}")
RECEIPTS = {
    "borg-api-map": "3cf95d15b42bf82bc3bd6552a60800c386bab9c44e83ec6e5dc7016520b5ec8a",
    "standalone-installers": INSTALLERS_SHA256,
    "code-atlas": ATLAS_SHA256,
    "action-input": "817a423d335e2634017f278737c772d83d8380713879f693f4ad1dac1c209325",
    "stock-startup": "07f97b6382f2f7cd8482dacf2892fc4d81ca12afce9ced9f93f70aada1687c3f",
    "normal-receiver-factors": "0af7ac6153cddbf852f43762755b8772883ec24c6c569e5ceb22d76747eea1b1",
    "roster-wall": "104eb2d5c17cc0188908fd48e9958a7d792a554d7de19e85fdee5f60d7293313",
    "ground-step-census": "c92820c91012e60c6d35ab802cc95c87fddb45d6eb5c198431f0023d1e87dbe0",
    "sasuke-air-points": "e347cab0866c4cf5ad41fcfd0a71d731ef79d040e14d5160e31920d4614b6e1d",
    "p125-air-points": "2d52f7f55236d7ed9953efbdda1a4415d5add74d6f937b719e5bbfe9d31f86ff",
    "live-dragon-air": "123b53b820b5d527094615f91f3831b72d11214eb1f86b6c4ea90e507125d9d3",
    "live-dragon-fall": "94b91ad06b676cf78ca10838819f9b75e9979099ce047b7ccf72b10eabfd057b",
    "dragon-air-cohort": "dbfb71dc5d82c2a53fb96b16999ff01ebfd3625657c5d50bda676f3e546759bf",
    "dragon-fall-cohort": "8a68575c5e834f923ffe96cfdec9047a708b6b0599c5474dbd4f1fb7c352c253",
    "type2-glide-cohort": "14935304bf1c54e6e26ae43ba70e1ab7f62d0d82c72a17bb4874bea04cf4c88a",
    "type2-fly-cohort": "c776ffbde15bdcf3ae56883df7dc7205d2888bdf791e925aa9630b125ce928c0",
    "cruise-boost-cohort": "27d651ee6dda99ba323a7c30d2976b1dbb105f52a58e0a75bb7157755e83b20d",
    "cruise-boost-conditional": "f1961847d6413deb1b0c098c7476df0c086c99eda01b217a3d2bd97e9b8d5421",
    "ledge-thresholds": "141eac346a13cf3f75288314a07948dc906f6e02b2d181d1c08aeddd9eab811f",
    "ledge-p076": "1912a5a9cbf419ad13168ab959c642e7afe0be3e2582428ca612ac3eac00c9ef",
    "ledge-p125": "92fdd481660781969414fd0f3d44664433c86236c50848198dbcd98abf06aed0",
    "bomber-b-sequence": "bc8df7ff402a9844d95fda5fd2158750ba512dc612aa7c2565730ea79afc7b78",
    "remote-x-sequence": "2ee8ea50a5c99b99ab5fe63938053aa27192d557acdcc225b2d4e7160cda92d9",
    "live-b-stock": "fb4ba1713a53d29cb23d8c762faa26e359a60be7edd0555198ef8331c0b8876c",
    "live-b-carrier": "67848772a5e9f76792db0737395b9dc08448e0a25f514f7f23c8927a5411dd64",
    "live-b-p125": "f523e91bc05b135c5d87c144c3b4b9b2fef1e4d36e8d9c384d9076ae825362a9",
    "live-b-p076": "3e0e6789913f22efef6b25d704d34f26bd7e2c1ed7d7c4d9b82983cfd0455d47",
    "live-rifle-team": "de83b92b7e4df04e7c4ef6c31b9c199b165e973ea989f62d1096508f24509583",
    "live-wire-stock": "e2228cdad6903910ce623667991aebbbddd353aa606ffe90f4952fccb31d9feb",
    "live-type60-siblings": "466e198c7b2e7bc1fc35de519fda41c093563d23fbdf86924f84b56b0fc83494",
    "type0-contact-cohort": "64a93a1058988c4e3d20162354f9752c94d98edd9f1d00beb7f54931d09df83e",
    "rifle-next-receiver": "6ebd399d481675d5f367d719dda04a3aea3c401a96f655c6845072c7ef5f35de",
    "native-stock-cue": "ee99e5f4da89b23d090e6d7a7a285ee0f2f19abfa6dd1ded8f2e759525103ba8",
    "native-size-carrier-cohort": "74a8555f25cb095397b01cca8b418b4995199adb9786eaa8ce9710251b854dfc",
}
NOTES = {
    "borg-controller-audit.md": "929f8d77c60034e971c8c9005e093ba92c56b37dd17c4509f06f4f04174e642f",
    "borg-movement-families.md": "0aaf8d61941a1e4b26e57a10d986fb5e6873aa5aee8e4e8b2d27d155f080db70",
    "type0-contact-cohort-checkpoint.md": "76c6950a37f5a884758715c973f6f2b31881fb3cece187748f73242f2f0c6bce",
    "live-rifle-team-checkpoint.md": "89c6516d1d24bc142b218f3ae28fa6a92755a3ea9a2bbd7d001b75f84ae73628",
}
DERIVED = {"borg-api-map", "native-stock-cue", "native-size-carrier-cohort"}


def inputs(root):
    sources, values = {}, {}
    for key, digest in RECEIPTS.items():
        path = f"api-map/gg4e08-{key}.json"
        value = read_metadata(root/path, digest)
        if value["revision"] != 1 or (key not in DERIVED and value.get("source_dol_sha256") != SOURCE_SHA256):
            raise ValueError(f"GG4E08 coverage source identity changed: {path}")
        values[key] = value
        sources[key] = {"path": path, "sha256": digest}
    for path, digest in NOTES.items():
        raw = read_bounded(root/path, 1 << 20)
        if sha256(raw).hexdigest() != digest:
            raise ValueError(f"coverage audit notes changed: {path}")
        sources[path] = {"path": path, "sha256": digest}
    return sources, values


def keyed(rows, field):
    result = {}
    for row in rows:
        ident = row[field]
        if NORMAL.fullmatch(ident) is None or ident in result:
            raise ValueError(f"malformed or duplicate normal roster identity: {ident}")
        result[ident] = row
    return result


def baseline(data):
    packages = keyed(data["borg-api-map"]["borgs"], "id")
    installed = keyed(data["standalone-installers"]["borgs"], "id")
    atlas_models = keyed(data["code-atlas"]["borgs"], "id")
    charge = keyed(data["action-input"]["borgs"], "id")
    stocks = keyed(data["stock-startup"]["models"], "borg")
    if (data["borg-api-map"]["roster_revision"] != "GG4E08" or len(packages) != COUNT
            or any(rows.keys() != packages.keys() for rows in (installed, atlas_models, charge, stocks))):
        raise ValueError("coverage baselines disagree on the normal roster")
    rows = {}
    for ident, package in sorted(packages.items()):
        original, static = installed[ident], atlas_models[ident]
        profile, record = original["profile"], original["spec_record"]
        if (profile not in static["profiles"] or original["installer"] != static["installer"]
                or original["installer"] != stocks[ident]["installer"]
                or record != charge[ident]["spec_record"] or record != stocks[ident]["spec_record"]
                or stocks[ident]["checked_levels"] != 10):
            raise ValueError(f"coverage baselines disagree on the installed normal profile: {ident}")
        if package["binding"]["retail_behavior_verified"] is not False or not package["capability"]:
            raise ValueError(f"coverage completion or playability needs manual review: {ident}")
        groups = data["code-atlas"]["profiles"][profile]["groups"]
        rows[ident] = {
            "id": ident, "name": package["name"], "collection_number": int(package["collection_number"]),
            "variant": "normal", "selected_actor_spec_record": record,
            "native_authored_capability": package["capability"], "retail_complete": False,
            "static_movement_type_candidates": package["movement"]["candidate_types"],
            "static_action": {"selected_profile": profile,
                              "selector_candidates": sum(row["classification"] == "selector-candidate"
                                                         for group in groups for row in group["rows"]),
                              "installed_charge_groups": sorted(original["enabled_charge_modes"])},
            "stock_startup_levels_observed": stocks[ident]["checked_levels"],
            "evidence": [],
        }
    if {r["collection_number"] for r in rows.values()} != set(range(1, COUNT+1)):
        raise ValueError("coverage baselines disagree on collection order")
    return rows


class Index:
    def __init__(self, rows, sources):
        self.rows, self.sources, self.claims = rows, sources, {}
        self.counts = {}

    def add(self, ref, axis, grade, source, scope, links, *, anchor=None):
        if ref in self.claims or axis not in AXES or grade not in GRADES or source not in self.sources:
            raise ValueError(f"invalid coverage claim definition: {ref}")
        self.claims[ref] = {"axis": axis, "grade": grade, "source": source, "scope": scope}
        if anchor is not None:
            self.claims[ref]["anchor"] = anchor
        seen = set()
        subjects = self.counts.setdefault((axis, grade), set())
        for ident, detail in links:
            row = self.rows.get(ident)
            token = (ident, json.dumps(detail, sort_keys=True))
            if row is None or token in seen or "ref" in detail or detail.get("role", "subject") not in ("subject", "receiver"):
                raise ValueError(f"unknown or duplicate scoped identity in {ref}: {ident}")
            seen.add(token)
            role = detail.get("role", "subject")
            row["evidence"].append({"ref": ref, **detail})
            if role == "subject":
                subjects.add(ident)
        if not seen:
            raise ValueError(f"coverage claim selected no rows: {ref}")

    def finish(self, data):
        profiles = {r["static_action"]["selected_profile"] for r in self.rows.values()}
        if len(profiles) != data["standalone-installers"]["counts"]["distinct_selected_profiles"]:
            raise ValueError("coverage selected profile total changed")
        for row in self.rows.values():
            row["evidence"].sort(key=lambda r: (r["ref"], json.dumps(r, sort_keys=True)))
        return {
            "kind": "gf-retail-recovery-coverage", "revision": 1, "roster_revision": "GG4E08",
            "summary": {
                "normal_borgs": COUNT, "authored_playable": len(self.rows),
                "retail_complete": sum(r["retail_complete"] for r in self.rows.values()),
                "retail_remaining": sum(not r["retail_complete"] for r in self.rows.values()),
                "selected_controller_profiles": len(profiles),
                "static_selector_rows_in_atlas": data["code-atlas"]["counts"]["roster"]["selector-candidate"],
                "distinct_subjects_by_axis_and_grade": {
                    axis: {grade: len(self.counts.get((axis, grade), ())) for grade in GRADES} for axis in AXES
                },
            },
            "sources": self.sources, "claims": self.claims, "borgs": list(self.rows.values()),
        }


def records(rows, field="borg", **details):
    return ((row[field], details) for row in rows)


def build(root=DOCS):
    sources, data = inputs(root)
    rows = baseline(data)
    index = Index(rows, sources)
    add = index.add
    add("selected-profile", "action", "static", "code-atlas",
        "Selector candidates of the installer-selected profile, not demonstrated input routes.",
        ((ident, {}) for ident in rows))
    add("normal-stock-startup", "resources", "source-bounded", "stock-startup",
        "Isolated level 1–10 stock and neutral-size startup only.", records(data["stock-startup"]["models"]))
    add("normal-receiver-factors", "combat", "source-bounded", "normal-receiver-factors",
        "Level-one constructor prefix and receiver-only amount cuts, not a hit or moveset.",
        records(data["normal-receiver-factors"]["records"]))
    add("wall-pass", "movement", "source-bounded", "roster-wall",
        "Original body queue against a declared wall, pose and unit scale; not live locomotion.",
        records(data["roster-wall"]["models"]))
    add("ground-step-candidate", "movement", "static", "ground-step-census",
        "Unit-scale threshold candidate; runtime scale and landing are not inferred.",
        ((ident, {"unscaled_limit": case["unit_scale_limit"]})
         for case in data["ground-step-census"]["type_0_unit_scale_candidates"] for ident in case["members"]))
    add("ledge-crossing", "movement", "source-live", "ledge-thresholds",
        "Scheduled short ledges at the listed drop heights; not arbitrary support or pose.",
        ((actor["borg"], {"drop_height": route["drop_height"], "unscaled_limit": actor["observed_unscaled_limit"]})
         for route in data["ledge-thresholds"]["routes"] for actor in route["actors"]))
    ledge_p076 = data["ledge-p076"]
    if (ledge_p076["controller_profile"] != "p076" or any(
            (rows[a["borg"]]["static_action"]["selected_profile"], rows[a["borg"]]["selected_actor_spec_record"]) != ("p076", 0)
            for a in ledge_p076["actors"])):
        raise ValueError("p076 ledge evidence escaped its exact normal walking profiles")
    crossings = [(case["borg"], {"drop_height": route["drop_height"], "stage": route["stage"],
                                  "source_falls": case["source_falls"]})
                 for route in ledge_p076["routes"] for case in route["cases"]]
    add("p076-live-ledge", "movement", "source-live", "ledge-p076",
        "Unedited upper and lower floors, unit-scale step, separate fall or snap and later idle.", crossings)
    add("p076-native-drop-verdict", "movement", "native-matched", "ledge-p076",
        "Downward endpoint decisions only. Native does not match original fall clocks or pose-clearance updates.", crossings)
    p125_ledge = data["ledge-p125"]
    if (p125_ledge["controller_profile"] != "p125" or any(
            (rows[a["borg"]]["static_action"]["selected_profile"], rows[a["borg"]]["selected_actor_spec_record"]) != ("p125", 0)
            for route in p125_ledge["cases"] for a in route["cases"][:3])):
        raise ValueError("p125 ledge evidence escaped its exact normal walking profiles")
    p125_steps = [(row["borg"], {"start_x": case["start"][0], "floor_to": row["crossing"]["to_floor"],
                               "source_falls": row["source_keeps_upper_y"]})
                  for case in p125_ledge["cases"] for row in case["cases"][:3]]
    add("p125-live-ledge", "movement", "source-live", "ledge-p125",
        "Exact st03 slope and flat alignments; source follow-up includes pose-adjusted floor contact.", p125_steps)
    add("p125-native-drop-verdict", "movement", "native-matched", "ledge-p125",
        "Flat endpoint support verdict only. No slope-equivalence or pose/fall-clock claim.",
        ((ident, step) for ident, step in p125_steps if step["source_falls"]))
    add("gred-takeoff-and-landing", "movement", "source-live", "borg-movement-families.md",
        "Selected scheduled takeoff, fall, dash and static-floor routes; some stop before landing completes.",
        (("gg4e08:0000", {}),), anchor="recovered-examples-and-remaining-limits")
    sasuke = data["sasuke-air-points"]["borg"]
    add("sasuke-air-point-branches", "movement", "source-bounded", "sasuke-air-points",
        "Original request and resource branches on the loaded actor with declared selector/readiness.",
        ((sasuke, {}),))
    add("sasuke-air-point-policy", "movement", "native-matched", "sasuke-air-points",
        "Separate jump points, dash and delayed grounded reset; no general movement match.", ((sasuke, {}),))
    p125_air = data["p125-air-points"]
    if (p125_air["controller_profile"] != "p125" or any(
            (rows[a["borg"]]["static_action"]["selected_profile"], rows[a["borg"]]["selected_actor_spec_record"]) != ("p125", 0)
            for a in p125_air["pilots"])):
        raise ValueError("p125 air-point evidence escaped its selected normal profiles")
    add("p125-air-point-branches", "movement", "source-bounded", "p125-air-points",
        "Loaded actors with declared fall, dash and relaunch inlets; not a live dash route.", records(p125_air["pilots"]))
    add("p125-scheduled-jump", "movement", "source-live", "p125-air-points",
        "One held jump through pose-adjusted landing and the later count reset, without seeded meter.",
        records(p125_air["pilots"]))
    add("p125-native-air-accounting", "movement", "native-matched", "p125-air-points",
        "Separate points, dash seed and delayed reset only; not source jump height, gating or motion timing.",
        records(p125_air["pilots"], jump_points=p125_air["air_point_limit"]))
    dragons = data["live-dragon-air"]
    if (dragons["movement_type"], dragons["resource_policy"]) != (4, 1) or any(
            a["profile"] not in ("p060", "p061") or
            (rows[a["borg"]]["static_action"]["selected_profile"], rows[a["borg"]]["selected_actor_spec_record"]) != (a["profile"], 0)
            for a in dragons["pilots"]):
        raise ValueError("live Dragon air evidence escaped its selected normal profiles")
    add("type4-dragon-scheduled-flight", "movement", "source-live", "live-dragon-air",
        "Ground flick, held jump or air dash through landing and refill; no full return from the landing selector.",
        records(dragons["pilots"]))
    add("type4-dragon-meter", "movement", "native-matched", "live-dragon-air",
        "Portable meter arithmetic against observed cache and charge inlets, not a native type-4 controller.",
        records(dragons["pilots"], meter_capacity=dragons["meter_capacity"]))
    fall = data["live-dragon-fall"]
    if ([(r["borg"], r["profile"]) for r in fall["pilots"]] != [(r["borg"], r["profile"]) for r in dragons["pilots"]]
            or fall["receiver"] != "gg4e08:000a"
            or any(r["source"]["group"] != 6 for r in fall["pilots"])):
        raise ValueError("live Dragon fall contact escaped its selected normal actors or wing group")
    add("type4-dragon-fall-contact", "combat", "source-live", "live-dragon-fall",
        "Both fall wings in opposite layouts: amount, HP, credit and landing unlink; not a native attack or re-hit binding.",
        [(r["borg"], {"attack_group": r["source"]["group"]}) for r in fall["pilots"]] +
        [(fall["receiver"], {"role": "receiver"})])
    cohort = data["dragon-air-cohort"]
    more = keyed(cohort["pilots"], "borg")
    first = {r["borg"] for r in dragons["pilots"]}
    candidates = {i for i, row in rows.items() if row["static_movement_type_candidates"] == [4]}
    if ((cohort["movement_type"], cohort["resource_policy"]) != (4, 1)
            or more.keys() & first or more.keys() | first != candidates
            or any((rows[i]["static_action"]["selected_profile"], rows[i]["selected_actor_spec_record"]) != (r["profile"], 0)
                   for i, r in more.items())):
        raise ValueError("second type-4 cohort does not complete the exact selected normal candidates")
    add("type4-dragon-cohort-flight", "movement", "source-live", "dragon-air-cohort",
        "Walk, jump and dash through contact and refill; dash returns to idle. Fall shapes are publication only.",
        records(cohort["pilots"]))
    add("type4-dragon-cohort-meter", "movement", "native-matched", "dragon-air-cohort",
        "Portable meter arithmetic using exact per-profile costs; does not bind type-4 motion or attacks.",
        [(i, {"meter_costs": r["meter_costs"], "meter_capacity": cohort["meter_capacity"]}) for i, r in more.items()])
    other_fall = data["dragon-fall-cohort"]
    other_wings = keyed(other_fall["pilots"], "borg")
    if (other_wings.keys() != more.keys() or other_fall["receiver"] != fall["receiver"]
            or any(r["profile"] != more[i]["profile"] or r["source"]["group"] not in (4, 6) for i, r in other_wings.items())):
        raise ValueError("second Dragon fall evidence escaped its normal movement cohort")
    receiver = (other_fall["receiver"], {"role": "receiver"})
    add("type4-dragon-cohort-fall-contact", "combat", "source-live", "dragon-fall-cohort",
        "Both wings reach the HP writer against Sasuke on six additional normals, then unpublish at landing.",
        [(i, {"attack_group": r["source"]["group"]}) for i, r in other_wings.items()]+[receiver])
    repeats = [(i, c) for i, r in other_wings.items() for c in r["cases"] if len(c["accepted_hits"]) > 1]
    if ([(i, c["layout"]) for i, c in repeats] != [("gg4e08:0504", "air-right"), ("gg4e08:0504", "air-left")]
            or any([h["token"] for h in c["accepted_hits"]] != [2, 3, 4] for _, c in repeats)):
        raise ValueError("Cosmic-only repeated contact evidence changed")
    add("cosmic-fall-token-rehit", "combat", "source-live", "dragon-fall-cohort",
        "Same wing hits on tokens 2, 3 and 4 in two jump controls; neutral receiver takes one hit per layout.",
        [("gg4e08:0504", {"observed_tokens": [2, 3, 4]}), receiver])
    glide = data["type2-glide-cohort"]
    wing = keyed(glide["pilots"], "borg")
    type2_candidates = {i for i, row in rows.items() if row["static_movement_type_candidates"] == [2]}
    if ((glide["movement_type"], glide["resource_policy"]) != (2, 2) or wing.keys() != type2_candidates
            or any((rows[i]["static_action"]["selected_profile"], rows[i]["selected_actor_spec_record"]) != (r["profile"], 0)
                   for i, r in wing.items())):
        raise ValueError("type-2 glide evidence escaped the exact selected normal cohort")
    add("type2-scheduled-glide", "movement", "source-live", "type2-glide-cohort",
        "Jump, relaunch, glide and glide dash to idle; used count survives landing. No X Fly or steered-glide contact.",
        records(glide["pilots"]))
    add("type2-bounded-refill", "movement", "native-matched", "type2-glide-cohort",
        "Bounded refill forks match shared meter arithmetic for bit 0x80 and delay, not live bit producers or native motion.",
        [(i, {"bounded_refill_controls": len(r["refill_controls"])}) for i, r in wing.items()])
    fly = data["type2-fly-cohort"]
    flying = keyed(fly["pilots"], "borg")
    if ((fly["movement_type"], fly["resource_policy"]) != (2, 2) or flying.keys() != wing.keys()
            or any(r["profile"] != wing[i]["profile"] for i, r in flying.items())):
        raise ValueError("Fly movement escaped the exact normal type-2 cohort")
    add("type2-physical-x-fly", "action", "source-live", "type2-fly-cohort",
        "Fresh X selects a movement state from idle, ascent or glide; not an ordinary or charged X action row.",
        records(fly["pilots"]))
    add("type2-scheduled-fly", "movement", "source-live", "type2-fly-cohort",
        "Fly, depletion or another X press, recovery and return to idle; no steered route or native trajectory.",
        records(fly["pilots"]))
    add("type2-fly-meter", "resources", "native-matched", "type2-fly-cohort",
        "Portable Fly meter arithmetic against live inhibit and debit visits; not a native Fly controller.",
        records(fly["pilots"]))
    beam_shapes = {i for i, r in flying.items() if any(c["owned_attack_publication_changes"] for c in r["cases"])}
    if beam_shapes != {"gg4e08:0a03", "gg4e08:0a06"}:
        raise ValueError("Fly shape-only scope escaped the exact Beam Wing pair")
    add("beam-wing-fly-publication", "combat", "source-live", "type2-fly-cohort",
        "Three actor-owned shapes publish after handoff and leave at recovery; no hit, HP or credit evidence.",
        [(i, {"owned_attack_shapes": 3}) for i in sorted(beam_shapes)])
    for name in ("cruise-boost-cohort", "cruise-boost-conditional"):
        cases = data[name]["cases"]
        for case in cases:
            if rows[case["borg"]]["selected_actor_spec_record"] != case["record"]:
                raise ValueError(f"boost evidence is not the selected normal actor record: {case['borg']}")
        matched = [c for c in cases if c["matched_visits"]]
        add(name, "movement", "native-matched", name,
            "Unit-rate boost meter and exit prefix only; not cruise flight or a motion match.",
            ((c["borg"], {"source_native_matched_visits": c["matched_visits"],
                          "receipt_native_cruise_binding": c["native_cruise_binding"]}) for c in matched))
        misses = [c for c in cases if not c["matched_visits"]]
        if misses:
            add("boost-selected-type-refusal", "movement", "blocked", name,
                "Actual normal installer selects another movement type; type-3 prefix does not apply.",
                ((c["borg"], {"selected_movement_type": c["selected_movement_type"]}) for c in misses))
    add("bomber-b-input", "action", "source-live", "bomber-b-sequence",
        "Loaded normal B cue with the documented placement/resource controls.",
        records(data["bomber-b-sequence"]["witnesses"]))
    remote = data["remote-x-sequence"]
    if remote["variant"] != "normal" or any(r["variant"] != "normal" for r in data["bomber-b-sequence"]["witnesses"]):
        raise ValueError("bomber cue observations do not describe the normal roster")
    add("remote-x-after-b", "action", "source-live", "remote-x-sequence",
        "X with two paid B placements in the declared setup, not arbitrary Remote X entry.",
        ((remote["actors_by_seat"][remote["owner_seat"]], {}),))
    no_cell = data["live-b-stock"]
    stock_subjects = [(ident, {}) for ident in sorted({r["borg"] for r in no_cell["cases"]})]
    add("ordinary-b-stock-visits", "resources", "source-live", "live-b-stock",
        "Actual B checks and paid requests with no carrier offered, not an emission.", stock_subjects)
    add("ordinary-b-stock", "resources", "native-matched", "live-b-stock",
        "Portable mode-0/1 clock math against the original visit schedule; not native buffering.", stock_subjects)
    add("ordinary-b-opening-stop", "action", "blocked", "live-b-stock",
        "The loaded fixture stops at an unsupported opening visual write before B, not a stock refusal.",
        ((no_cell["kung_fu_master_opening_stop"]["actor"], {}),))
    live_b = data["live-b-carrier"]
    add("ordinary-b-live-cue", "action", "source-live", "live-b-carrier",
        "One normal B press, through paid cue in the exact wide st42 layout.",
        ((r["borg"], {"type0_key": r["key"]}) for r in live_b["pilots"]))
    live_combat = [(r["borg"], {"type0_key": r["key"]}) for r in live_b["pilots"]]
    add("ordinary-b-live-tail", "combat", "source-live", "live-b-carrier",
        "Paid type-0 release, contact, HP and separate shape/carrier retirement on st42.",
        [*live_combat, (live_b["receiver"], {"role": "receiver"})])
    p125 = data["live-b-p125"]
    profile = p125["controller_profile"]
    if profile != "p125" or any((rows[r["borg"]]["static_action"]["selected_profile"],
                                 rows[r["borg"]]["selected_actor_spec_record"]) != (profile, 0) for r in p125["pilots"]):
        raise ValueError("live p125 evidence escaped its exact selected normal profiles")
    p125_links = [(r["borg"], {"type0_key": r["key"]}) for r in p125["pilots"]]
    add("p125-b-live-cue", "action", "source-live", "live-b-p125",
        "Three exact normal p125 models, one B press through the paid cue in the wide st42 layout.", p125_links)
    add("p125-b-live-tail", "combat", "source-live", "live-b-p125",
        "Shared hit and retirement timeline with distinct keys; no steering equivalence.",
        [*p125_links, (p125["receiver"], {"role": "receiver"})])
    add("p125-b-stock-visits", "resources", "source-live", "live-b-p125",
        "Stock debit survives both carrier and shape refusals; one nondepleting mode-0 press.", p125_links)
    add("p125-b-stock-fields", "resources", "native-matched", "live-b-p125",
        "Portable mode-0 stock states and call order; not native authored B timing.", p125_links)
    p076 = data["live-b-p076"]
    profile = p076["controller_profile"]
    if profile != "p076" or any((rows[r["borg"]]["static_action"]["selected_profile"],
                                 rows[r["borg"]]["selected_actor_spec_record"]) != (profile, 0) for r in p076["pilots"]):
        raise ValueError("live p076 evidence escaped its exact selected normal profiles")
    p076_links = [(r["borg"], {"ordered_type2_keys": [x["key"] for x in r["ordered_requests"]]}) for r in p076["pilots"]]
    add("p076-b-range-cues", "action", "source-live", "live-b-p076",
        "Same B press selects close or ranged at the two layouts; one paid ranged cue.", p076_links)
    add("p076-rifle-live-tail", "combat", "source-live", "live-b-p076",
        "Ordered single or paired carriers hit one receiver, then continue and retire later.",
        [*p076_links, (p076["receiver"], {"role": "receiver"})])
    add("p076-rifle-stock-visits", "resources", "source-live", "live-b-p076",
        "Single debit persists under zero-, one- and two-cell controls; requests are not admissions.", p076_links)
    add("p076-rifle-stock-fields", "resources", "native-matched", "live-b-p076",
        "Portable mode-0 stock math against the reported fanout, not a native carrier pool replay.", p076_links)
    rifle_team = data["live-rifle-team"]
    team_links = [(r["borg"], {"ordered_type2_keys": [x["key"] for x in r["ordered_requests"]]})
                  for r in rifle_team["pilots"]]
    if rifle_team["controller_profile"] != profile or team_links != p076_links:
        raise ValueError("live two-receiver proof escaped the paid p076 keys")
    add("p076-two-receiver-rifles", "combat", "source-live", "live-rifle-team",
        "Every admitted carrier keeps its identity across both original receivers; offset second control.",
        [*team_links, (rifle_team["receiver"], {"role": "receiver"})])
    add("p076-native-continuation", "combat", "native-matched", "live-rifle-team-checkpoint.md",
        "Two-receiver continuation semantics only, on exact authored opt-ins, not source damage or timing.",
        team_links, anchor="native-opt-in")
    wire = data["live-wire-stock"]
    add("wire-x-cue", "action", "source-live", "live-wire-stock",
        "One normal X press reaches the type-43 paid cue; linked contact is unqualified.", ((wire["pilot"], {}),))
    add("wire-live-stock", "resources", "source-live", "live-wire-stock",
        "Exact failure grants, later ownership cleanup and an admitted prefix, not an admitted lifetime.",
        ((wire["pilot"], {"channel": wire["stock_channel"]}),))
    add("wire-refusal-stock", "resources", "native-matched", "live-wire-stock",
        "Live failed-allocation stock grants and admitted prefix; only portable stock fields match.",
        ((wire["pilot"], {"channel": wire["stock_channel"]}),))
    type60 = [(r["caster"], {"type60_key": r["key"], "signed_step": r["signed_steps"]})
              for r in data["live-type60-siblings"]["cases"]]
    add("type60-live-x", "action", "source-live", "live-type60-siblings",
        "Known X launches on the shared layouts, not an arbitrary X input route.", type60)
    add("type60-size-contact", "combat", "source-live", "live-type60-siblings",
        "Signed-size contact on the shared layouts, not original type-33 rendering.", type60)
    add("type60-size-consumers", "combat", "native-matched", "live-type60-siblings",
        "Portable signed-size, support and core-radius consumers only; no carrier flight binding.", type60)
    type0 = data["type0-contact-cohort"]
    add("type0-detached-tail", "combat", "source-bounded", "type0-contact-cohort",
        "Direct factory, declared pose and receiver; fresh/duplicate/miss contact and custody, no input cue.",
        ((r["borg"], {"type0_key": r["key"]}) for r in type0["cases"]))
    add("type0-alternate-spec-refusal", "combat", "blocked", "type0-contact-cohort",
        "Census declines the listed route/spec; an installed normal model can select a nonzero spec.",
        ((r["borg"], {"type0_key": r["key"], "excluded_spec_record": r["spec_record"]})
         for r in type0["alternate_spec_refusals"]))
    detached = {(r["borg"], r["key"]) for r in type0["cases"]}
    joined = [(f"gg4e08:{m:04x}", r.key) for m, r in TYPE0_OPT_IN.items()]
    if not set(joined) <= detached or len(joined) != 15:
        raise ValueError("authored type-0 opt-ins escaped the replayed keys")
    add("type0-native-slot-interval", "combat", "native-matched", "type0-contact-cohort-checkpoint.md",
        "Scoped authored B slot return at hit +3 only. Damage, native contact closing and flight are not matched.",
        ((ident, {"type0_key": key}) for ident, key in joined), anchor="native-opt-in")
    rifle = data["rifle-next-receiver"]["credit"]
    add("rifle-next-receiver", "combat", "source-bounded", "rifle-next-receiver",
        "One paid rifle carrier reaches a second distinct receiver in a declared fixture, not a loaded duel.",
        ((rifle["borg"], {"type2_key": rifle["carrier_key"]}),))
    if data["native-stock-cue"]["live_b_stock_sha256"] != RECEIPTS["live-b-stock"]:
        raise ValueError("authored stock cue no longer describes the pinned live comparison")
    add("authored-stock-cue", "action", "native-authored", "native-stock-cue",
        "Installed/refit entry-stock and later release checks, not original Gold Hero buffering.",
        ((ident, {}) for ident in data["native-stock-cue"]["installed_gameplay_sha256"]))
    add("authored-size-cast", "combat", "native-authored", "native-size-carrier-cohort",
        "Pair-scoped authored carrier with signed-size lease and mask controls, not retail type-60 binding.",
        ((r["caster"], {"detached_type60_key": r["detached_source_key"]})
         for r in data["native-size-carrier-cohort"]["installed_cases"] if r["case"] == "allowed"))
    add_form_claims(index)
    return index.finish(data)


def add_form_claims(index):
    source = "borg-controller-audit.md"
    for ref, scope, members, destinations, anchor in (
        ("gold-form-prefix", "Paid entry, lower-lane rebind and guarded expiry/return prefixes.",
         ("0802",), ("0803",), "normal-gold-hero-temporary-form-and-deferred-return"),
        ("titan-cycle-prefix", "Both X rebind directions and the separate flag-return prefix; not retail Titan Tank.",
         ("0604",), ("0605",), "normal-titan-robot-cyclic-form-and-the-separate-titan-tank"),
        ("seiryu-fusion-prefix", "Exact two-slot handshake, team clock and guarded restore proposals.",
         ("0600", "0601"), ("0602", "0603"), "cyber-machine-seiryu-two-slot-battle-fusion"),
        ("machine-dragon-fusion-prefix", "Exact pair and Dragon-local entry gate; not catalogue Machine Dragon.",
         ("0511", "0512"), ("0513", "0514"), "machine-dragon-battle-result-versus-catalogue-entry"),
    ):
        links = [(f"gg4e08:{model}", {"participant_models": list(members), "destination_models": list(destinations)})
                 for model in members]
        index.add(ref+"-source", "forms", "source-bounded", source,
                  scope+" Declared transition state, not a live form.", links, anchor=anchor)
        index.add(ref, "forms", "native-matched", source,
                  scope+" Detached source fragments only; no live publish, split or actor admission.", links, anchor=anchor)


def query(result, value):
    key = value.strip().casefold()
    matches = [r for r in result["borgs"] if key in (r["id"], r["id"][7:], r["name"].casefold())]
    if len(matches) != 1:
        raise ValueError("expected an exact normal Borg ID or name")
    row = matches[0]
    claims = {r["ref"]: result["claims"][r["ref"]] for r in row["evidence"]}
    source_keys = {"borg-api-map", "standalone-installers", "action-input", "stock-startup", *(r["source"] for r in claims.values())}
    sources = {name: result["sources"][name] for name in sorted(source_keys)}
    return {"borg": row, "claims": claims, "sources": sources}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--output", type=Path, help="create a new coverage index")
    mode.add_argument("--check", action="store_true", help="compare against the checked-in coverage index")
    mode.add_argument("--borg", help="show one normal Borg by exact name or ID")
    opts = parser.parse_args(argv)
    if opts.output is not None and (opts.output.exists() or opts.output.is_symlink()):
        raise FileExistsError("coverage output already exists")
    result = build()
    if opts.borg:
        print(json.dumps(query(result, opts.borg), indent=2, ensure_ascii=False, sort_keys=True))
    elif opts.check or opts.output is not None:
        raw = encode(result, expanded=("borgs",))
        if opts.check:
            if read_bounded(OUTPUT, 1 << 20) != raw:
                raise ValueError("checked-in recovery coverage is stale")
            print("GG4E08 recovery coverage matches published evidence")
        else:
            with opts.output.open("xb") as stream:
                stream.write(raw)
    else:
        print(json.dumps(result["summary"], indent=2))


if __name__ == "__main__":
    main()
