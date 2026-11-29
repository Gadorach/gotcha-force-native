"""Join the live source body turn to its clip-rate inlet, independently of travel."""
import argparse
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_look_lifetime as lifetime

post, carry, s, geometry = lifetime.post, lifetime.carry, lifetime.s, lifetime.geometry
PRIOR = {**lifetime.PRIOR,
         "gg4e08-remote-look-lifetime.json": "dae18883453cacac7467bd5a10aa9f78f56f3f863f9a884ee26bf66f108cdaf9"}
TEXT = (
    (0x80066EC0, 24, "f18a8b1390efd1596223654e9ccacfc7a8ccdfe04035ada3af8f9491e25f9c15"),
    (0x80066F1C, 212, "810d9d92c47f065f87635b21d1e83d5e6c9d4189c795bdee46265535999fe38d"),
    (0x80046510, 120, "8865986ff37bf5feb3a60b9a6efae47aa77b9118317a2966db083b4b3d3e4e06"),
    (0x8004CD24, 720, "0d8fdecb40f550e2003f0a28a40d4399178851ca4f1901ba73d9039701267c80"),
)
SPANS = (0, -16384, 0, 16384)
RATES = ("3F800000", "3FC00000", "40000000")
angle, wrap, signed = carry.angle, carry.wrap, carry.signed_words


def verify_source(image):
    lifetime.verify_source(image)
    s.verify_text(image, TEXT)
    for call, target in ((0x8005CC84, 0x80046510), (0x8005CD6C, 0x80066EC0),
                         (0x8005CD74, 0x80066F1C), (0x8005CD7C, 0x80066F1C),
                         (0x8005CD8C, 0x80067310), (0x8005CD98, 0x8004CD24)):
        s.link(image, call, target)
    if image.read(0x802D35FC, 8, "data").hex().upper() != "".join(signed(SPANS)):
        raise ValueError("body-turn span table changed")
    if image.read(0x8005D520, 8, "text") != bytes.fromhex("A81F0072B01F05AE"):
        raise ValueError("recovery copy of body heading to travel changed")


def step(before, rate):
    body, remaining, per_sample, goal, travel = map(angle, before)
    if per_sample == 0:
        return signed((body, 0, 0, goal, travel)), 1
    delta = wrap(int(geometry.rounded(per_sample*geometry.f32(rate))))
    body, remaining = wrap(body+delta), wrap(remaining-delta)
    done = (delta <= 0 and remaining >= 0) or (delta > 0 and remaining <= 0)
    if done:
        body, remaining, per_sample = wrap(body+remaining), 0, 0
    return signed((body, remaining, per_sample, goal, travel)), int(done)


