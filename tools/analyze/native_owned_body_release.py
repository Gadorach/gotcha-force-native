"""Record two independent installed body releases, not a replacement commit."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze.retail_code_atlas import read_bounded


PRIOR = "docs/api-map/native-reserve-release-audit.json"
PRIOR_SHA256 = "86cdce838da31d0566d27fbb8f1a4a0cb04d389f49ac10efb82997378c10c061"


def decode(text):
    expected = "".join(f"owned-release: {seat} 145 10 10 1 0 continuation-required\n" for seat in (0, 1))
    if text != expected:
        raise ValueError("installed owned-body release changed")
    return [{
        "retired_presentation_seat": seat, "surviving_seat": 1-seat, "frozen_update": 145,
        "outgoing_texture_count_returned": 10, "survivor_texture_count_retained": 10,
        "outgoing_model_binding_expired": True, "surviving_model_binding_unchanged": True,
        "survivor_drew_with_its_own_textures": True, "outgoing_handle_sampled_after_retirement": False,
        "gameplay_old_incumbent_still_bound": True, "reserve_body_still_detached": True,
        "world_result": "continuation-required", "successor_committed": False,
    } for seat in (0, 1)]


def export(native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("native owned-body release output already exists")
    prior = read_bounded(Path(__file__).resolve().parents[2]/PRIOR, 64 << 10)
    if sha256(prior).hexdigest() != PRIOR_SHA256:
        raise ValueError("old release audit receipt changed")
    native, packages, art = (Path(p).resolve(strict=True) for p in (native, packages, art))
    p = run([native, "--owned-release", packages, art], capture_output=True, text=True, timeout=40)
    if p.returncode or p.stderr:
        raise ValueError(f"native owned-body release failed: {p.stderr.strip()}")
    rows = decode(p.stdout)
    receipt = {
        "kind": "gf-native-owned-body-release", "revision": 1,
        "prior_audit": {"path": PRIOR, "sha256": PRIOR_SHA256},
        "installed_controls": rows,
        "partial_backend_delete_control": {
            "complete_receipt_issued": False, "old_body_draws_disabled": True,
            "survivor_still_draws": True, "world_remains_frozen": True,
        },
        "scope": "Normal Tau body only, two-seat native trial with a recording backend. No gameplay release, parts, audio, physical GPU or replacement claim.",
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
