"""Contrast retail Force exhaustion with elimination while Force remains."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze import retail_world_allied_ko as allied, retail_world_match_end as end


s = end.s
PRIOR = {
    "gg4e08-world-allied-ko.json": "4a49351e3fee49c2dd4f8057c2715f3e2fc869a0b6001c131cb62805e56b1cbf",
    "gg4e08-world-match-end-frontier.json": allied.PRIOR["gg4e08-world-match-end-frontier.json"],
}


def decode_unspent(text):
    lines = text.splitlines()
    steps = (27, 28, 35, 63, 64, 65, 124, 125, 130)
    if len(text) > 2048 or len(lines) != 10 or lines[0] != "world-end-open: 174 180 90 1":
        raise ValueError("unspent Force report extent or opening")
    rows = []
    for line, visit in zip(lines[1:], steps, strict=True):
        inactive = visit >= 125
        phase, subphase = (2, 0) if visit < 64 else (3, int(visit >= 65)+int(inactive))
        clock = 125-visit if 65 <= visit < 125 else 0
        fields = (3, visit, 2, 0, 90, 0, 14 if visit == 27 else 0, int(not inactive), 2-int(inactive),
                  phase, subphase, clock, "0006" if visit == 27 else "0000", 7 if visit >= 63 else 0, 1)
        if line != "world-end-step: "+" ".join(map(str, fields)):
            raise ValueError(f"unspent Force changed at visit {visit}")
        rows.append({"visit": visit, "remaining_force": 90, "result_mask": 0, "receiver_hp": 0,
                     "receiver_active": not inactive, "receiver_phase": phase, "receiver_clock": clock,
                     "retained_archive": True})
    return rows


def exhausted_example(report):
    case = report["joined_world_cases"][4]
    event, = case["completed_visits"]
    if (case["declared_one_hp_seat"], event["hp_by_seat"], event["force_after"], event["winning_team"]) != (
            2, [60, 43, 0], [0, 90], 1):
        raise ValueError("loaded allied KO no longer qualifies exhaustion with a live teammate")
    return {"visit": event["visit"], "hp_by_seat": event["hp_by_seat"], "teams_by_seat": report["teams_by_seat"],
            "force_after": event["force_after"], "winning_team": event["winning_team"]}


def native_report(executable):
    p = run([Path(executable).resolve(strict=True), "--force-result"], capture_output=True, text=True, timeout=20)
    if p.returncode or p.stderr or p.stdout != (
            "native-force-result: 0 17 team0 200 0 60 1\n"
            "native-force-result: 1 17 continuation-required 200 90 60 0\n"
            "native-force-result: 2 24 fighting 200 90 60 0\n"):
        raise ValueError("native Force result comparison changed")
    return [
        {"case": "exhausted_with_living_teammate", "tick": 17, "force_after": [200, 0], "living_team1_hp": 60,
         "status": "team0", "series_points_team0": 1},
        {"case": "eliminated_with_unspent_force", "tick": 17, "force_after": [200, 90], "living_team1_hp": 0,
         "status": "continuation-required", "series_points_team0": 0},
        {"case": "unspent_force_with_living_teammate", "tick": 24, "force_after": [200, 90], "living_team1_hp": 60,
         "status": "fighting", "series_points_team0": 0},
    ]


def export(dol, afs, fixture, module, native, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Force result output already exists")
    dol = Path(dol).resolve(strict=True)
    end.verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    previous = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    moving = end.ko.moving
    stage = moving.st42
    payload = moving.tau.payload(afs)+stage.source_inputs(afs)[-sum(row[0] for row in stage.GRIDS):]
    trace = s.fixture_report(fixture, dol, module, ("--world-force-unspent",), payload)
    raw = s.encode({
        "kind": "gf-retail-world-force-result-boundary", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "tau_member_sha256": moving.tau.MEMBER_SHA256,
        "stage_member_sha256": stage.MEMBER_SHA256, "prior_receipts": PRIOR,
        "unspent_source_trace_sha256": sha256(trace.encode("ascii")).hexdigest(),
        "original_exhausted_with_living_teammate": exhausted_example(previous["gg4e08-world-allied-ko.json"]),
        "original_unspent_case": {"one_row_queue": ["0807"], "force_before": 180, "force_debit_enabled": True,
                                  "defeated_cost": 90, "requested_hp": 14, "hp_removed": 1,
                                  "no_next_archive_request_through_visit": 130},
        "original_unspent_observations": decode_unspent(trace),
        "native_selected_force_rule": native_report(native),
        "notes": [
            "The unspent original arm starts with a single loaded member on side 1, Force 180 and an enabled debit gate. The original combat pass debits 90 and does not select a winner; a later visit deactivates the last actor without selecting a winner or releasing its archive.",
            "The exhausted original example is the earlier three-Tau allied KO. It selects a winner despite the defeated team retaining a living attacker. No native ally admission or original ending work is implied.",
            "The native explicit Force rule selects a one-team exhaustion outcome after a completed update. An eliminated team with positive Force stops at an unsupported continuation, not at the original later deactivation. No tie result, timer adjudication, replacement, campaign, or save handling is inferred.",
        ],
    }, expanded=("original_unspent_observations", "native_selected_force_rule"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as file:
        file.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "original_observations": len(trace.splitlines())}


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        cli.add_argument(name, type=Path)
    args = cli.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.output), sort_keys=True))