def seed_words(actor_before, rotation, divisor):
    initial_yaw, reaction_yaw = map(angle, (actor_before, rotation))
    delta = wrap(reaction_yaw+32768-initial_yaw)
    sector = ((delta+8192)&0xffff)>>14
    snapped = wrap(initial_yaw+delta-16384*sector)
    span = SPANS[sector]
    goal = wrap(snapped+span)
    initial = signed((snapped, span, 0, goal, reaction_yaw))
    rate = (abs(span)//divisor)*(-1 if span<0 else 1)
    return sector, initial, signed((snapped, span, rate, goal, reaction_yaw))


def probe_turn(words):
    return [w.zfill(8) for w in words[:3]]


def decode(text, prior, descriptors, *, packet=None):
    if not text.isascii() or len(text) > 280_000:
        raise ValueError("body heading report extent")
    baseline, added = [], []
    for line in text.splitlines():
        (added if line.startswith("body-heading-") else baseline).append(line)
    old = post.decode("\n".join(baseline), prior, descriptors)
    if json.loads(json.dumps(old)) != prior[carry.POST]["cases"]:
        raise ValueError("body heading trace changed the earlier airborne or recovery replay")
    ends = lifetime.inlets.keyed(baseline, "remote-post-hit", 3)
    cases = {row["seat"]: row for row in sorted(old, key=lambda row: row["seat"])}
    report = carry.receivers.Report("\n".join(added), 48_000)
    allocations, steps, controls = [], [], []
    summaries = {seat: {"seat": seat, "turn_visits": 0, "program_observations": 0, "pose_rate_counts": Counter(),
                        "single_rate_controls": [], "named_cuts": []}
                 for seat in range(3)}
    for visit in range(1, post.LAST+1):
        for seat, c in cases.items():
            if visit != c["launch_to_landing_handoff_visit"]+9:
                continue
            orig = report.take("body-heading-recovery", (visit, seat), 10)
            pre, end = orig[:5], orig[5:]
            if pre[4] != c["reaction_yaw_bits"] or end != [pre[0], "0000", "0000", "0000", pre[0]]:
                raise ValueError("motion yaw copy at subtype-11 entry changed")
            summaries[seat]["recovery_copy"] = {"visit": visit, "body_yaw": pre[0], "motion_yaw_before": pre[4],
                                                  "motion_yaw_after": end[4]}
        for seat, c in cases.items():
            hit, land = c["hit_visit"], c["launch_to_landing_handoff_visit"]
            recorded = ends[visit, seat, 2]
            if not hit <= visit <= land:
                continue
            row = summaries[seat]
            both = report.take("body-heading-inlet", (visit, seat), 10)
            previous, end = both[:5], both[5:]
            if (end[0], end[1], end[4]) != (recorded[17], recorded[21], recorded[22]) or (
                    previous[0] != ends[visit-1, seat, 2][17]):
                raise ValueError("body-turn observer changed the actual retained yaw")
            start = previous
            if visit == hit:
                raw = report.take("body-heading-seed", (visit, seat), 15)
                reaction, status, route, snap_flag, divisor_text = raw[:5]
                entry, seeded = raw[5:10], raw[10:]
                divisor = int(divisor_text)
                if (reaction, status, route, snap_flag) != (c["reaction_yaw_bits"], "02", "00", "00") or not 1 <= divisor <= 32767:
                    raise ValueError("body-turn allocation left the observed normal clip/snap branch")
                sector, expected, next_state = seed_words(previous[0], reaction, divisor)
                if entry != expected or seeded != next_state:
                    raise ValueError("body setup, half-turn sector or signed division disagrees with source")
                row["seed"] = {"visit": visit, "sector": sector, "body_yaw_before": previous[0], "reaction_yaw": reaction,
                               "snapped_body_yaw": entry[0], "span": entry[1], "duration": divisor,
                               "turn_rate": seeded[2], "body_goal": seeded[3], "motion_yaw": seeded[4]}
                start = seeded
                allocations.append([previous[0].zfill(8), reaction.zfill(8), f"{divisor:08X}", *probe_turn(seeded)])
            if visit == hit+1:
                for alternative in range(3):
                    status, *observed = report.take("body-heading-rate", (visit, seat, alternative), 6)
                    rate = geometry.bits(float(alternative))
                    output, done = step(start, rate)
                    if observed != output or int(status) != done:
                        raise ValueError("body-only rate control did not match signed-turn arithmetic")
                    row["single_rate_controls"].append({"pose_rate": alternative, "body_yaw": output[0], "complete": bool(done)})
                    controls.append([rate, f"{done:08X}", *probe_turn(start), *probe_turn(observed)])
            raw = report.take("body-heading-turn", (visit, seat), 12)
            rate, status = raw[:2]
            inlet, turn_out = raw[2:7], raw[7:]
            if rate not in RATES or (rate, rate) != (recorded[43], ends[visit-1, seat, 2][44]):
                raise ValueError("turn rate did not match the previous prepared pose multiplier")
            if recorded[37] != post.ONE or recorded[45] != post.ONE:
                raise ValueError("reaction heading comparison needs independent unit travel")
            output, done = step(start, rate)
            if inlet != start or turn_out != output or end != output or int(status) != done:
                raise ValueError("signed body turn did not reach actual visit publication")
            steps.append([rate, f"{done:08X}", *probe_turn(inlet), *probe_turn(turn_out)])
            row["turn_visits"] += 1
            row["pose_rate_counts"][rate] += 1
            if visit > hit:
                lane, clock, *poses = report.take("body-heading-program", (visit, seat), 12)
                if lane != "03" or clock != ends[visit-1, seat, 2][40] or poses != turn_out+turn_out:
                    raise ValueError("subtype-5 pose program inlet or unchanged turn fields disagreed")
                row["program_observations"] += 1
            if visit == hit+2:
                report.take("body-heading-mask", (visit, seat, *turn_out))
            if visit in (hit, hit+1, hit+2, land):
                row["named_cuts"].append({"visit": visit, "body_yaw": end[0], "pose_rate_bits": rate,
                                          "remaining_span": end[1], "motion_yaw": end[4]})
    report.done()
    if len(allocations) != 3 or len(steps) != 148 or len(controls) != 9:
        raise ValueError("source heading observation count")
    for seat, c in cases.items():
        land = c["launch_to_landing_handoff_visit"]
        row = summaries[seat]
        yaw = row["named_cuts"][-1]["body_yaw"]
        for visit in range(land, post.LAST+1):
            state = ends[visit, seat, 2]
            if state[17] != yaw or state[22] != (c["reaction_yaw_bits"] if visit<land+9 else yaw):
                raise ValueError("recovery or idle changed the scoped body heading or copy lifetime")
    if packet is not None:
        packet.extend(allocations+steps+controls)
    return list(summaries.values())


def check_probe(binary, packet):
    result = run([Path(binary).resolve(strict=True), "--reaction-turns"],
                 input="".join(" ".join(row)+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    if (result.returncode or result.stderr or
            result.stdout != "Reaction heading: 3 exact allocations, 148 original steps and 9 controls PASS\n"):
        raise ValueError("portable body turn probe failed: "+result.stderr.strip())


def export(dol, afs, fixture, module, output, *, turn_probe=None):
    if output.exists() or output.is_symlink():
        raise FileExistsError("source body-heading output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-body-heading",), payload)
    packet = [] if turn_probe is not None else None
    cases = decode(trace, prior, descriptors, packet=packet)
    if turn_probe is not None:
        check_probe(turn_probe, packet)
    blob = s.encode({
        "kind": "gf-retail-remote-body-heading", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "span_row_words": signed(SPANS), "retained_turn_steps": 148, "discarded_pose_rate_turns": 9,
        "pose_program_observations": 145, "discarded_pose_lane_masks": 3,
        "source_observations_sha256": sha256("\n".join(l for l in trace.splitlines()
                                               if l.startswith("body-heading-")).encode("ascii")).hexdigest(),
        "cases": cases,
    }, expanded=("cases",))
    with output.open("xb") as stream:
        stream.write(blob)
    print("Body heading: 148 source steps, 145 later pose calls, 9 rate controls, 3 lane masks and 3 recovery copies")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--turn-probe", type=Path)
    export(**vars(parser.parse_args()))
