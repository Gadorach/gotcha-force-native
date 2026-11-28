"""Record native reserve input, receiver publication and resumed melee separately."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_time_bomber_reserve as source
from tools.analyze.retail_code_atlas import read_bounded


PRIOR = {
    "docs/api-map/native-pending-reserve.json": "ee965bbc62cc4d167d882ccf24c859bd885215e6d6aae47fb89d8572c294cee2",
    source.EVIDENCE: source.EVIDENCE_SHA256,
}
ROW = re.compile(r"reserve-readiness: ([01]) 2 145 145 146 ([0-9]{3}) ([0-9]{3}) 90 220 (team[01])")


def decode(text):
    lines = text.splitlines(keepends=True)
    if len(lines) != 2:
        raise ValueError("installed reserve readiness needs both seats")
    rows = []
    for seat, line in enumerate(lines):
        match = ROW.fullmatch(line.removesuffix("\n")) if line.endswith("\n") else None
        if not match:
            raise ValueError("installed reserve readiness row changed")
        observed_seat, received, ko, result = match.groups()
        if (int(observed_seat), int(received), int(ko), result) != (seat, 183, 759, f"team{1-seat}"):
            raise ValueError("installed reserve readiness order or result changed")
        rows.append({
            "seat": seat, "generation": 2,
            "first_fresh_input_accepted_update": 145, "first_receiving_query_update": 145,
            "receiver_closed_at_input_acceptance": True, "clock_stopped_through_receiver_publication": True,
            "first_shared_input_processed_update": 146, "first_shared_hit_received_update": int(received),
            "force_after_bind_and_readiness": 90, "result_after_resume": "fighting",
            "archived_tau_ko": {"update": 145, "cost": 90, "before": 180, "after": 90},
            "time_bomber_ko": {"update": int(ko), "cost": 220, "before": 90, "after": 0},
            "force_result": result,
        })
    return rows


def export(native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("native reserve readiness output already exists")
    prior = {}
    for name, digest in PRIOR.items():
        raw = read_bounded(Path(__file__).resolve().parents[2]/name, 64 << 10)
        if sha256(raw).hexdigest() != digest:
            raise ValueError(f"reserve readiness prerequisite changed: {name}")
        prior[name] = json.loads(raw)
    original = prior[source.EVIDENCE]["original_declared_delivery"]
    native, packages, art = (Path(p).resolve(strict=True) for p in (native, packages, art))
    trial = run([native, "--reserve-readiness", packages, art], capture_output=True, text=True, timeout=90)
    if trial.returncode or trial.stderr:
        raise ValueError(f"native reserve readiness failed: {trial.stderr.strip()}")
    raw = (json.dumps({
        "kind": "gf-native-reserve-readiness", "revision": 1, "prior_receipts": PRIOR,
        "installed_controls": decode(trial.stdout),
        "original_after_declared_delivery": {
            "first_processed_input_visit": original["first_processed_input_visit"],
            "first_ordinary_receivers_visit": original["first_ordinary_receivers_visit"],
            "used_as_native_timer": False,
        },
        "refusals": ["closed input", "held pad or package button", "old release", "duplicate transitions",
                     "missing receiving publication", "foreign view or renderer", "stale pose or round",
                     "open frame", "restart edge", "ordinary step bypass", "step after result"],
        "scope": "Native authored two-local melee, CPU receiving proxy and recording renderer; not original startup timing or general replacement.",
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
