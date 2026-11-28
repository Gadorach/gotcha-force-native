"""Follow the loaded zero-HP Remote sibling through terminal choice and both areas' returns."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from tools.analyze import retail_remote_area_policy as policy
from tools.analyze import retail_scene_bomb_cascade as time


s = policy.s
PRIOR = {
    "gg4e08-remote-area-policy.json": "306aec75b93b86738fb13d84988e172999cb38743e7964c5b76bdd03b05dc4af",
    "gg4e08-scene-bomb-cascade.json": "e7ab99d8cdff4e9fec41bb51ccd5ac9dba5e6e2f750f89f799aff7223c41101a",
}
CASES = ("all-resources", "no-carrier-cell", "no-descriptor-pair", "no-shape", "fresh-x-at-zero-hp")
FIRST_TERMINAL = 6
SECOND_ROOT = ("4401B57D", "4311095F", "439B0DF5")
PAIR_COUNTS = ((4, 9, 4), (4, 9, 4), (0, 2, 0))
TEXT = (
    (0x80039F6C, 240, "ea15e86d0428a669821b13e9d6131da6e5c4947d84970604cea6527186912e23"),
)


class Report:
    def __init__(self, text):
        self.lines = text.splitlines()
        self.pos = 0
        if not text.isascii() or len(text) > 8192:
            raise ValueError("Remote cascade report extent")

    def take(self, tag, fields):
        expected = tag + ": " + " ".join(map(str, fields))
        if self.pos >= len(self.lines) or self.lines[self.pos] != expected:
            raise ValueError(f"Remote cascade changed at row {self.pos+1}: {tag}")
        self.pos += 1


def joined_prefix(probe, prior):
    case = next(row for row in prior["cases"] if row["case"] == "sibling-through-first_hit")
    probe.take("remote-area-open", (174, 20, 42, "00070007"))
    for seat, row in enumerate(policy.BODIES):
        probe.take("remote-area-body", (seat, *row))
    probe.take("remote-area-ready", (1, 6, 595, 600, 40))
    for row in case["visits"]:
        n = row["visit"]
        resources = row["free_cells"]
        probe.take("remote-area-visit", (n, row["stock_after_world"], row["parent_phase"] or 0, row["child_phase"],
                                        int(row["shape_published"]), row["bound_shape_radius_bits"],
                                        resources["carriers"], resources["shapes"], resources["views"]))
        if n == 1:
            probe.take("remote-area-root", (*case["area_root_bits"], 22, case["area_token"]))
        if hit := row["body_hit"]:
            probe.take("remote-area-hit", (n, hit["recipient_seat"], hit["requested_hp"], hit["hp_after"], *hit["caster_credit"]))
        if hit := row["sibling_hit"]:
            probe.take("remote-area-sibling-hit", (n, hit["requested_hp"], hit["hp_after"], hit["incoming_latch"],
                                                  *hit["caster_credit"]))
    probe.take("remote-cascade-inlet", (5, 7, 595, 3, 2, 1, 39))


def area_phase(age):
    return 1 if age < 49 else 2 if age == 49 else 3 if age == 50 else 0


def decode(text, prior):
    probe = Report(text)
    joined_prefix(probe, prior)
    cases = []
    for arm, name in enumerate(CASES):
        no_cell, no_views, no_shape, fresh_x = (arm == i for i in range(1, 5))
        allocated = not no_cell and not no_views
        bound = allocated and not no_shape
        site = "800E0AAC" if fresh_x else "800E0B18"
        available = (1-int(no_cell), 1 if no_views else 39, 1-int(no_shape))
        probe.take("remote-cascade-request", (arm, FIRST_TERMINAL, site, 20, 595, int(fresh_x), 0, *available))
        if allocated:
            probe.take("remote-cascade-init", (arm, FIRST_TERMINAL, int(bound)))
        if bound:
            probe.take("remote-cascade-root", (arm, *SECOND_ROOT, 22, 4))
        samples = []
        pair = None
        last = 56 if bound else 51
        for n in range(FIRST_TERMINAL, last+1):
            if n == 7:
                probe.take("remote-cascade-stock", (arm, 7, "800E0E7C", 0, 7, 8))
            if n == 19 and bound:
                probe.take("remote-cascade-pair", (arm, 19, "43C1C000", *(v for row in PAIR_COUNTS for v in row)))
                pair = {
                    "visit": 19, "area_token": 4, "bound_radius_bits": "43C1C000",
                    "broad_passing_by_seat": [row[0] for row in PAIR_COUNTS],
                    "relationship_eligible_by_seat": [row[1] for row in PAIR_COUNTS],
                    "passing_both_by_seat": [row[2] for row in PAIR_COUNTS],
                    "body_hp_writes_this_visit": 0, "narrow_or_later_gate_resolved": False,
                }
            if n not in (6, 7, 8, 18, 23) and n < 49:
                continue
            sibling = 2 if n == 6 else 3 if n == 7 else 0
            first = area_phase(n)
            second = area_phase(n-5) if bound else sibling if allocated else 0
            second_shape = bound and n < 23
            published = (n < 18, second_shape and n >= 7)
            stock = 7 if n == 6 else 8
            opponents = 0 if n < 8 else 17
            hp = [180-opponents, 216, 56]
            cells = (3-int(no_cell)-bool(sibling)-bool(first)-bool(second),
                     3-int(no_shape)-published[0]-second_shape,
                     (4 if no_views else 42)-bool(sibling)-2*bool(first)-2*bool(second))
            probe.take("remote-cascade-visit", (arm, n, stock, sibling, first, second, int(second_shape),
                                               *map(int, published), *hp, opponents, 4, *cells))
            hit = None
            if n == 8:
                probe.take("remote-cascade-hit", (arm, 8, 3, 0, 180, 17))
                hit = {"area_token": 3, "recipient_seat": 0, "hp_before": 180, "hp_requested": 17, "hp_removed": 17}
            samples.append({
                "visit": n, "stock_after_world": stock, "sibling_phase": sibling or None,
                "area_phases": [first or None, second or None], "second_shape_bound": second_shape,
                "published": list(published), "hp_by_seat": hp, "caster_body_credit": [opponents, 4],
                "free_cells": dict(zip(("carriers", "shapes", "views"), cells, strict=True)), "body_hit": hit,
            })
        cases.append({
            "case": name, "fresh_x_at_terminal": fresh_x, "owner_latch_at_actor_end": fresh_x,
            "owner_latch_at_factory": False, "terminal_caller": site, "key": 20, "terminal_visit": FIRST_TERMINAL,
            "sibling_countdown_at_terminal": 595, "live_sibling_hp_at_request": 0,
            "offered_resources": dict(zip(("carrier_cells", "view_descriptors", "shapes"), available, strict=True)),
            "second_area_allocated": allocated, "second_area_bound": bound,
            "second_area_root_bits": list(SECOND_ROOT) if bound else None,
            "second_area_token": 4 if bound else None,
            "sibling_return": {"caller": "800E0E7C", "channel": 0, "visit": 7, "before": 7, "after": 8},
            "sibling_cell_return_visit": 8, "second_area_shape_return_visit": 23 if bound else None,
            "second_area_cell_return_visit": last if bound else 8 if allocated else None,
            "second_area_body_hp_writes": 0, "second_area_pair_probe": pair,
            "completed_coordinator_visits": last-5, "samples": samples,
        })
    if probe.pos != len(probe.lines):
        raise ValueError("extra Remote cascade report rows")
    return cases


def verify_source(image):
    time.verify_source(image)
    policy.command.context.verify_source(image)
    policy.tau.verify_source(image)
    s.verify_text(image, (*policy.team.TEXT, *TEXT))
    for site, target in ((0x8002DC58, 0x8002FD7C), (0x800E0AAC, 0x80085E00), (0x800E0E7C, 0x8006DE10)):
        s.link(image, site, target)


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote cascade output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    reports = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    prior = reports["gg4e08-remote-area-policy.json"]
    payload, rows = policy.qualify_payload(image, afs)
    cases = decode(s.fixture_report(fixture, dol, module, ("--world-remote-area-cascade",), payload), prior)
    time_cases = reports["gg4e08-scene-bomb-cascade.json"]["cases"]
    if any((c["second_bomb_stock_return_visit"]-c["request_visit"],
            c["second_bomb_carrier_return_visit"]-c["request_visit"]) != (1, 2) for c in time_cases):
        raise ValueError("Time Bomber cascade comparison changed")
    raw = s.encode({
        "kind": "gf-retail-remote-area-cascade", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "actors_by_seat": [row["borg"] for row in prior["actors_by_seat"]],
        "owner_seat": 1, "sibling_token": 2, "first_area_token": 3, "area_row": rows[1],
        "x_relative_inlet_visit": 5, "shared_prefix_coordinator_visits": 11, "cases": cases,
        "notes": [
            "The supplied inlet is a completed coordinator return after two real B payments, a real X, and the first area removing the sibling's one HP. No hit, stock, latch, timer or body data is patched in the retained prefix.",
            "Only available free cells or a fresh X edge vary in the follow-ups. Without a new X the zero-HP branch requests key 20; a fresh X takes the command branch in the same state.",
            "The sibling's stock returns at the original writer independently of the requested child's allocation and attack-only shape. The second area reuses the first parent's old cell if admitted, but has its own token and retains the original caster.",
            "The second area does not write body HP across this loaded window. One probe distinguishes relationship and broad geometry from actual accepted contact; it does not infer the narrow or later reason for no hit.",
            "This compares Time's prior relative parent-return boundary, not its geometry or recipients. No real-stage, visual rendering, modified inputs beyond the listed controls, hardware or native parity is claimed.",
        ],
    }, expanded=("cases",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "cases": len(cases), "shared_prefix_visits": 11,
            "coordinator_visits": 11+sum(row["completed_coordinator_visits"] for row in cases)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
