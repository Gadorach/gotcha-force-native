"""Join the look cache, prefix damping, and ordinary and late pose publishers."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import re

from tools.analyze import retail_remote_pose_stages as stages
from tools.analyze import retail_remote_post_hit as post

s, geometry, receivers = stages.s, stages.geometry, stages.receivers
POST = "gg4e08-remote-post-hit.json"
STAGES = "gg4e08-remote-pose-stages.json"
PRIOR = {**post.PRIOR, POST: "506d3ee1b7d562675bc177dc61e3ec7e4b7b1e468edf98865b42a1f9c2aa7cd8",
         STAGES: "b50937d2997ce4133c266132b4e3296c2a0f90cfefba66635ff57dd8f5c5e6bf"}
TEXT = (
    (0x80059F5C, 488, "68a4b07dfea21671d8a803518f84c3a9935569931681b6116d827d7078ec3f59"),
    (0x8005C290, 532, "7483434c1849ecd1a10b99e10c8b58f71daa7568f273ebf8f29f0be4dc2a8bc6"),
    (0x80047904, 296, "79704ea5e729833d36b5d4bb4164d21d3711b0db9e51b63a6bbef9da0ffda41e"),
    (0x80066580, 76, "586315cc74ccba7aad75f08eea721f7c8a6dec5bd837b630231a83b4251131a1"),
    (0x8006C728, 1392, "c4ac22d990f6a7aeef0633ca0079286efa9f79a800f283e62dc599c0402632c1"),
)
f32, rounded, values = stages.f32, stages.rounded, stages.values
DECAY, GAIN = "3F75C28F", "3DCCCCCD"
PREFIX_BASE, PREFIX_STEP = "3F666666", "3DCCCCD0"
SLOTS = ("0C", "02", "07", "0B", "FF", "FF", "FF", "FF")
HITS = {2: (1, 216), 3: (2, 56), 8: (0, 163)}
MODELS = ("000A", "0107", "0807")
ZERO = ["0000"]*3
LAST = 19


def verify_source(image):
    post.verify_source(image)
    stages.verify_source(image)
    s.verify_text(image, TEXT)
    for call, entry in ((0x80059100, 0x80059F5C), (0x80047968, 0x80066580), (0x800479AC, 0x8006C728),
                        (0x8002C888, 0x800466DC), (0x800466FC, 0x800465FC),
                        (0x8002C5A0, 0x8005C290), (0x8002C680, 0x8005C290), (0x8002C6C0, 0x8005C290)):
        s.link(image, call, entry)
    for address, expected in ((0x804373C0, PREFIX_BASE), (0x804373C4, PREFIX_STEP), (0x804373C8, "3F800000"),
                              (0x804370DC, DECAY), (0x80437694, DECAY), (0x80437698, GAIN)):
        if image.read(address, 4, "data").hex().upper() != expected:
            raise ValueError("look writer scalar changed")
    return [image.read(0x802D3580+4*i, 4, "data").hex().upper() for i in range(9)]


def angle_row(payload):
    policy = geometry.policy
    sources = (policy.command.placement.dual.MODELS[0][3], policy.command.placement.REMOTE[3], policy.tau.ROLES)
    offset = 0
    rows = []
    for seat, roles in enumerate(sources):
        if seat == 2:
            offset = len(payload)-sum(n for _, n, _ in roles)
        role, size, digest = roles[0]
        data = payload[offset:offset+size]
        if role != 0 or size != 432 or sha256(data).hexdigest() != digest:
            raise ValueError("look writer needs the exact normal actor-data row")
        rows.append([data[i:i+2].hex().upper() for i in range(0x15C, 0x16C, 2)])
        offset += sum(n for _, n, _ in roles)
    return rows


def unsigned(word, digits):
    if not re.fullmatch(rf"[0-9A-F]{{{digits}}}", word):
        raise ValueError("look writer operand encoding")
    return int(word, 16)


def wrap(value):
    return ((value+32768)&65535)-32768


def angle(value):
    return wrap(unsigned(value, 4))


def signed_words(words):
    return [f"{v & 65535:04X}" for v in words]


def scaled(value, factor):
    return int(rounded(value*factor))


def prefix_slots(rows, visit, seat, previous, inlet):
    p = rows.take("remote-look-prefix", (visit, seat), 14)
    flags, rate, control = unsigned(p[0], 8), values([p[1]])[0], unsigned(p[2], 2)
    if p[3:11] != list(SLOTS) or p[11:] != inlet or not 0 <= rate <= 4:
        raise ValueError("look prefix escaped the exact normal slot order or publisher inlet")
    run = not flags & 0x81000003 and control != 10
    factor = rounded(f32(PREFIX_BASE)+f32(PREFIX_STEP)*rounded(1-rate)) if run else 1.
    result = signed_words([scaled(angle(v), factor) for v in previous])
    if result != inlet:
        raise ValueError("prefix angle damping no longer joins the ordinary publisher")
    return run


def read_inputs(rows, visit, seat, late, actor_row):
    p = rows.take("remote-look-writer-input", (visit, seat, int(late)), 17)
    phase, nonlook, mode = int(p[0]), unsigned(p[1], 2), unsigned(p[2], 2)
    if phase != 1 or nonlook or p[9:] != actor_row:
        raise ValueError("look writer escaped the live normal actor or row zero")
    values(p[3:9])
    return phase, mode, p[3:6], p[6:9]


def aim_delta(forward, desired, parameters):
    limit = (parameters[3] if desired[0] > 0 else parameters[2],
             parameters[0] if desired[1] > 0 else parameters[1])
    weight = (parameters[7] if desired[0] > 0 else parameters[6],
              parameters[4] if desired[1] > 0 else parameters[5])
    if 0 in limit:
        raise ValueError("selected look ratio has a zero denominator")
    ratios = [min(abs(rounded(a/b)), 1.) for a, b in zip(desired, limit, strict=True)]
    targets = [wrap(scaled(a, b)) for a, b in zip(weight, ratios, strict=True)]
    return [scaled(wrap(x-y), f32(GAIN)) for x, y in zip(targets, forward, strict=True)]


def writer(rows, visit, seat, arm, setup, table):
    phase, mode, root, destination = setup
    p = rows.take("remote-look-result", (visit, seat, arm), 12)
    yaw, heading = map(angle, p[:2])
    target, behavior, repeated_gate, called = int(p[2]), unsigned(p[3], 8), unsigned(p[4], 2), int(p[5])
    old, new = p[6:9], p[9:]
    if target not in (0, 1) or called not in (0, 1) or (not target and heading != yaw):
        raise ValueError("look target/heading observation domain")
    if repeated_gate not in (0, 1) or bool(repeated_gate) != (arm == 3) or (arm == 1 and not behavior & 1):
        raise ValueError("look control did not select its intended gate")
    if arm == 2 and target:
        raise ValueError("discarded aim-without-target control still has a target")
    if target and all(f32(x) == f32(y) for x, y in zip(root[::2], destination[::2], strict=True)):
        raise ValueError("look direction has no qualified planar separation")

    skip = bool(repeated_gate) or (mode & 0xf0) == 0x10
    reset = not skip and (phase != 1 or bool(behavior & 0x01000000))
    prior = ZERO[:2] if reset else old[:2]
    delta_to_heading = wrap(heading-yaw)
    should_aim = not skip and abs(delta_to_heading) < 0x5000 and not behavior & 3
    if called != should_aim:
        raise ValueError("look decision did not preserve the strict heading and behavior gate")
    entry_angles = list(map(angle, prior))
    delta = None
    if skip:
        branch, expected = "skipped", old[:2]
    elif should_aim and target:
        branch = "aimed"
        row = rows.take("remote-look-aim", (visit, seat, arm, 4), 3)
        if row != [*prior, old[2]]:
            raise ValueError("aim consumed a different pair than the late writer's inlet")
        angles = []
        for i in range(4):
            a = rows.take("remote-look-angle", (visit, seat, arm, i), 3)
            values(a[:2])
            angles.append(angle(a[2]))
        forward, desired = (wrap(-angles[0]), angles[1]), (wrap(-angles[2]), angles[3])
        delta = aim_delta(forward, desired, list(map(angle, table)))
        expected = signed_words([x+y for x, y in zip(entry_angles, delta, strict=True)])
    else:
        branch = "no-target" if should_aim else "damped"
        if should_aim:
            rows.take("remote-look-aim", (visit, seat, arm, 0, *prior, old[2]))
        expected = signed_words([scaled(v, f32(DECAY)) for v in entry_angles])
    if new != [*expected, old[2]]:
        raise ValueError("quantized look writer did not match the source amount")
    return {"branch": branch, "reset_before_aim": reset, "heading_delta": delta_to_heading,
            "input_angles": old, "written_angles": new, "aim_delta": delta}


def decode(text, prior, descriptors, rows_by_seat, reset_handlers):
    if not text.isascii() or len(text) > 285_000:
        raise ValueError("look carry report extent")
    preserved, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith("remote-look-") else preserved).append(line)
    baseline = post.decode("\n".join(preserved), prior, descriptors)
    if json.loads(json.dumps(baseline)) != prior[POST]["cases"]:
        raise ValueError("look carry changed the retained post-hit replay")
    old = {(r["visit_from_x"], r["seat"]): r for r in prior[STAGES]["poses"]}
    rows = receivers.Report("\n".join(extra), 75_000)
    histories, cases, late, controls = {}, [], [], []
    for visit in range(1, LAST+1):
        hit_seat, hp_after_hit = HITS.get(visit, (3, 0))
        by_seat = {}
        for seat in range(3):
            p = rows.take("remote-look-carry", (visit, seat, MODELS[seat]), 14)
            before_hit, after_hit = map(int, p[:2])
            previous, inlet, pair, current = [p[2+i*3:5+i*3] for i in range(4)]
            if (previous != histories.get(seat, previous) or
                    (after_hit != before_hit) != (hit_seat == seat)):
                raise ValueError("look carry timeline or accepted hit token changed")
            histories[seat] = current
            damped = prefix_slots(rows, visit, seat, previous, inlet)
            setup = read_inputs(rows, visit, seat, False, rows_by_seat[seat])
            produced = writer(rows, visit, seat, 0, setup, rows_by_seat[seat])
            if produced["input_angles"] != inlet or produced["written_angles"] != pair:
                raise ValueError("ordinary writer did not join source publisher and pair")
            if (visit, seat) in old:
                was = old[visit, seat]
                if inlet != was["joint12_at_inlet"] or pair != was["joint12_after_look"]:
                    raise ValueError("joint angle carry no longer joins the terminal stage receipt")
            if (visit, seat) == (2, 1):
                for arm, name in ((1, "behavior-low-bit"), (2, "missing-target"), (3, "skip-look")):
                    out = writer(rows, visit, seat, arm, setup, rows_by_seat[seat])
                    controls.append({"kind": name, **out})
            by_seat[seat] = pair, current
            cases.append({"visit_from_x": visit, "seat": seat, "previous_completed": previous,
                          "prefix_damped": damped, **produced, "completed_angles": current})
        if visit == 2:
            obs = rows.take("remote-look-clear-previous", (2, 1, 16), 9)
            existing = next(line.split()[24:27] for line in preserved if line.startswith("remote-geometry-body: 2 15 "))
            watched = next(c for c in cases if (c["visit_from_x"], c["seat"]) == (2, 1))
            if obs[:3] != watched["previous_completed"] or obs[3:6] != existing:
                raise ValueError("previous cache control lost the joined Remote descriptor centre")
            displacement = math.dist(values(obs[3:6]), values(obs[6:]))
            if not 3.438 < displacement < 3.439:
                raise ValueError("previous cache control did not explain the original receiver residual")
            controls.append({"kind": "clear-previous-cache", "visit_from_x": 2, "seat": 1, "receiver_registry_ordinal": 16,
                             "centre_displacement": f"{displacement:.9f}"})
        if visit in HITS:
            hit_caller, selector_arg, handler, *reset = rows.take("remote-look-hit-reset", (visit, hit_seat), 9)
            selector = int(selector_arg)
            pair, current = by_seat[hit_seat]
            if (hit_caller not in ("8002C5A4", "8002C684", "8002C6C4") or not 0 <= selector < len(reset_handlers) or
                    handler != reset_handlers[selector] or reset != [*pair, *ZERO]):
                raise ValueError("accepted reaction entry did not reset its preceding angle cache")
            obs = rows.take("remote-look-late", (visit, hit_seat, "8002C88C", hp_after_hit, 3), 9)
            setup = read_inputs(rows, visit, hit_seat, True, rows_by_seat[hit_seat])
            made = writer(rows, visit, hit_seat, 4, setup, rows_by_seat[hit_seat])
            if obs != [*pair, *made["input_angles"], *current] or made["written_angles"] != current:
                raise ValueError("late post-hit publisher did not join the completed cache")
            late.append({"visit_from_x": visit, "seat": hit_seat, "pair_angles": pair, "surviving_hp": hp_after_hit,
                         "hit_reaction_caller": hit_caller, "hit_selector": selector, "selected_entry": handler, **made})
        for seat, (pair, current) in by_seat.items():
            if hit_seat != seat and pair != current:
                raise ValueError("additional post-pair angle writer left its scoped hit visits")
    rows.done()
    return cases, late, controls


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote look carry output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    reset_handlers = verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-look-carry",), payload)
    cases, late, controls = decode(trace, prior, descriptors, angle_row(payload), reset_handlers)
    blob = s.encode({
        "kind": "gf-retail-remote-look-carry", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "ordinary_publishers": cases, "late_hit_publishers": late, "discarded_controls": controls,
        "notes": [
            "A completed cache feeds the actor prefix. The qualified class-list damping may alter angles before the ordinary world publisher uses them.",
            "The look writer does not change the matrices already composed by its publisher. A hit can trigger another publisher after the pair walk and replace the completed angle cache.",
            "Aim correction uses observed original quantized angle outputs, not a claim of portable atan, full aim-target selection or inverse-transform parity.",
            "The previous-cache control stops at the pair inlet. No original or native HP admission, pose policy or retail package changes.",
        ],
    }, expanded=("ordinary_publishers", "late_hit_publishers", "discarded_controls"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "ordinary": len(cases), "late": len(late), "controls": len(controls)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
