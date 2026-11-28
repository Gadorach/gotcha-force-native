"""Measure the loaded key-20 area clock, body relations and first sibling hit."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze import retail_melee_interruption as tau
from tools.analyze import retail_remote_x_sequence as command
from tools.analyze import retail_world_team_pair as team


s = command.s
PRIOR = {
    "gg4e08-remote-x-sequence.json": "2ee8ea50a5c99b99ab5fe63938053aa27192d557acdcc225b2d4e7160cda92d9",
    "gg4e08-scene-bomb-area.json": "3cda65239a0ad53cd13966de0a88715fbb82977b550227a99d80bddda670f75b",
    "gg4e08-type41-area-hp.json": command.area.AREA_HP_SHA256,
    "gg4e08-world-team-pair.json": "96611e18632969a3aa576a09c9b5b31e1af69b0bfbd2667c379a8730e06194f3",
}
BODIES = (
    ("000A", 0, 180, "43160000", "00000000", "43960000"),
    ("0107", 1, 220, "43E10000", "00000000", "43960000"),
    ("0807", 1, 60, "43B40000", "00000000", "433E0000"),
)
# Bin32 operands pinned by the two rows and independently checked against
# the complete bound-shape window, not just the first/maximum radius.
INITIAL, GAIN, CAP = "3C23D70A", "3DCCCCCD", "3FA00000"
RAW_RADIUS = 310
FIRST_PUBLISHED, SHAPE_RETURN, CARRIER_RETURN = 2, 18, 51
SIBLING_CUT = 5
HITS = {2: (1, "self", 4, 216, 0, 0), 3: (2, "ally", 4, 56, 0, 4), 8: (0, "opponent", 17, 163, 17, 4)}


def bits(value):
    return struct.pack(">f", value).hex().upper()


def f32(word):
    return struct.unpack(">f", bytes.fromhex(word))[0]


def shape_clock():
    scale = f32(INITIAL)
    for n in range(1, SHAPE_RETURN):
        yield n, bits(scale), bits(scale * RAW_RADIUS)
        scale = min(f32(CAP), f32(bits(scale + f32(GAIN))))


def decode(text):
    probe = command.placement.dual.scene.Report(text, 8 + CARRIER_RETURN + SIBLING_CUT + 7)
    probe.take("remote-area-open", (174, 20, 42, "00070007"))
    for seat, row in enumerate(BODIES):
        probe.take("remote-area-body", (seat, *row))
    clock = {n: (scale, radius) for n, scale, radius in shape_clock()}
    cases = []
    for sibling in (False, True):
        token = 2 + int(sibling)
        root = ("43C1171E", "43140C8F", "4395926F")
        probe.take("remote-area-ready", (int(sibling), 7-int(sibling), 595, 600 if sibling else 0, 41-int(sibling)))
        visits = []
        for n in range(1, (SIBLING_CUT if sibling else CARRIER_RETURN)+1):
            parent = n+1 if n < 3 else 0
            child = 1 if n < 49 else 2 if n == 49 else 3 if n == 50 else 0
            published = FIRST_PUBLISHED <= n < SHAPE_RETURN
            stock = 8-int(n == 1)-int(sibling)
            scale, radius = clock.get(n, (None, None))
            free_carriers = (1 if n < 3 else 2 if n < CARRIER_RETURN else 3)-int(sibling)
            free_shapes = (2 if n < SHAPE_RETURN else 3)-int(sibling)
            free_views = (39 if n < 3 else 40 if n < CARRIER_RETURN else 42)-int(sibling)
            probe.take("remote-area-visit", (n, stock, parent, child, int(published), radius or "00000000",
                                            free_carriers, free_shapes, free_views))
            if n == 1:
                probe.take("remote-area-root", (*root, 22, token))
            hit = fork = sibling_hit = None
            if n in HITS:
                seat, relation, requested, after, opponent, ally = HITS[n]
                probe.take("remote-area-hit", (n, seat, requested, after, opponent, ally))
                hit = {"recipient_seat": seat, "relation": relation, "token": token, "requested_hp": requested,
                       "hp_after": after, "received_ledger": requested, "caster_credit": [opponent, ally]}
                if n == 3 and not sibling:
                    probe.take("remote-area-opponent-fork", (3, 2, 17, 43, 17, 0))
                    fork = {"recipient_seat": 2, "declared_team": 0, "requested_hp": 17, "hp_after": 43,
                            "caster_credit": [17, 0], "same_published_pair_inlet": True}
            if sibling and n == SIBLING_CUT:
                probe.take("remote-area-sibling-hit", (n, 4, 0, 1, 0, 4))
                sibling_hit = {"requested_hp": 4, "hp_after": 0, "hp_removed": 1, "incoming_latch": 1,
                               "caster_credit": [0, 4], "next_terminal_visit_joined": False}
            visits.append({
                "visit": n, "stock_after_world": stock, "parent_phase": parent or None, "child_phase": child or None,
                "shape_published": published, "bound_shape_radius_bits": radius, "matched_scale_bits": scale,
                "free_cells": {"carriers": free_carriers, "shapes": free_shapes, "views": free_views},
                "body_hit": hit, "same_inlet_opponent_fork": fork, "sibling_hit": sibling_hit,
            })
        cases.append({"case": "sibling-through-first_hit" if sibling else "single-parent-full-return",
                      "b_payment_visits": [1, 6] if sibling else [1], "x_visit_after_b_start": 7,
                      "area_root_bits": list(root), "area_token": token, "visits": visits})
    return cases


def qualify_payload(image, afs):
    base = command.payload(image, afs)
    actors = (command.placement.dual.MODELS[0], command.placement.REMOTE)
    offset = sum(size for source in actors for _, size, _ in source[3])
    common = base[offset:offset+21504]
    rows, groups = command.area.area.area_rows(image, common)
    keys = []
    for key, group, index in ((19, 179, 26), (20, 180, 27)):
        row = rows[key]
        desc = next(d for d in groups if d["group"] == group)
        operands = (bits(row["initial_scale"]), bits(row["growth_operand"]), bits(row["scale_cap"]))
        if ((row["common_group"], row["visual_record"], row["hold_operand"], row["material_selector"], operands) !=
                (group, 22, 4, 0, (INITIAL, GAIN, CAP))
                or (desc["raw_radius"], desc["descriptor"], desc["reaction_index"], desc["raw_power"]) !=
                (RAW_RADIUS, 220+index, index, 20)):
            raise ValueError("Time/Remote terminal area operands changed")
        keys.append({"key": key, "table_row": row["row"], "group": group, "descriptor": desc["descriptor"],
                     "amount_row": desc["reaction_record"], "raw_power": 20})
    return base + tau.payload(afs)[:sum(size for _, size, _ in tau.ROLES)], keys


def compare_prior(cases, reports):
    time = reports["gg4e08-scene-bomb-area.json"]
    remote = reports["gg4e08-remote-x-sequence.json"]
    child = cases[0]["visits"]
    # The actual Time receipt uses parent-relative visits and has two
    # independent opening delays. Align only relative child clocks.
    for row in time["cases"]:
        if row["shape_cells_offered"] != 2:
            continue
        start = row["area_initializer_visit"]
        if (row["area_first_publish_visit"]-start+1, row["area_shape_return_visit"]-start+1,
            row["area_carrier_return_visit"]-start+1) != (FIRST_PUBLISHED, SHAPE_RETURN, CARRIER_RETURN):
            raise ValueError("Time area child-relative clock disagrees")
        for visit in row["samples"]:
            if visit["area_shape_published"] and visit["area_radius_bits"] != child[visit["visit_from_press"]-start]["bound_shape_radius_bits"]:
                raise ValueError("Time area radius disagrees at a retained source sample")
    source_x = next(c for c in remote["cases"] if c["case"] == "admitted")["visits"][1]["self_contact"]
    if source_x["hp_removed"] != child[1]["body_hit"]["requested_hp"]:
        raise ValueError("Remote self-hit changed between the two loaded layouts")
    isolated = reports["gg4e08-type41-area-hp.json"]["cases"]
    for model in ("gg4e08:0106", "gg4e08:0107"):
        rows = {row["case"]: row for row in isolated if row["borg"] == model}
        if (rows["near"]["hp_lost"], rows["ally-near"]["hp_lost"], rows["near"]["area_carrier_return_visit"]) != (17, 4, CARRIER_RETURN):
            raise ValueError("isolated Bomber area controls changed")


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote area policy output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    command.context.verify_source(image)
    command.area.verify_source(image)
    tau.verify_source(image)
    s.verify_text(image, team.TEXT)
    s.link(image, 0x8002DC58, 0x8002FD7C)
    reports = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, keys = qualify_payload(image, afs)
    cases = decode(s.fixture_report(fixture, dol, module, ("--world-remote-area-policy",), payload))
    compare_prior(cases, reports)
    raw = s.encode({
        "kind": "gf-retail-remote-area-policy", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "actors_by_seat": [{"borg": f"gg4e08:{model.lower()}", "team": side, "hp_at_open": hp, "position_bits": xyz}
                           for model, side, hp, *xyz in BODIES],
        "members_by_seat": [495, command.placement.REMOTE[1], tau.MEMBER],
        "owner_seat": 1, "opening_visit": 174, "source_boot_gqr5": "00070007",
        "static_area_rows": keys,
        "shape_clock": {"raw_radius": RAW_RADIUS, "initial_scale_bits": INITIAL, "gain_bits": GAIN, "cap_bits": CAP,
                        "hold_operand": 4, "first_publish": FIRST_PUBLISHED, "shape_return": SHAPE_RETURN,
                        "carrier_and_view_return": CARRIER_RETURN},
        "cases": cases,
        "notes": [
            "Three separately loaded normal actors share the original explicit start and initialized empty stage. The common collision and view archive are separate from all three actors.",
            "A real B and X create key 20; radii use the original binary32 scale clock and only describe the bound attack shape. The child keeps its carrier and two view cells past shape return.",
            "A discarded same-pair-inlet fork changes only the Tau receiver team byte. Retained actor order, gameplay geometry, and stock are never relabelled.",
            "The two-parent case stops after the original HP writer reaches the sibling. Its later terminal choice, resource binding and stock write are not joined.",
            "Time key 19 is a static and prior-receipt comparison, not a new three-body replay. No original rendering, native binding, hardware or full-game equivalence is claimed.",
        ],
    }, expanded=("cases",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "cases": len(cases), "area_visits": CARRIER_RETURN+SIBLING_CUT,
            "coordinator_visits": CARRIER_RETURN+SIBLING_CUT+12}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
