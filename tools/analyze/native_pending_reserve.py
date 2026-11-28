"""Record a bound successor without inferring either readiness gate."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze.retail_code_atlas import read_bounded
from tools.analyze import retail_time_bomber_reserve as source


PRIOR = {
    "docs/api-map/native-gameplay-seat-release.json": "54b7b69a704d0fa5fca8a093980dfd66100bed20e5e2ed707c07fa7c7535e6b4",
    source.EVIDENCE: source.EVIDENCE_SHA256,
}


def decode(text):
    expected = "".join(f"pending-reserve: {seat} 145 2 220 10 3 220 90 99 2 0 0 continuation-required\n"
                       for seat in (0, 1))
    if text != expected:
        raise ValueError("installed pending reserve changed")
    return [{
        "seat": seat, "survivor_seat": 1-seat, "frozen_update": 145, "old_generation": 1, "new_generation": 2,
        "outgoing": "gg4e08:0807/normal", "incoming": "gg4e08:0106/normal",
        "incoming_hp": 220, "dormant_stock": [10, 3], "future_ko_cost": 220, "remaining_force": 90,
        "incoming_owned_textures": 99, "bound_rigid_parts": 2, "retirement_receipts_consumed": True,
        "survivor_draw_binding_unchanged": True, "survivor_state_preserved": True,
        "input_admitted": False, "receiving_target_admitted": False, "incoming_body_drawn": False,
        "world_result": "continuation-required",
    } for seat in (0, 1)]


def export(native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("native pending reserve output already exists")
    for name, digest in PRIOR.items():
        raw = read_bounded(Path(__file__).resolve().parents[2]/name, 64 << 10)
        if sha256(raw).hexdigest() != digest:
            raise ValueError(f"reserve prerequisite receipt changed: {name}")
    native, packages, art = (Path(p).resolve(strict=True) for p in (native, packages, art))
    p = run([native, "--pending-reserve", packages, art], capture_output=True, text=True, timeout=45)
    if p.returncode or p.stderr:
        raise ValueError(f"native pending reserve failed: {p.stderr.strip()}")
    rows = decode(p.stdout)
    raw = (json.dumps({
        "kind": "gf-native-pending-reserve", "revision": 1, "prior_receipts": PRIOR,
        "installed_controls": rows,
        "refusals": ["incumbent still bound", "foreign view", "open frame", "partial upload"],
        "partial_upload": {"attempted_handles_returned": True, "seat_remained_vacant": True, "upload_not_replayed": True},
        "scope": "Native two-seat grounded melee trial with recording renderer; no active reserve, input, collider or hardware claim.",
    }, indent=2, sort_keys=True)+"\n").encode("ascii")
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest()}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("native", "packages", "art", "output"):
        cli.add_argument(name, type=Path)
    args = cli.parse_args()
    print(json.dumps(export(args.native, args.packages, args.art, args.output), sort_keys=True))
