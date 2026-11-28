"""Join consecutive fresh B presses and paid placement in both loaded normal Bombers."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from tools.analyze import retail_bomber_b_context as context
from tools.analyze import retail_bomber_pose_binding as binding
from tools.analyze import retail_contact_frame_prefix as prefix
from tools.analyze import retail_world_b_placement as placement


s = placement.s
PRIOR = {
    binding.PRIOR: binding.PRIOR_SHA256,
    "gg4e08-world-b-placement.json": context.PRIOR["gg4e08-world-b-placement.json"],
    "gg4e08-contact-frame-prefix.json": "1e1f95f75fe1c24f47286fdc645446c71cedceb6591bd7b52ec87a5a63738e0a",
}
CASES = (
    ("blocked-then-held-past-reopen", "11001101"),
    ("fresh-at-earliest-reopen", "100001"),
    ("first-no-carrier", "100001"),
    ("first-no-shape", "100001"),
)
CLOCK_BITS = ("00000000", "3F800000", "40000000", "40400000", "40800000", "40A00000")
VISITS = sum(len(held) for _, held in CASES)


def decode(report, model):
    _, capacity, key, initial_pose, _, _, _, _ = placement.SCOPE[model]
    config, _ = context.CONFIGS[model]
    probe = placement.dual.scene.Report(report, 1 + VISITS)
    model_id = f"{model:04X}"
    probe.take("b-sequence-open", (model_id, 174, f"{config:08X}", capacity, 18, "00070007"))
    cases = []
    for path, (name, pad_b) in enumerate(CASES):
        visits = []
        clock, stock, active_poses, published, prior_held = 0, capacity, [], 0, False
        for n, byte in enumerate(pad_b, 1):
            held = byte == "1"
            fresh = held and not prior_held
            prior_held = held
            hook_clock = max(clock - 1, 0)
            pays = fresh and hook_clock == 0
            at_boundary = stock - int(pays)
            after_stock, after_clock = at_boundary, 5 if pays else hook_clock
            pose = (11 if model == placement.REMOTE[0] and at_boundary % 2 == 0 else initial_pose) if pays else 0
            if pays:
                if path == 2 and n == 1:
                    after_stock += 1
                else:
                    active_poses.append(pose)
                    published += int(path != 3 or n != 1)
            if path == 3:
                if n == 2:
                    after_stock += 1
                elif n == 3:
                    active_poses.clear()
            free_carriers = (0 if path == 2 and n == 1 else 2) - len(active_poses)
            free_shapes = (0 if path == 3 and n < 4 else 2) - published
            pose_mask = sum(1 << (p - 10) for p in set(active_poses))
            probe.take("b-sequence-visit", (model_id, path, n, int(held), int(fresh), CLOCK_BITS[1],
                                           CLOCK_BITS[clock], CLOCK_BITS[hook_clock], CLOCK_BITS[after_clock],
                                           stock, at_boundary, after_stock, int(pays), pose, len(active_poses),
                                           published, pose_mask, free_carriers, free_shapes))
            visits.append({
                "visit": n, "held_b": held, "fresh_b": fresh, "incoming_secondary_rate": 1,
                "counter_before": clock, "counter_at_hook": hook_clock, "counter_after_world": after_clock,
                "stock_before": stock, "stock_at_actor_boundary": at_boundary, "stock_after_world": after_stock,
                "factory_request": {"key": key, "pose": pose} if pays else None,
                "active_carriers": len(active_poses), "active_pose_tokens": sorted(set(active_poses)),
                "published_dual_role_shapes": published, "free_carrier_cells": free_carriers,
                "free_shape_cells": free_shapes,
            })
            stock, clock = after_stock, after_clock
        cases.append({
            "case": name, "initial_carrier_cells": 0 if path == 2 else 2, "initial_shape_cells": 0 if path == 3 else 2,
            "offer_after_visit": {"visit": 1, "carrier_cells": 2} if path == 2 else (
                {"visit": 3, "shape_cells": 2} if path == 3 else None),
            "visits": visits,
        })
    return cases


def verify_source(image):
    context.verify_source(image)
    s.verify_text(image, prefix.TEXT[:2])
    for site, target in ((0x80055590, 0x8005568C), (0x8013055C, 0x8006DBE0), (0x801305AC, 0x8006DBE0)):
        s.link(image, site, target)


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Bomber B sequence output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS / name, digest)
    inputs = placement.payloads(afs)
    witnesses = []
    for model, member, digest, _ in (placement.TIME, placement.REMOTE):
        name, _, _, _, _, _, _, site = placement.SCOPE[model]
        report = s.fixture_report(fixture, dol, module, (f"--world-{name}-b-sequence",), inputs[model])
        witnesses.append({
            "borg": f"gg4e08:{model:04x}", "variant": "normal", "owner_seat": 1,
            "afs_member": member, "member_sha256": digest, "factory_call_site": site,
            "installed_config": f"{context.CONFIGS[model][0]:08X}", "cases": decode(report, model),
        })
    raw = s.encode({
        "kind": "gf-retail-bomber-b-sequence", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "neutral_borg": "gg4e08:000a", "opening_visit": 174, "planar_separation": 300,
        "source_boot_gqr5": "00070007",
        "entries": {"early_counters": "8005568C", "owner_hook": "801304B8", "factory": "800E058C"},
        "fields": {"early_counter": "694", "incoming_secondary_rate": "1DC8", "stock_channel": 0},
        "witnesses": witnesses,
        "notes": [
            "Each case starts at the same archive-loaded open-scene inlet for that model, then retains successive coordinator returns. No case seeds or resets stock, cooldown, or processed pad state between visits.",
            "A fork observes the owner hook and the paid factory inlet or actor-pass end. A matching complete coordinator visit retains the actual stock, carrier and shape outcomes. The initialized empty stage and available pool cells are declared controls.",
            "Fresh B at a positive counter is not queued. On the first zero visit the held control does not fire, while a new edge does. Neither carrier nor shape refusal rewinds the counter.",
            "Remote's second pose follows post-debit stock, not the number of requests: a preceding refund repeats the first pose. No close callback or actor HP/credit change occurred.",
            "Unit-rate, neutral, normal-owner visits only. No native schedule, live slowdown, arena flight/contact, Remote X, terminal area or hardware equivalence is qualified.",
        ],
    }, expanded=("witnesses",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "cases": 2 * len(CASES), "coordinator_visits": 2 * VISITS}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
