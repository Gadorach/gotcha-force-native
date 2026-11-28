"""Record the installed native reserve blockers, without committing a seat."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze.retail_code_atlas import read_bounded


PRIOR = "docs/api-map/gg4e08-world-funded-handoff.json"
PRIOR_SHA256 = "3c0fdde847ed1fd66784b0d28f45193b7723011f462d195707570a6655e5c521"
REPORT = "reserve-audit: 145 1 1 1 5 1 0 0 10 1 1 1 continuation-required\n"


def decode(text):
    if text != REPORT:
        raise ValueError("installed reserve release audit changed")
    return {
        "frozen_update": 145, "seat": 1, "result": "continuation-required", "declared_reserve": "gg4e08:0106/normal",
        "outgoing": "gg4e08:0807/normal", "reserve_body_prepared": True,
        "gameplay": {
            "incumbent_still_bound": True, "contact_windows": 1, "spent_melee_windows": 1,
            "survivor_numeric_history_edges_to_seat": 5, "published_event_edges_to_seat": 1,
            "retained_carriers": 0, "deferred_effect_work": False,
            "neutral_pad_clears_input_not_history": True, "ko_debit_is_historical": True,
        },
        "presentation": {
            "current_incumbent_model_binding": True, "retained_shared_body_textures": 10,
            "private_release_refuses_shared_handle": True, "foreign_renderer_with_same_handle_refused": True,
            "interior_handle_reuse_does_not_preserve_receipt": True,
            "strong_model_borrow_detected": True, "open_frame_detected": True,
            "whole_view_drop_expires_both_model_bindings": True, "whole_view_drop_leaves_cached_texture": True,
            "renderer_shutdown_is_not_seat_retirement": True,
        },
        "successor_committed": False,
    }


def export(native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("native reserve audit output already exists")
    prior = read_bounded(Path(__file__).resolve().parents[2]/PRIOR, 64 << 10)
    if sha256(prior).hexdigest() != PRIOR_SHA256:
        raise ValueError("funded handoff receipt changed")
    native, packages, art = (Path(p).resolve(strict=True) for p in (native, packages, art))
    for args in ([], ["--release-audit", packages, art]):
        p = run([native, *args], capture_output=True, text=True, timeout=30)
        if p.returncode or p.stderr or (not args and p.stdout):
            raise ValueError(f"native reserve audit failed: {p.stderr.strip()}")
    receipt = {
        "kind": "gf-native-reserve-release-audit", "revision": 1,
        "prior_receipt": {"path": PRIOR, "sha256": PRIOR_SHA256}, "installed_control": decode(p.stdout),
        "authored_carrier_blocker_controls": ["carrier_owned_by_survivor", "carrier_owned_by_defeated_actor"],
        "scope": "Native CPU evaluation with a recording renderer, not hardware or a release/commit receipt",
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
