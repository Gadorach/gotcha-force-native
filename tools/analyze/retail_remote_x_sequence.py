"""Join normal Remote Bomber's X edge, parent selection and area admission in the loaded scene."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from tools.analyze import retail_bomber_b_context as context
from tools.analyze import retail_scene_bomb_area as area
from tools.analyze import retail_world_b_placement as placement


s = placement.s
PRIOR = {
    "gg4e08-bomber-b-sequence.json": "bc8df7ff402a9844d95fda5fd2158750ba512dc612aa7c2565730ea79afc7b78",
    "gg4e08-type41-bucket.json": area.world.BUCKET_SHA256,
    "gg4e08-contact-effect-source-art.json": area.SOURCE_ART_SHA256,
}
CASES = (
    ("x-at-full-stock", False, 0, 0, 14, 2),
    ("admitted", False, 3, 3, 12, 3),
    ("no-area-cell-then-new-press", True, 2, 3, 12, 7),
    ("no-area-descriptor-pair", False, 3, 3, 1, 3),
    ("no-area-shape", True, 3, 2, 12, 3),
    ("admitted-reversed-cells", True, 3, 3, 12, 3),
)
# Order: unconsumed latch, free kind-3 cells, free descriptors, free shape cells.
REQUEST_INLETS = {
    (1, 1): (0, 1, 12, 1),
    (2, 1): (0, 0, 12, 1),
    (2, 5): (0, 1, 13, 2),
    (3, 1): (0, 1, 1, 1),
    (4, 1): (0, 1, 12, 0),
    (5, 1): (0, 1, 12, 1),
}
CLOCK = ("40800000", "40400000", "40000000", "3F800000", "00000000", "00000000", "00000000")
COMMAND_VISITS = sum(row[-1] for row in CASES)


def decode(report):
    probe = placement.dual.scene.Report(report, 1 + len(CASES) + COMMAND_VISITS + 3)
    probe.take("remote-x-open", (174, "80336060", 8, 18, "00070007"))
    cases = []
    for path, (name, reversed_cells, cells, shapes, descriptors, length) in enumerate(CASES):
        ready = path != 0
        stock = 6 if ready else 8
        countdowns = [595, 600] if ready else []
        probe.take("remote-x-ready", (path, int(reversed_cells), cells, shapes, stock,
                                      *(countdowns or (0, 0)), descriptors, 2 * int(ready)))
        visits = []
        for n in range(1, length+1):
            held = n != 4
            fresh = n in (1, 5)
            inlet = REQUEST_INLETS.get((path, n))
            selected = (1 if n == 1 else 2) if inlet else 0
            returned = ready and (n == 2 or n == 6)
            clock_bits = CLOCK[n-1] if ready else "00000000"
            first_phase = n+1 if ready and n <= 2 else 0
            second_phase = (1 if n <= 4 else 2 if n == 5 else 3 if n == 6 else 0) if ready else 0
            area_slot = (3 if path in (1, 4, 5) else 2 if path == 2 and n >= 5 else 0)
            if path == 4 and n == 3:
                area_slot = 0
            area_phase = (n+1 if path == 4 else 1) if area_slot else 0
            bound = area_phase == 1
            published = bound and n not in (1, 5)
            self_contact = published and n in (2, 6)
            parent_shapes = (first_phase == 1) + (second_phase == 1)
            after = stock + int(returned)
            hp = 216 if published else 220
            probe.take("remote-x-visit", (
                path, n, int(held), int(fresh), clock_bits, int(bool(inlet)), stock, after, int(returned), selected,
                "".join(f"{x:02X}" for x in (inlet or (0, 0, 0, 0))), first_phase, second_phase, area_slot, area_phase,
                int(bound), int(published), parent_shapes + int(published), 18 + parent_shapes, 180, hp,
            ))
            hit = None
            if self_contact:
                probe.take("remote-x-self", (path, n, "8002F1D8", 4, 220, 216, 3))
                hit = {"recipient_seat": 1, "hp_requested": 4, "hp_removed": 4, "accepted_area_token": 3}
            visits.append({
                "visit_from_first_x": n, "held_x": held, "fresh_x": fresh, "b_counter_at_actor_pass_end_bits": clock_bits,
                "owner_latch_at_actor_pass_end": bool(inlet), "owner_latch_at_world_end": False,
                "stock_before": stock, "stock_after_actor_pass": stock, "stock_after_world": after,
                "retirement_writer": {"caller": "800E0E7C", "seat": 1, "channel": 0} if returned else None,
                "area_request": {
                    "caller": "800E0AAC", "key": 20, "selected_parent_in_placement_order": selected,
                    "point": "selected-parent-root", "owner_latch_at_request": False,
                    "free_carrier_cells": inlet[1], "free_view_descriptors": inlet[2], "free_shape_cells": inlet[3],
                } if inlet else None,
                "parent_phase_by_placement_order": [first_phase or None, second_phase or None] if ready else [],
                "active_area_cell": area_slot or None, "area_phase": area_phase or None,
                "area_shape_bound": bound, "area_shape_published": published,
                "attack_shapes": parent_shapes + int(published), "ordinary_receivers": 18 + parent_shapes,
                "hp_by_seat": [180, hp], "owner_received_damage": 220-hp, "owner_outgoing_damage_credit": 0,
                "self_contact": hit,
            })
            stock = after
        cases.append({
            "case": name, "reverse_parent_cell_offer": reversed_cells,
            "kind3_cells_offered": cells, "shape_cells_offered": shapes, "free_view_descriptors_at_first_x": descriptors,
            "b_prelude_visits": 6 if ready else 0, "b_payment_visits": [1, 6] if ready else [],
            "b_stock_after_debit": [7, 6] if ready else [], "b_factory_poses": [12, 11] if ready else [],
            "parent_countdowns_at_first_x_inlet": countdowns, "visits": visits,
        })
    return cases


def payload(image, afs):
    inputs = placement.payloads(afs)[placement.REMOTE[0]]
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        common = area.area.common_bank(s.RetailArchive(stream))
        if s.archive_stamp(stream) != stamp:
            raise ValueError("Remote X common bank input changed")
    rows, groups = area.area.area_rows(image, common)
    key = rows[20]
    shape = next(g for g in groups if g["group"] == key["common_group"])
    if ((key["common_group"], key["visual_record"], key["hold_operand"], key["material_selector"]) != (180, 22, 4, 0)
            or (shape["descriptor"], shape["reaction_index"], shape["reaction_record"], shape["raw_power"])
            != (247, 27, "802C49E8", 20)):
        raise ValueError("Remote X common key-20 row changed")
    view = next(raw for slot, raw in area.art.source_blocks(afs) if slot == 1)
    return inputs + common + view


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote X sequence output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    context.verify_source(image)
    area.verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS / name, digest)
    cases = decode(s.fixture_report(fixture, dol, module, ("--world-remote-x-sequence",), payload(image, afs)))
    _, member, digest, _ = placement.REMOTE
    raw = s.encode({
        "kind": "gf-retail-remote-x-sequence", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "actors_by_seat": ["gg4e08:000a", "gg4e08:0107"], "owner_seat": 1,
        "variant": "normal", "afs_member": member, "member_sha256": digest, "opening_visit": 174,
        "planar_separation": 300, "source_boot_gqr5": "00070007",
        "parent": {"type": 41, "key": 3, "stock_channel": 0, "owner_latch_field": "6F7"},
        "area": {"type": 5, "key": 20, "visual_record": 22, "common_group": 180, "descriptor": 247,
                 "amount_index": 27, "amount_record": "802C49E8"},
        "cases": cases,
        "notes": [
            "Five cases use two actual paid B edges with natural countdowns, roots and bucket order. The full-stock case uses no parents. No case seeds the latch. Only available resources and initial free-cell order vary.",
            "Parallel forks from each exact visit observe the actor pass, stock writer and any self-HP writer. A retained complete coordinator call observes the request, parent closure and child outcomes.",
            "A fresh X below cap arms before the bucket and clears before calling the factory. Resource refusal does not retarget the sibling or alter the parent stock-return schedule.",
            "The selected parent closes its own shape on the command visit. Stock returns on the next visit and the carrier retires one visit later. Held X does not carry another command.",
            "Any child shape is separate and attack-only. One bounded self contact was observed per admitted child at first publication; this is not a full area lifetime, opponent or ally comparison, native binding, or hardware claim.",
        ],
    }, expanded=("cases",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "cases": len(cases), "command_visits": COMMAND_VISITS,
            "coordinator_visits": COMMAND_VISITS + sum(case["b_prelude_visits"] for case in cases)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
