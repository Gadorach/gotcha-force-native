"""Qualify launch and powered-flight cuts for the live normal Patra carrier."""
import argparse
from hashlib import sha256
from math import hypot
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_size_ledge as ledge
from tools.analyze import retail_live_type60 as live

s, d = live.s, live.d
PRIOR = {
    "gg4e08-live-type60.json": ledge.PRIOR["gg4e08-live-type60.json"],
    "gg4e08-live-size-ledge.json": "daee7b9491de5fa582958c7d148c8f7545b6b3455d1a61d33a51192485f00528",
    "gg4e08-native-posed-size-ledge.json": "83a3bcd81074c42a027724bf7d47704d520203e6ef963758df5e6c6b0b4e23d6",
}
TEXT = (
    (0x80144834, 328, "f7b2b9a31890c66a4dfe9b0e21ced14a9a0b1c692c46beb8e02912c96602ef64"),
    (0x80083D60, 260, "8ce18e479fb680ac6c5bd6df0e0474574b9d8a6519e08ecf9683433746e6ee44"),
    (0x80083874, 608, "c23840ec87ffac5a9781bf853f48d6d127c56575e5556a3a140a72e20ca5b47e"),
    (0x80083AD4, 208, "15edc0cf80125dea119cd052c77b612f22bbd0f8371d90c86159d023a7da5b23"),
    (0x800833EC, 168, "0ac7d422b3aa67d0807ea641feee4a9a520b76af8776bafc8436ec30617155f9"),
    (0x8020B7A8, 84, "0e86b49668bd9172bfd1256aa2842a4326032efab48cb6b8df58523a63992e78"),
    (0x8020BA9C, 28, "e0fbf8bbb6f184d7b21d322b68975adca6dc652510963c83c95b9ceb63e0671d"),
    (0x8020BAB8, 68, "0bedb847db29f7910fad9eb0124a664fee124a375a096925888092f01a159310"),
    (0x8006C440, 88, "3536755d13e7dad05c4305b47c4e69e018fd32ba433fd70452e48518be9d203e"),
)
ST42 = (("unlocked-miss", 0, 19, 27), ("grounded-contact", 1, 30, 36), ("jumping-contact", 2, 30, 41))
ST03 = (("ledge-contact", 1, 30, 36),)
ZERO3 = (d.ZERO,)*3


def verify_source(image):
    ledge.verify_source(image)
    s.verify_text(image, TEXT)
    for call, target in ((0x8014474C, 0x8020B7A8), (0x8014475C, 0x80083D60), (0x80144780, 0x8020BA9C),
                         (0x801448B8, 0x8020BA9C), (0x801448C4, 0x80083874), (0x801448D8, 0x80083AD4),
                         (0x801448E0, 0x800833EC), (0x80083B14, 0x8020BA9C), (0x80083B50, 0x8006C440)):
        s.link(image, call, target)
    if image.read(0x8033D300, 8, "data") != bytes.fromhex("8014468480144834"):
        raise ValueError("type-60 initializer and powered callback changed")
    for key in range(4):
        row = image.read(live.cast.FACTORY_TABLE+44*key, 44, "data")
        if struct.unpack(">BBhhh3fhh5f", row) != (7, 1, 6, 1+key%2, 2, -10, 0, 90, 480, 2, 3, 50, 15, 45, 5):
            raise ValueError("type-60 row changed")


