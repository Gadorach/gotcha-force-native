"""Replay captured Patra direction arithmetic without changing its live world."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from math import isfinite
from pathlib import Path
from subprocess import run

from tools.analyze import retail_type60_turn_contact as contact

s, d, flight = contact.s, contact.d, contact.flight
TURN = "gg4e08-type60-turn-contact.json"
PRIOR = {TURN: "d9bc043852eaf1b8c54058cec7d41b7d7ddb3f1363a9306f6748e40b8152ccd9", **contact.PRIOR}
TEXT = (
    (0x8020BB14, 68, "492e3d053ee6336c226ad94d8947492f358b1941ca2292029efea8a6d4d382bb"),
    (0x8020BB58, 32, "21d8847b36690065b014ea06619a08a1815c763f2e5e75d3f9a10ec905142ff0"),
    (0x8020BB78, 60, "5628e2b0f92b5abb682884c6b2ca18d2286f3036053e283dbc44550998ee11a4"),
)
ZERO3 = (d.ZERO,)*3


@dataclass(frozen=True)
class Operand:
    stage: str
    case: str
    visit: int
    phase: str
    input: tuple
    expected: tuple
    scale: str = d.ZERO


def verify_source(image):
    contact.verify_source(image)
    s.verify_text(image, TEXT)
    for site, entry in ((0x80083DD4, 0x8020BAB8), (0x80144770, 0x8020BAB8), (0x801448A8, 0x8020BAB8),
                        (0x80083B04, 0x8020BAB8), (0x8006C200, 0x8020BAB8), (0x8006C460, 0x8020BAB8),
                        (0x8006C244, 0x8020BB14)):
        s.link(image, site, entry)


def collect(text, stage, recipes, prior, norms, turns):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("normalization world report extent")
    main, birth_rows = [], []
    for line in text.splitlines(keepends=True):
        (birth_rows if line.startswith("type60-birth-aim:") else main).append(line)
    if sha256("".join(main).encode("ascii")).hexdigest()!=prior[TURN]["source_reports"][stage]:
        raise ValueError("normalization trace changed prior turn and contact report")
    pure_flight = "".join(line for line in main if not line.startswith(("type60-turn:", "type60-contact-root:")))
    birth_book, move_book = [], []
    proof = "gg4e08-live-type60.json" if stage=="st42" else "gg4e08-live-size-ledge.json"
    cases = flight.decode(pure_flight, recipes, prior[proof]["source_report_sha256"], birth_book, move_book)
    turn_book = {(t["case"], t["visit"]): t for t in prior[TURN]["turns"] if t["stage"]==stage}
    before_each_birth = d.Report("".join(birth_rows), len(recipes))
    moves = iter(move_book)
    for (name, arm, release, _), case, birth in zip(recipes, cases, birth_book, strict=True):
        basis = before_each_birth.take("type60-birth-aim", (arm, release), "hhh")
        cache = case["launch"]["aim_cache"]
        vel = birth[22:25]
        if cache is not None:
            launch_delta = tuple(d.bits(d.scalar(x)-d.scalar(y)) for x, y in zip(cache, case["launch"]["root"], strict=True))
            norms.append(Operand(stage, name, release, "locked-birth-aim", launch_delta, basis))
        elif basis!=case["launch"]["fallback_axis"]:
            raise ValueError("unlocked birth did not pass the raw joint-1 basis to the factory")
        norms.append(Operand(stage, name, release, "birth-final", basis, birth[19:22]))
        for row in case["steps"]:
            visit = row["visit"]
            move = next(moves)
            ramp, scaled_ramp, second, pre_turn, _, displacement, _ = (
                move[i:i+3] for i in range(2, 23, 3))
            norms.append(Operand(stage, name, visit, "ramp", vel, ramp))
            norms.append(Operand(stage, name, visit, "steer-entry", scaled_ramp, second))
            if row["target_refresh"]:
                t = turn_book.pop((name, visit))
                norms.append(Operand(stage, name, visit, "refresh-heading", pre_turn, tuple(t["heading"])))
                norms.append(Operand(stage, name, visit, "refresh-final", tuple(t["rotated_before_normalization"]),
                                     displacement, move[1]))
                turns.append(t)
            vel = displacement
    if turn_book or next(moves, None) is not None:
        raise ValueError("unconsumed original flight inputs")


def decode(text, norms, turns, packet):
    if (len(norms), len(turns))!=(91, 11):
        raise ValueError("normalization and turn sample extent")
    trace = d.Report(text, 105)
    normalized, steering, controls = [], [], []
    for i, row in enumerate(norms):
        squared, half, correction, factor, *unit = trace.take("carrier-norm", (i,), "h"*7)
        packet.append((*row.input, squared, half, correction, factor, *unit, row.scale, *row.expected))
        normalized.append({
            "stage": row.stage, "case": row.case, "visit": row.visit, "phase": row.phase,
            "input": row.input, "squared": squared, "half_estimate": half, "correction": correction,
            "reciprocal": factor, "unit": unit, "rescale": row.scale if row.scale!=d.ZERO else None,
        })
    for i, row in enumerate(turns):
        factor, length, dot, *axis = trace.take("carrier-steer", (i,), "h"*6)
        if axis!=row["axis"]:
            raise ValueError("detached paired cross differs from live rotation inlet")
        packet.append((*row["heading"], *row["target_delta"], factor, length, dot,
                       row["cosine"], row["applied_radians"], *axis, *row["rotated_before_normalization"]))
        steering.append({
            "stage": row["stage"], "case": row["case"], "visit": row["visit"], "reciprocal": factor,
            "target_length": length, "paired_dot": dot, "cosine": row["cosine"], "axis": axis,
            "applied_radians": row["applied_radians"],
        })
    for i, (name, expected) in enumerate((("right-angle", (1, d.ZERO, contact.CAP)),
                                          ("antiparallel", (1, "BF7FFFFE", contact.CAP)),
                                          ("coincident", (0, d.ZERO, d.ZERO)))):
        turned, cosine, radians, *vecs = trace.take("carrier-turn-control", (i,), "d"+"h"*12)
        if (turned, cosine, radians)!=expected:
            raise ValueError(f"detached {name} turn cap or bypass changed")
        packet.append((f"{turned:08X}", cosine, radians, *vecs))
        controls.append({"case": name, "rotated": bool(turned), "cosine": cosine if turned else None,
                         "applied_radians": radians if turned else None, "axis": vecs[:3] if turned else None,
                         "direction": vecs[3:6], "target_length": vecs[6], "heading": vecs[7:]})
    return normalized, steering, controls


def export(dol, afs, fixture, numeric_fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-60 normalization output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    stages = (("st42", "--type60-norm", flight.live.payload(afs), flight.ST42),
              ("st03", "--type60-ledge-norm",
               flight.live.actor_payload(afs)+b"".join(flight.ledge.short.stage_inputs(afs)[446]), flight.ST03))
    norms, turns, reports = [], [], {}
    for stage, mode, payload, recipes in stages:
        text = s.fixture_report(fixture, dol, module, (mode,), payload)
        reports[stage] = sha256(text.encode("ascii")).hexdigest()
        collect(text, stage, recipes, prior, norms, turns)
    words = [w for row in norms for w in row.input]+[w for row in turns for w in (*row["heading"], *row["target_delta"])]
    raw = s.fixture_report(numeric_fixture, dol, module, (), bytes.fromhex("".join(words)))
    packet = []
    normalized, steering, controls = decode(raw, norms, turns, packet)
    result = run([native.resolve(strict=True), "--source"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(row)+"\n" for row in packet))
    lines = result.stdout.splitlines()
    if (result.returncode or result.stderr or len(lines)!=2
            or lines[0]!="Carrier steering: 91 normalizations, 11 turn inputs, 3 detached controls PASS"):
        raise ValueError("portable carrier normalization did not match: "+result.stderr.strip())
    exact_norm, exact_angle, norm_err, angle_err, rotate_err = d.Report(lines[1], 1).take(
        "approximation", (), "ddhhh")
    if not all(isfinite(d.scalar(w)) and d.scalar(w)>=0 for w in (norm_err, angle_err, rotate_err)):
        raise ValueError("non-finite carrier approximation report")
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type60-normalization", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "world_reports": reports, "numeric_report_sha256": sha256(raw.encode("ascii")).hexdigest(),
            "host_sqrt_exact_units": exact_norm, "host_sqrt_exact_angles": exact_angle,
            "host_sqrt_max_unit_error": norm_err, "host_sqrt_max_angle_error": angle_err,
            "rotation_max_component_error_with_source_length": rotate_err,
            "normalizations": normalized, "steering_inputs": steering, "detached_turns": controls,
        }, expanded=("normalizations", "steering_inputs", "detached_turns")))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "numeric_fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
