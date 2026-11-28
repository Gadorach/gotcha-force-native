"""Match the portable landing/recovery proposal to selected GG4E08 handler visits."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_remote_landing as land

s = land.s
LANDING = "gg4e08-remote-landing.json"
PRIOR = {**land.PRIOR, LANDING: "d9c985f6ca058eac4209d25a57191eacc6ca81c3626b773511ec1832805e33c0"}
PROGRAM = (0x8004CD24, 720, "0d8fdecb40f550e2003f0a28a40d4399178851ca4f1901ba73d9039701267c80")
REGULAR = 45
CONTROLS = 21
PHASES = ("landing-entry", "drag", "stop", "landing-wait", "recovery-entry", "recovery-wait", "complete")
EVENTS = ("program-end", "idle-lane-open", "ground-pose", "landing-exit-request")
CONTROL = {
    (2, 5): ("mask-program-lane", 1, 0),
    (4, 3): ("inject-held-word", 4, 8),
    (4, 4): ("seed-program-end", 4, 1),
    (8, 5): ("mask-program-lane", 3, 0),
    (10, 5): ("mask-program-lane", 5, 2),
    (11, 4): ("seed-program-end", 6, 1),
    (15, 5): ("mask-program-lane", 5, 0),
}


def verify_source(image):
    land.verify_source(image)
    s.verify_text(image, (PROGRAM,))
    for site in (0x8005D3AC, 0x8005D424, 0x8005D974):
        s.link(image, site, PROGRAM[0])


def snapshot(row):
    if (any(not re.fullmatch(r"[0-9A-F]{2}", word) for word in row[:5]+row[16:19])
            or any(not re.fullmatch(r"[0-9A-F]{8}", word) for word in row[5:16]+row[19:21])
            or not re.fullmatch(r"[0-9A-F]{4}", row[21])):
        raise ValueError("recovery phase inlet/return domain")
    phase, subtype, lower, pose = (int(v, 16) for v in row[:4])
    if subtype == 10 and lower == 62 and phase < 4:
        portable = phase
    elif subtype == 11 and (phase, lower) in ((0, 62), (3, 62), (0, 1)):
        portable = {(0, 62): 4, (3, 62): 5, (0, 1): 6}[phase, lower]
    else:
        raise ValueError("unqualified landing/recovery phase")
    if pose not in (0, 1, 3):
        raise ValueError("unknown recovery pose mode")
    return [str(portable), str({3: 0, 1: 1, 0: 2}[pose]), str(int(row[10] != land.ZERO)),
            *row[13:16], *row[5:9], row[20], row[11]]


def program_call(rows, visit, seat, age, stage):
    caller = ("8005D3B0" if age == 2 else "8005D428" if 4 <= age <= 8
              else "8005D978" if 10 <= age <= 15 else None)
    return None if caller is None else rows.take("remote-landing-program", (visit, seat, stage, caller), 6)


def program_events(replay, stage, a, b):
    if replay is None:
        return 0
    before, after = a[16], b[16]
    # These flags are observed at the independent program call, not with
    # a new controller replay and not merely copied from the phase change.
    initial = "01" if stage == 4 else before
    if replay != [initial, a[3], a[10], after, b[3], b[10]] or after not in ("00", "01"):
        raise ValueError("program output does not join its handler's current pose/event publication")
    return (int(after == "01") | (2 if a[10] == land.ZERO and b[10] != land.ZERO else 0) |
            (4 if a[3] == "01" and b[3] == "00" else 0) | (8 if stage == 3 else 0))


def decode(text, prior, descriptors):
    if not text.isascii() or len(text) > 275_000:
        raise ValueError("recovery report extent")
    prior_rows, visits = [], {}
    for line in text.splitlines():
        state = line.startswith("remote-landing-state:")
        new = (line.startswith(("remote-landing-program:", "remote-landing-slide-floor:")) or
               (state and re.match(r"remote-landing-state: \d+ \d+ [45] ", line)))
        if not new:
            prior_rows.append(line)
        if new or state:
            visit_key = re.match(r"remote-landing-[a-z-]+: (\d{1,3}) ([0-2]) ", line)
            if visit_key is None:
                raise ValueError("recovery visit key")
            visits.setdefault(tuple(map(int, visit_key.groups())), []).append(line)
    floor, recovery, held = land.decode("\n".join(prior_rows), prior, descriptors)
    ref = prior[LANDING]
    if (floor != ref["floor_probes"] or held != ref["landing_held_word_controls"] or
            [{"seat": seat, "visits": phases} for seat, phases in sorted(recovery.items())] != ref["recovery"]):
        raise ValueError("the portable comparison must retain the qualified original landing rows")

    packet = []
    summaries = []
    for case in sorted(prior[land.POST]["cases"], key=lambda c: c["seat"]):
        seat, handoff = case["seat"], case["launch_to_landing_handoff_visit"]
        axes = case["source_axes_bits"][:2]
        timeline, controls = [], []
        for age in range(1, 16):
            visit = handoff+age
            report = land.receivers.Report("\n".join(visits.pop((visit, seat), ())), 2_000)
            a = report.take("remote-landing-state", (visit, seat, 0), 22)
            if age == 1:
                height = report.take("remote-landing-slide-floor", (visit, seat), 1)[0]
                if height != land.ZERO:
                    raise ValueError("first slide left its selected flat floor")
            forks = []
            for stage in (3, 4, 5):
                if (age, stage) in CONTROL:
                    program = program_call(report, visit, seat, age, stage)
                    changed = report.take("remote-landing-state", (visit, seat, stage), 22)
                    forks.append((stage, program_events(program, stage, a, changed), changed))
            program = program_call(report, visit, seat, age, 1)
            b, retained = [report.take("remote-landing-state", (visit, seat, stage), 22) for stage in (1, 2)]
            report.done()
            if b != retained:
                raise ValueError("direct recovery handler no longer matches the retained visit")
            flags = program_events(program, 1, a, b)
            if flags != {2: 1, 8: 1, 10: 6, 15: 1}.get(age, 0):
                raise ValueError("unexpected regular current-program event")
            packet.append(["0", str(flags), height, *axes, *snapshot(a), *snapshot(b)])
            if flags:
                timeline.append({"from_handoff": age, "events": event_names(flags), "result": PHASES[int(snapshot(b)[0])]})
            for stage, flags, changed in forks:
                name, phase, expected_flags = CONTROL[age, stage]
                end = snapshot(changed)
                if (int(end[0]) != phase or flags != expected_flags or changed[13:16] != b[13:16] or
                        changed[19] != ("00000200" if stage == 3 else land.ZERO)):
                    raise ValueError("discarded control did not isolate the intended event/phase")
                packet.append(["1", str(flags), height, *axes, *snapshot(a), *end])
                controls.append({"from_handoff": age, "injection": name, "events": event_names(flags),
                                 "result": PHASES[phase], "pose_ground_mode": int(changed[3], 16),
                                 "idle_lane_live": changed[10] != land.ZERO})
        summaries.append({"seat": seat, "first_slide_floor_bits": height,
                          "observed_events": timeline, "discarded_controls": controls})
    if visits or len(packet) != REGULAR+CONTROLS:
        raise ValueError("portable recovery packet extent")
    return summaries, packet


def event_names(flags):
    return [name for i, name in enumerate(EVENTS) if flags & (1 << i)]


def check_probe(executable, rows):
    executable = Path(executable).resolve(strict=True)
    packet = "\n".join(" ".join(row) for row in rows)+"\n"
    result = run([executable, "--source-recovery"], input=packet, capture_output=True, text=True, timeout=20)
    expected = "Landing recovery: 45 exact regular visits and 21 exact discarded controls PASS\n"
    if result.returncode or result.stderr or result.stdout != expected:
        raise ValueError("portable recovery probe refused or failed: "+result.stderr.strip())


def export(dol, afs, fixture, module, probe, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote recovery output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = land.geometry.policy.qualify_payload(image, afs)
    descriptors = land.geometry.descriptor_rows(payload, prior[land.geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-recovery",), payload)
    summaries, packet = decode(trace, prior, descriptors)
    check_probe(probe, packet)
    blob = s.encode({
        "kind": "gf-retail-remote-recovery", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "matched_handler_visits": REGULAR, "matched_discarded_controls": CONTROLS, "seats": summaries,
        "notes": [
            "Landing entry samples its own floor. Drag end, landing program end and recovery program end are separate events.",
            "Masking the watched program lane at handoff+10 opens the idle lane but keeps the landing pose mode and lower reaction.",
            "Discarded mask, end-byte and held-word forks are comparisons, not authorized controller actions or a live entry path.",
            "The portable proposal does not set grounding, choose a surface, schedule a pose program or admit input.",
        ],
    }, expanded=("seats",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "handler_visits": REGULAR, "discarded_controls": CONTROLS}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "probe", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.probe, args.output), sort_keys=True))
