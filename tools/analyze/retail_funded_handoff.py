"""Join the original KO debit to queued replacement and native body preparation."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze import retail_force_round_result as result, retail_world_body_exit as handoff


s = handoff.s
PRIOR = {
    "gg4e08-world-ko-handoff.json": "ccdd39596629ed41d71caa2d3540b5a380a581bcae10abb5e59d8c11a2f71408",
    "gg4e08-world-force-result.json": "f5349d4c53539f605d44f83e16135eddb8f6d1c0092151eca68414dd6a27d9d9",
}


def decode(text):
    lines = text.splitlines()
    if len(text) > 4096 or len(lines) != 36:
        raise ValueError("funded handoff report extent")
    stock, funded = [], []
    for line in lines:
        (funded if line.startswith("world-ko-funded-") else stock).append(line)
    if funded != [
        "world-ko-funded-open: 180 1",
        "world-ko-funded-old: 0 27 180 0",
        "world-ko-funded-old: 1 27 90 0",
        "world-ko-funded-old: 1 65 90 0",
        "world-ko-funded-delivery: 90 0",
        "world-ko-funded-ready: 1 90 220 0",
        "world-ko-funded-ready: 83 90 220 0",
        "world-ko-funded-ready: 140 90 220 0",
    ]:
        raise ValueError("funded handoff changed the declared Force, debit, readiness or result")
    old, wait, new = handoff.decode("\n".join(stock)+"\n")
    return old, wait, new


def native_report(executable, packages):
    p = run([Path(executable).resolve(strict=True), "--installed", Path(packages).resolve(strict=True)],
            capture_output=True, text=True, timeout=30)
    if p.returncode or p.stderr or p.stdout != "native-reserve: 145 1 60 0 220 90 1 2 continuation-required\n":
        raise ValueError(f"native reserve body preparation changed: {p.stderr.strip()}")
    return {
        "seat": 1, "outgoing": "gg4e08:0807/normal", "declared_reserve": "gg4e08:0106/normal",
        "frozen_update": 145, "old_hp_before_round": 60, "old_hp_at_boundary": 0, "team_force_after_ko": 90,
        "reserve_profile_hp": 220, "body_prepared": True, "admitted_roster_slots": 2,
        "old_owner_released": False, "new_generation_committed": False,
        "reserve_pad_or_collision_published": False, "result": "continuation-required",
    }


def export(dol, afs, fixture, module, native, packages, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("funded handoff output already exists")
    dol = Path(dol).resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    result.end.verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    text = s.fixture_report(fixture, dol, module, ("--world-funded-handoff",), handoff.payload(afs))
    old, wait, new = decode(text)
    raw = s.encode({
        "kind": "gf-retail-funded-handoff", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "tau_member_sha256": handoff.moving.tau.MEMBER_SHA256,
        "time_bomber_member_sha256": handoff.replacement.MEMBER_SHA256, "prior_receipts": PRIOR,
        "source_trace_sha256": sha256(text.encode("ascii")).hexdigest(), "same_physical_seat": 1, "opening_visit": 174,
        "declared_queue": ["0807", "0106"], "force_before_hit": 180, "force_debit_enabled": True, "reserve_spend_enabled": False,
        "result_mask_through_first_replacement_receivers": 0,
        "original_survivor": {"force_after": 180, "remaining_hp": old[0]["world_boundaries"][0]["hp"]},
        "original_ko": {"requested_hp": old[1]["writer"]["requested_hp"], "removed_hp": old[1]["writer"]["removed_hp"],
                        "force_after_writer_leaf": 180, "force_after_world_visit_27": 90,
                        "archive_owner_return_and_request_visit": 65, "requested_member": 504},
        "original_declared_delivery": {
            "disc_call_resumed": False, "no_owner_wait": wait, "force_at_delivery": 90, "force_after_ready": 90,
            "old_generation": 1, "new_generation": 2, "incoming_hp": 220, "incoming_cached_future_ko_cost": 220,
            "incoming_stock": [10, 3], "first_processed_input_visit": 83, "first_ordinary_receivers_visit": 140,
            "restart_observations": new,
        },
        "native_exact_package_preparation": native_report(native, packages),
        "notes": [
            "Both loaded Tau arms use the same two-row queue and enabled Force gate. The lethal fork changes only current HP. The old body's cost debit belongs to the returning KO visit, not the HP leaf, the request, or the replacement delivery.",
            "The original queue admits the replacement with Force 90 although its own cached future KO cost is 220. This does not define initial roster purchase or a universal reserve budget rule.",
            "The native preparation only binds the exact installed reserve's detached body through the shared loader. It does not release the old live ownership, upload a new slot, or provide a readiness event.",
        ],
    }, expanded=("notes",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as file:
        file.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "original_observations": len(text.splitlines())}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "output"):
        cli.add_argument(name, type=Path)
    args = cli.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.output),
                     sort_keys=True))
