"""Join the recurring look-tail reset to the accepted reaction and recovery return."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_look_inlets as inlets

carry, s, geometry = inlets.carry, inlets.s, inlets.geometry
post = carry.post
PRIOR = {
    **inlets.PRIOR,
    "gg4e08-remote-recovery.json": "4cec04822466e596d0bec36b46a7c4a597fb9d40a1de018b10507835a336e592",
}
RECURRENT = 0x01000000
VISITS = 100
TAIL_INPUT = ("1000", "E000", "0123")


def verify_source(image):
    carry.verify_source(image)
    s.verify_text(image, (
        (0x8005D494, 1348, "c5d1e3f07f83af0c3147de6754948fe062778cacea9e5a0e3ac1f54a5407a88d"),
        (0x8006A474, 128, "254ebfce2f18acfac6e7f3ba7fc926366c46d18bb2a1552513a0be08218b95ac"),
    ))
    for caller, entry in ((0x8002C6C0, 0x8005C290), (0x8005D9B0, 0x8006A474)):
        s.link(image, caller, entry)
    for addr, text in ((0x8005C460, "801E05E064000100901E05E0"),   # set the recurring bit
                       (0x8006A498, "80A305E07CA520383880000090A305E0"),  # mask and store at +5e0
                       (0x8004794C, "801F05E0540001CF4182001038000000B01F191EB01F191C")):
        raw = bytes.fromhex(text)
        if image.read(addr, len(raw), "text") != raw:
            raise ValueError("recurring look set, clear or XY input reset changed")


def enabled(word):
    return bool(carry.unsigned(word, 8)&RECURRENT)


def decode(text, prior, descriptors, *, probe_flags=None):
    if not text.isascii() or len(text) > 280_000:
        raise ValueError("look lifetime report extent")
    replay, extra = [], []
    for row in text.splitlines():
        (extra if row.startswith("look-lifetime-") else replay).append(row)
    old = post.decode("\n".join(replay), prior, descriptors)
    if json.loads(json.dumps(old)) != prior[carry.POST]["cases"]:
        raise ValueError("look lifetime changed the qualified returning reaction trace")
    completed = inlets.keyed(replay, "remote-post-hit", 3)
    first_look = {(r["visit_from_x"], r["seat"]): r for r in prior[inlets.CARRY]["ordinary_publishers"]}
    phases = {c["seat"]: c for c in old}
    last_reset = {}
    report = carry.receivers.Report("\n".join(extra), 29_000)
    semantics = geometry.f32(carry.DECAY)
    decay = carry.signed_words([carry.scaled(carry.angle(x), semantics) for x in TAIL_INPUT[:2]])
    cases = {seat: {"seat": seat, "ordinary_reset_visits": 0, "completed_set_visits": 0,
                    "milestones": [], "writer_edges": [], "tail_controls": [], "program_controls": []}
             for seat in range(3)}
    for visit in range(1, VISITS+1):
        for seat, c in cases.items():
            spec = phases[seat]
            hit, land, two_foot, idle = (spec[k] for k in ("hit_visit", "launch_to_landing_handoff_visit",
                                                        "two_foot_mode_returns_visit", "idle_lower_returns_visit"))
            flags, end, lower, subtype, mode, *angles = report.take("look-lifetime-visit", (visit, seat), 11)
            state = post.State(tuple(completed[visit, seat, 2]))
            carry.stages.validate_angles(angles)
            for tag in (lower, subtype, mode):
                carry.unsigned(tag, 2)
            if end != state.words[36] or enabled(flags) != (hit < visit < idle) or enabled(end) != (hit <= visit < idle):
                raise ValueError("recurring look bit changed its ordinary or completed lifetime")
            c["ordinary_reset_visits"] += enabled(flags)
            c["completed_set_visits"] += enabled(end)
            if enabled(end):
                last_reset[seat] = visit
            if visit <= 19:
                early = first_look[visit, seat]
                if angles[:3] != early["input_angles"] or angles[3:] != early["completed_angles"]:
                    raise ValueError("look lifetime changed the earlier cache carry receipt")
            names = {hit: "accepted-hit", land: "landing-handoff", land+1: "landing-pose",
                     land+8: "recovery-subtype", two_foot: "two-foot-pose",
                     idle-1: "last-ordinary-reset", idle: "lower-idle-return", idle+1: "following-idle"}
            if visit in names:
                c["milestones"].append({"event": names[visit], "visit": visit, "ordinary_flags": flags,
                                        "completed_flags": end, "ordinary_lower": lower,
                                        "ordinary_subtype": subtype, "ordinary_pose_mode": mode})
            if visit in (hit, idle):
                start = visit == hit
                caller, before, lower_in, preset, done, lower_out = report.take("look-lifetime-writer", (visit, seat), 6)
                after, = report.take("look-lifetime-written", (visit, seat), 1)
                if start:
                    if (caller, before, after, lower_in, preset, done, lower_out) != (
                            "8002C6C4", "00000000", "03000040", "01", "00", "00", "3E"):
                        raise ValueError("look reset set did not join the real accepted route")
                elif (caller, before, after, lower_in, preset, done, lower_out) != (
                        "8005D9B4", "09000000", "00000000", "3E", "0B", "01", "01"):
                    raise ValueError("look reset did not clear at recovery-program return")
                c["writer_edges"].append({"visit": visit, "caller_return_pc": caller, "before": before, "after": after})
            if visit in (hit+1, land+1, two_foot, idle):
                for arm, xy in ((0, decay), (1, ["0000", "0000"])):
                    report.take("look-lifetime-tail", (visit, seat, arm, *xy, TAIL_INPUT[2]))
                    if probe_flags is not None:
                        probe_flags.append(RECURRENT if arm else 0)
                c["tail_controls"].append(visit)
            if visit in (land+11, idle):
                early = visit < idle
                for arm in (0, 1):
                    held = early != bool(arm)
                    flag_word, lower_state = ("09000000", "3E") if held else ("00000000", "01")
                    report.take("look-lifetime-program", (visit, seat, arm, flag_word, lower_state))
                c["program_controls"].append({"visit": visit, "injection": "finish-early" if early else "mask-program-lane",
                                              "discarded_branch_keeps_reset": not early})
    report.done()
    for seat, c in cases.items():
        phase = phases[seat]
        c["first_late_reset_visit"] = phase["hit_visit"]
        c["last_reset_visit"] = last_reset[seat]
        c["first_reopened_tail_visit"] = phase["idle_lower_returns_visit"]
    return list(cases.values())


def check_probe(binary, flags):
    # No-aim controls intentionally leave the unused synthetic frames
    # zero. The portable helper must not read them to decide reset/decay.
    rows = []
    for flag in flags:
        prefix = ["00000001", "00000000", "00000000", f"{flag|1:08X}", "00000000", "00000000",
                  "00001000", "0000E000"]
        rows.append(" ".join(prefix+["00000000"]*38))
    proc = run([binary.resolve(strict=True), "--look-inputs", str(len(rows))], input="\n".join(rows)+"\n",
               capture_output=True, text=True, timeout=20)
    if proc.returncode or proc.stderr:
        raise ValueError("portable look reset probe refused: "+proc.stderr.strip())
    report = carry.receivers.Report(proc.stdout, 10_000)
    for i, flag in enumerate(flags):
        row = report.take("native-look-inlet", (i, 2, int(bool(flag)), 0), 14)
        if row[:4] != ["0000", "0000", *(("0000", "0000") if flag else ("0F5C", "E148"))]:
            raise ValueError("portable no-aim tail changed the source reset/decay result")
    report.done()


def export(dol, afs, fixture, module, output, *, look_probe=None):
    if output.exists() or output.is_symlink():
        raise FileExistsError("look lifetime output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-look-lifetime",), payload)
    flags = [] if look_probe is not None else None
    cases = decode(trace, prior, descriptors, probe_flags=flags)
    if look_probe is not None:
        check_probe(look_probe, flags)
    result = {"kind": "gf-retail-remote-look-lifetime", "revision": 1,
              "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
              "prior_receipts": PRIOR, "coordinator_visits": VISITS, "ordinary_publishers": VISITS*3,
              "set_store": "8005C468", "clear_store": "8006A4A4", "clear_mask": "00FF0003",
              "source_phase_sha256": sha256("\n".join(x for x in trace.splitlines()
                                        if x.startswith("look-lifetime-")).encode("ascii")).hexdigest(), "cases": cases}
    with output.open("xb") as stream:
        stream.write(s.encode(result, expanded=("cases",)))
    print(f"{VISITS*3} ordinary publishers, 6 writer transitions, 24 tail forks and 6 altered recovery forks")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--look-probe", type=Path)
    export(**vars(parser.parse_args()))