def decode(text, cases, prior, births, moves):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("type-60 flight report extent")
    main, flight = [], []
    for line in text.splitlines(keepends=True):
        (flight if line.startswith(("type60-launch:", "type60-flight:")) else main).append(line)
    if sha256("".join(main).encode("ascii")).hexdigest() != prior:
        raise ValueError("observing flight changed the existing live world receipt")
    trace = d.Report("".join(flight), sum(end-release+1 for _, _, release, end in cases))
    out = []
    for name, arm, release, end in cases:
        life, cadence, handle, speed, cap, *raw = trace.take("type60-launch", (arm, release), "ddd"+"h"*38)
        matrix = raw[:12]
        local, root, cache, centre, fallback, unit, velocity, published = (tuple(raw[i:i+3]) for i in range(12, 36, 3))
        local_expected = tuple(map(d.bits, (-10, 0, 90)))
        if ((life, cadence, bool(handle), speed, cap, local, root) !=
                (480, 2, bool(arm), d.bits(15), d.bits(45), local_expected, published) or handle>16):
            raise ValueError("type-60 birth, caps or pose-space inlet changed")
        delta = [d.scalar(a)-d.scalar(b) for a, b in zip(cache, root, strict=True)] if handle else list(map(d.scalar, fallback))
        norm = hypot(*delta)
        if (not norm or any(abs(d.scalar(w)-x/norm)>.00001 for w, x in zip(unit, delta, strict=True))
                or (handle and cache!=centre) or (not handle and centre!=ZERO3)):
            raise ValueError("launch did not select the cached aim point or the owner fallback basis")
        births.append((*matrix, *local, *root, speed, *unit, *velocity))
        steps, previous_speed, previous_root = [], speed, root
        for n in range(release+1, end+1):
            prior_lock, lock, cd0, cd1, timer, phase, turned, old_speed, ramp, turn_operand, stored, *words = trace.take(
                "type60-flight", (arm, n), "d"*7+"h"*31)
            norm_in, ramped, renormalized, pre_turn, start, displacement, endpoint, world, target = (
                tuple(words[i:i+3]) for i in range(0, 27, 3))
            expects_turn = bool(handle and cadence==1)
            expects_cadence = (2 if expects_turn else 1) if handle else 2
            if ((prior_lock, lock, cd0, cd1, timer, phase, turned, old_speed, stored, turn_operand, start) != (
                    handle, handle, cadence, expects_cadence, 480-(n-release), 1, int(expects_turn),
                    previous_speed, ramp, d.bits(3), previous_root) or (not handle and target!=ZERO3)):
                raise ValueError("type-60 flight changed its ramp, target gate or original callback order")
            if (not expects_turn and pre_turn!=displacement) or (world!=endpoint)!=bool(handle and n==end):
                raise ValueError("type-60 lost the boundary between the movement vector and the contact world")
            moves.append((old_speed, ramp, *norm_in, *ramped, *renormalized, *pre_turn, *start, *displacement, *endpoint))
            steps.append({"visit": n, "speed": ramp, "target_refresh": bool(turned), "cadence_after": cd1,
                          "current_lock_centre": target if handle else None, "pre_turn_velocity": pre_turn,
                          "displacement": displacement,
                          "root_after_motion": endpoint, "world_root": world})
            cadence, previous_speed, previous_root = cd1, ramp, world
        out.append({"case": name, "release_visit": release, "lock_descriptor": handle-1 if handle else None,
                    "launch": {"joint": 7, "local_point": local, "root": root, "joint_matrix": matrix,
                               "aim_cache": cache if handle else None, "fallback_joint": None if handle else 1,
                               "fallback_axis": None if handle else fallback, "speed": speed, "velocity": velocity,
                               "life": life},
                    "steps": steps})
    return out


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-60 flight output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    receipts = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    stages = (("st42", "--type60-flight", live.payload(afs), ST42, "gg4e08-live-type60.json"),
              ("st03", "--type60-ledge-flight", live.actor_payload(afs)+b"".join(ledge.short.stage_inputs(afs)[446]),
               ST03, "gg4e08-live-size-ledge.json"))
    births, moves, cases, reports = [], [], [], {}
    for name, mode, payload, branches, proof in stages:
        text = s.fixture_report(fixture, dol, module, (mode,), payload)
        reports[name] = sha256(text.encode("ascii")).hexdigest()
        for case in decode(text, branches, receipts[proof]["source_report_sha256"], births, moves):
            cases.append({"stage": name, **case})
    result = run([native.resolve(strict=True), "--source"], text=True, capture_output=True, timeout=20,
                 input="".join(" ".join(row)+"\n" for row in births+moves))
    if (result.returncode or result.stderr or
            result.stdout!="Carrier flight: four launch transforms and 31 early flight steps PASS\n"):
        raise ValueError(f"portable carrier math did not match: {result.stderr.strip()}")
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type60-flight", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "source_reports": reports,
            "live_key": 0, "static_row_count": 4, "initial_speed": 15, "maximum_speed": 45, "gain_before_motion": 5,
            "target_refresh_operand": 3, "range_gate_operand": 50, "target_refresh_period": 2,
            "portable_launches": len(births), "portable_steps": len(moves), "cases": cases,
        }, expanded=("cases",)))
    print("Original type-60 flight: four live births and 31 powered visits")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
