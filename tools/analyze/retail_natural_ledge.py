"""Join a normal walk across an unmodified st42 ledge to native drop verdicts."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import struct
from subprocess import run

from tools.analyze import retail_support_departure as departure

s, st42 = departure.s, departure.st42
PRIOR = {"gg4e08-static-support-departure.json": "18fa61f47c0a9841f27b72d275fda8ad6264731bad0606bf5a42b50e75304d82"}
UP, DOWN = departure.bits(110), departure.FLOOR
EDGE = 3802.6435546875
START = tuple(map(departure.bits, (3920, 110, -950)))
FACES = ((1970, "03abad4114fa8e3ca23f903599c33c5c6136711579440501535afeef15b738ed", 110),
         (1537, "7296f39f9c18a4ba279542cd5ab5c1a52c05b484e298d0591e4906d78eecca37", 10))
TEXT = (
    (0x80056900, 424, "52c4c7e19500682352bbf4503d8973d50f69fed24c5525d5b3ab40bba34bbfa2"),
    (0x8008BBC0, 16, "257d48a7d554a62bc9c18c1daf1fa73860c81815999016f64a0a7b01f7cda582"),
    (0x80068F9C, 100, "bb4d4cc7160149270e06ced78a6b825a09a354b65b189a9076c8c980f6664f2d"),
    (0x8005F578, 172, "522d3b0e1f73f9ac6e1d2dc72847de1a000a0cff62a57a12564768365066846f"),
    (0x800670DC, 564, "6c6a07dc509880f833baaa6e15c2115ba88791863783bf67d314910f4a856c22"),
)


def verify_source(image):
    departure.verify_source(image)
    s.verify_text(image, TEXT)
    for call, entry in ((0x800569E4, 0x8008BBC0), (0x800591D4, 0x80068F9C),
                        (0x8005F600, 0x800670DC), (0x8006727C, 0x8003D6E4)):
        s.link(image, call, entry)


def stage_payload(payload):
    grids = payload[-sum(size for size, _, _ in st42.GRIDS):]
    primary = grids[:st42.GRIDS[0][0]]
    base = 8+struct.unpack_from(">I", primary, 36)[0]
    for index, digest, height in FACES:
        face = primary[base+56*index:base+56*(index+1)]
        coords = struct.unpack(">I13f", face)[1:]
        if (sha256(face).hexdigest() != digest or coords[1:9:3] != (height,)*3
                or coords[9:] != (0, 1, 0, -height)
                or (height==110 and sorted(coords[:9:3]) != [EDGE, EDGE, 4401.322265625])):
            raise ValueError("ledge footprint or original plane identity changed")
    return grids


def decode(text):
    report = departure.Report(text, 195)
    cases = []
    for seat, (limit, cross, neutral, before_x) in enumerate(((40, 21, 66, 3810), (140, 11, 22, 3812))):
        if report.take("ledge-analog-only", (seat,), "dsdh") != (224, "0001", 0, START[0]):
            raise ValueError("the same analog byte without held direction entered the walk")
        actor_pass = {}
        samples = {}
        contact = None
        for arm in (0, 1):
            previous = START
            for visit in range(neutral+3):
                if arm and visit in (cross, cross+1):
                    before, after, x, y, z = report.take("ledge-actor-pass", (seat, visit), "hhhhh")
                    if (before, after) != (UP if visit==cross else DOWN, DOWN):
                        raise ValueError("actor movement did not sample the actual two floor heights")
                    actor_pass[visit] = {"from_floor": before, "to_floor": after, "root": (x, y, z)}
                if not seat and arm and visit==40:
                    y, offset, owner = report.take("ledge-contact", (0, 40), "hhh")
                    if owner != departure.ZERO or departure.bits(departure.scalar(y)+departure.scalar(offset)) != DOWN:
                        raise ValueError("ledge contact lost its static pose-adjusted floor")
                    contact = {"visit": 40, "root_y": y, "offset_y": offset}
                held, walked, selector, lower, cache, crossed, *words = report.take(
                    "natural-ledge", (seat, arm, visit), "d"*6+"h"*12)
                x, y, z, old_x, old_y, old_z, speed, vertical, step, timer, callback, owner = words
                root = (x, y, z)
                if (held, crossed, step, owner) != (
                        int(bool(arm and visit and (visit<=cross or visit>neutral))), int(bool(arm and visit>=cross)),
                        departure.bits(limit), departure.ZERO):
                    raise ValueError("ledge switched the observed input, actor or support boundary")
                if not arm and (root, walked, selector, lower, cache) != (START, 0, 0, 1, 0):
                    raise ValueError("neutral control lost the upper floor")
                if arm and visit==cross:
                    expected_y = DOWN if seat else UP
                    if ((old_x, old_y, old_z), previous, root, cache, walked, vertical, actor_pass[visit]["root"]) != (
                            (departure.bits(before_x), UP, START[2]), (departure.bits(before_x), UP, START[2]),
                            (departure.bits(3800), expected_y, START[2]), 0, 1, departure.ZERO,
                            (departure.bits(3800), expected_y, START[2])):
                        raise ValueError("the walk did not apply the strict downward band on crossing")
                if arm and visit==cross+1:
                    body_pass = actor_pass[visit]["root"]
                    if not seat and (selector, lower, cache, root, y, timer, callback) != (
                            6, 7, 1, body_pass, UP, departure.bits(30), "80065E64"):
                        raise ValueError("the large drop did not defer original fall dispatch")
                    if seat and (selector!=3 or cache or body_pass[1]!=DOWN or
                                 root==body_pass or departure.scalar(y)<=10):
                        raise ValueError("Machine Red's distinct world-tail correction disappeared")
                if arm and seat and (selector in (6, 7) or cache):
                    raise ValueError("Machine Red used ordinary falling or landing")
                if arm and not seat and visit==40 and (selector, lower, cache, y) != (7, 8, 1, contact["root_y"]):
                    raise ValueError("the true ledge crossing did not reach ordinary static contact")
                if arm and visit==neutral and (selector or cache or abs(departure.scalar(y)-10)>.001):
                    raise ValueError("natural crossing did not return to renewed-input readiness")
                if arm and visit==neutral+1 and (selector, lower, cache) != (1, 2, 0):
                    raise ValueError("renewed direction did not select the ordinary turn")
                if arm and visit in (0, 1, cross-1, cross, cross+1, 40, neutral, neutral+1, neutral+2):
                    samples[visit] = {"visit": visit, "selector": selector, "lower": lower, "cache": cache,
                                      "root": root, "previous_root": [old_x, old_y, old_z],
                                      "speed": speed, "vertical_speed": vertical,
                                      "actor_pass": actor_pass.get(visit)}
                previous = root
        cases.append({**departure.actor(departure.ORDINARY[seat]), "step_limit": limit, "crossing": cross,
                      "neutral": neutral, "renewed_direction": neutral+1, "static_contact": contact,
                      "edges": list(samples.values())})
    return cases


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("natural ledge output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    payload = departure.payloads(afs)[0]
    stage = stage_payload(payload)
    original = s.fixture_report(fixture, dol, module, ("--natural-ledge",), payload)
    cases = decode(original)
    result = run([Path(native).resolve(strict=True), "--st42"], input=stage, capture_output=True, timeout=20)
    summary = re.fullmatch(rb"Native drop limit: crossing (\d{1,2}); default/40 fall, 100/140 snap; rise and peer controls PASS\n",
                           result.stdout)
    if result.returncode or result.stderr or not summary:
        raise ValueError("portable stage drop comparison failed: "+result.stderr.decode("utf-8", "replace").strip())
    with output.open("xb") as stream:
        stream.write(s.encode({"kind": "gf-retail-natural-ledge", "revision": 1, "prior_receipts": PRIOR,
                               "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
                               "source_stage_member": st42.MEMBER, "edge_x": EDGE, "upper_y": 110, "lower_y": 10,
                               "floor_witness_faces": [row[0] for row in FACES], "cases": cases,
                               "source_trace_sha256": sha256(original.encode("ascii")).hexdigest(),
                               "native_authored_crossing_visit": int(summary[1])}, expanded=("cases",)))
    print("Natural ledge: two loaded walks, two returning world tails, two native endpoint verdicts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
