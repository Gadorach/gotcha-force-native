"""Record matching native seat retirements without activating their reserves."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze.retail_code_atlas import read_bounded


PRIOR = "docs/api-map/native-owned-body-release.json"
PRIOR_SHA256 = "f73fef64ff45bbaa8aaebd6d0b98a7bac28b8f141be1c8795c0fa5e5649eb3dc"


def decode(text):
    expected = "".join(f"gameplay-release: {seat} 145 1 5 1 90 60 2 continuation-required\n" for seat in (0, 1))
    if text != expected:
        raise ValueError("installed gameplay seat release changed")
    return [{
        "retired_seat": seat, "survivor_seat": 1-seat, "frozen_update": 145,
        "spent_windows_closed": 1, "numeric_history_edges_invalidated": 5, "journal_edges_removed": 1,
        "outgoing_damage_archived": 60, "force_after_ko": 90, "physical_seats": 2,
        "old_gameplay_definition_unbound": True, "unrelated_journal_events_preserved": True,
        "survivor_action_and_damage_preserved": True, "survivor_drew_with_its_original_texture_owner": True,
        "both_retirement_receipts_current": True, "reserve_body_still_detached": True,
        "world_result": "continuation-required", "successor_committed": False,
    } for seat in (0, 1)]


def export(native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("native gameplay release output already exists")
    prior = read_bounded(Path(__file__).resolve().parents[2]/PRIOR, 64 << 10)
    if sha256(prior).hexdigest() != PRIOR_SHA256:
        raise ValueError("owned-body release receipt changed")
    native, packages, art = (Path(p).resolve(strict=True) for p in (native, packages, art))
    unit = run([native], capture_output=True, text=True, timeout=30)
    if unit.returncode or unit.stderr or unit.stdout:
        raise ValueError(f"native gameplay release guard failed: {unit.stderr.strip()}")
    p = run([native, "--gameplay-release", packages, art], capture_output=True, text=True, timeout=40)
    if p.returncode or p.stderr:
        raise ValueError(f"native gameplay release failed: {p.stderr.strip()}")
    rows = decode(p.stdout)
    receipt = {
        "kind": "gf-native-gameplay-seat-release", "revision": 1,
        "prior_presentation_receipt": {"path": PRIOR, "sha256": PRIOR_SHA256}, "installed_controls": rows,
        "ownership_refusals": ["live carrier from either seat", "live field", "missing presentation receipt",
                               "foreign view", "partial texture return"],
        "scope": "Two normal Tau seats, one predeclared Time Bomber body, recording renderer. No replacement, resumed tick, or hardware claim.",
    }
    raw = (json.dumps(receipt, indent=2, sort_keys=True)+"\n").encode("ascii")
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
