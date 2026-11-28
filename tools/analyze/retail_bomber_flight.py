"""Verify loaded normal Time/Remote B travel, stop and early post-stop motion."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path

from tools.analyze import retail_remote_area_geometry as remote
from tools.analyze import retail_sphere_sweep as sweep
from tools.analyze import retail_world_b_placement as placement


s = placement.s
CONTEXT = "gg4e08-bomber-b-context.json"
GEOMETRY = "gg4e08-remote-area-geometry.json"
PRIOR = {
    CONTEXT: "4cdb7c7332477427c3a47e937587c18581fca83731d6e3783c31f0880ea1c90c",
    GEOMETRY: "d9cf3ce1f4c374ed962aa6143d4ad4b9b22fcb5c49dd6590aa0c12f9722470f5",
    "gg4e08-world-b-placement.json": "48389dcc5341ae5863709d6e694296a1f7809e3fbb58348640b7c98f08089f38",
    "gg4e08-sphere-sweep.json": "9a2de04c06fa8fc1beef8ca4e2146809e2449cff4d630ae6c2be6cac12627653",
}
TEXT = (
    (0x800055FC, 52, "74fb9a01b91b2d60cd400a8a96d2781782ea688ddd992f4e5eb472d4b9426438"),
    (0x80045204, 52, "cd6a74d4ec3ade0be57d6c57a0a2e558dee77ab24ebd545f89543a74d162a1a5"),
    (0x8003D964, 568, "8ddfbdd08bab88c4cd6741dfa6827596ed77bdb238c43abec35293d0a8c97863"),
)
VISITS, STOP = 160, 52
SAMPLES = (1, 2, 6, 45, 46, 50, 51, 52, 53, 85, 86, 95, 104, 105, 137, 138, 160)
ANGLE_RATE, SINE_SCALE = 0x180, "38C90FDB"
AMPLITUDE, FLOOR_MARGIN, ANCHOR_STEP, SWEEP_DISTANCE = 40., 150., .125, .5
CONTROL_NAMES = ("unchanged-callback", "lower-empty-grid-fallback", "nonzero-phase-draw")
bits, rounded, f32, values = remote.bits, remote.rounded, remote.f32, remote.values


def verify_source(image):
    placement.verify_source(image)
    sweep.verify_source(image)
    s.verify_text(image, TEXT)
    for key, area in ((2, 19), (3, 20)):
        row = image.read(0x80317064+20*key, 20, "data")
        if row[8:].hex().upper() != remote.SPEED + remote.SPEED_STEP + f"{area:08X}":
            raise ValueError("Bomber flight speed, deceleration or terminal key changed")
    for site, target in ((0x800E0C40, 0x800055FC), (0x800E0C5C, 0x80045204), (0x800E0C7C, 0x8003D964),
                         (0x800E0CA0, 0x8020BA9C), (0x800E0CB0, 0x8020BA54), (0x800E0CC8, 0x80045204),
                         (0x80045220, 0x8023C9E8)):
        s.link(image, site, target)
    if (image.read(0x80438D90, 12, "data").hex().upper() != "".join(map(bits, (AMPLITUDE, FLOOR_MARGIN, ANCHOR_STEP)))
            or image.read(0x80437078, 4, "data").hex().upper() != SINE_SCALE
            or image.read(0x800E0CBC, 4, "text") != bytes.fromhex("38030180")
            or image.read(0x800E0BFC, 8, "text") != bytes.fromhex("EC22082AD03E0044")):
        raise ValueError("Bomber stop or vertical-clock operand changed")


def verify_parent_descriptor(payload, model):
    offset = sum(size for _, size, _ in placement.dual.MODELS[0][3])
    offset += 432 + placement.SCOPE[model][6]
    row = payload[offset:offset+80]
    if len(row) != 80 or row[:4] != b"\0\0\0\3" or row[12:28] != bytes.fromhex("00"*12+"41A00000"):
        raise ValueError("Bomber flight parent is not the exact zero-offset radius-20 dual-role sphere")


class Report:
    def __init__(self, text):
        self.rows = text.splitlines()
        self.pos = 0
        if not text.isascii() or len(text) > 48_000 or len(self.rows) != 1+VISITS+3*6:
            raise ValueError("Bomber flight report extent")

    def take(self, tag, fields, widths=(0,)):
        expected = [f"bomber-{tag}:", *map(str, fields)]
        if self.pos >= len(self.rows):
            raise ValueError("missing Bomber flight observation")
        row = self.rows[self.pos].split()
        self.pos += 1
        if row[:len(expected)] != expected or len(row)-len(expected) not in widths:
            raise ValueError(f"Bomber flight {tag} changed at report row {self.pos}")
        return row[len(expected):]


def sine(angle):
    angle = ((angle + 0x8000) & 0xFFFF) - 0x8000
    return rounded(math.sin(rounded(angle*f32(SINE_SCALE))))


def start_bob(position_y, floor_y, angle):
    return rounded(position_y-AMPLITUDE*sine(angle)), rounded(floor_y+FLOOR_MARGIN)


def bob_step(anchor_y, min_y, angle):
    """Return new position, retained anchor and advanced phase in source order."""
    angle = (angle+ANGLE_RATE) & 0xFFFF
    y = rounded(anchor_y+AMPLITUDE*sine(angle))
    if anchor_y > min_y:
        anchor_y = rounded(anchor_y-ANCHOR_STEP)
    return y, anchor_y, angle


def decode_controls(probe, model_id, position_y):
    arms = []
    for arm, (name, floor_y, phase) in enumerate(zip(CONTROL_NAMES, (0., -100., 0.), (0, 0, 0x1000), strict=True)):
        floor = bits(floor_y)
        probe.take("stop-input", (model_id, arm, floor, f"{phase:04X}"))
        anchor_y, min_y = start_bob(position_y, floor_y, phase)
        y, angle, samples = position_y, phase, []
        for n in range(5):
            if n:
                y, anchor_y, angle = bob_step(anchor_y, min_y, angle)
            observed = (f"{angle:04X}", bits(y), bits(anchor_y), bits(min_y))
            probe.take("stop-update", (model_id, arm, n, *observed))
            samples.append({"after_stop": n, "angle": observed[0], "y_bits": observed[1],
                            "anchor_y_bits": observed[2], "minimum_anchor_y_bits": observed[3]})
        arms.append({"case": name, "floor_return_bits": floor, "initial_angle": f"{phase:04X}", "samples": samples})
    return arms


def shape_publication(fields, position, previous, visit):
    """Check the original effective sphere/capsule and its distinct broad field."""
    if len(fields) not in (6, 12):
        raise ValueError("Bomber flight shape row extent")
    center, core, bound, kind = fields[:3], fields[3], fields[4], fields[5]
    values(fields[:5])
    distance = rounded(math.dist(position, previous))
    capsule = visit != 1 and distance > SWEEP_DISTANCE
    expected = tuple(rounded((a+b)*.5) for a, b in zip(previous, position, strict=True)) if capsule else position
    expected_bound = bits(20+(distance*.5 if capsule else distance))
    if (core != "41A00000" or kind != ("2" if capsule else "0") or center != list(map(bits, expected))
            or (fields[6:] != ([*map(bits, previous), *map(bits, position)] if capsule else []))):
        raise ValueError("Bomber flight effective geometry disagrees with consecutive published points")
    ulps = abs(int(expected_bound, 16)-int(bound, 16))
    if ulps > 2:
        raise ValueError("Bomber flight broad-field expansion changed")
    data = {"kind": int(kind), "centre_bits": center, "core_radius_bits": core, "broad_field_bits": bound}
    if capsule:
        data["segment_endpoints_bits"] = [fields[6:9], fields[9:12]]
    return data, ulps


def decode(report, model, launch):
    probe = Report(report)
    name, stock, key, pose, timer, _, _, _ = placement.SCOPE[model]
    model_id = f"{model:04X}"
    probe.take("flight-open", (model_id, 174, stock, 18, "00070007"))
    position = previous = values(launch["world_root_bits"])
    direction = values(launch["unit_direction_bits"])
    speed, angle, anchor, min_y = f32(launch["launch_speed_scale_bits"]), 0, (0., 0., 0.), 0.
    samples, runs, controls = [], [], None
    max_ulps = 0
    for n in range(1, VISITS+1):
        if n == STOP:
            controls = decode_controls(probe, model_id, position[1])
            if speed <= 0 or rounded(speed+f32(remote.SPEED_STEP)) > 0:
                raise ValueError("Bomber flight did not arrive at the positive-residual stop boundary")
            speed = 0.
            anchor_y, min_y = start_bob(position[1], 0., angle)
            anchor = (position[0], anchor_y, position[2])
        elif 1 < n < STOP:
            position, speed = remote.flight_step(position, direction, speed)
        elif n > STOP:
            y, anchor_y, angle = bob_step(anchor[1], min_y, angle)
            position = (anchor[0], y, anchor[2])
            anchor = (anchor[0], anchor_y, anchor[2])
        phase = int(n >= STOP)
        fields = probe.take("flight-visit", (model_id, n, timer-n+1, phase, f"{angle:04X}", bits(speed)), (16, 22))
        if fields[:10] != list(map(bits, (*position, *direction, *anchor, min_y))):
            raise ValueError(f"Bomber flight root, direction or anchor changed: {name}/{n}")
        shape, ulps = shape_publication(fields[10:], position, previous, n)
        max_ulps = max(max_ulps, ulps)
        if not runs or runs[-1]["kind"] != shape["kind"]:
            runs.append({"first_visit": n, "last_visit": n, "kind": shape["kind"]})
        else:
            runs[-1]["last_visit"] = n
        if n in SAMPLES:
            samples.append({"visit_from_b": n, "countdown": timer-n+1, "substate": phase, "angle": f"{angle:04X}",
                            "speed_bits": bits(speed), "position_bits": fields[:3], "anchor_bits": fields[6:9],
                            "minimum_anchor_y_bits": fields[9], "published_parent_shape": shape})
        previous = position
    if probe.pos != len(probe.rows):
        raise ValueError("extra Bomber flight observations")
    return {"borg": f"gg4e08:{model:04x}", "variant": "normal", "key": key, "pose": pose, "stock_after_b": stock-1,
            "direction_bits": launch["unit_direction_bits"], "initial_countdown": timer, "coordinator_visits": VISITS,
            "last_moving_substate_visit": STOP-1, "stop_visit": STOP, "first_bob_visit": STOP+1,
            "observation_sha256": sha256(report.encode("ascii")).hexdigest(), "samples": samples,
            "published_kind_runs": runs, "max_parent_broad_error_ulps": max_ulps, "discarded_stop_controls": controls}


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Bomber flight output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payloads = placement.payloads(afs)
    rows = []
    for model, payload in payloads.items():
        verify_parent_descriptor(payload, model)
        name = placement.SCOPE[model][0]
        context = next(w for w in prior[CONTEXT]["witnesses"] if w["borg"] == f"gg4e08:{model:04x}")
        inlet = next(a for a in context["layouts"] if a["declared_start_planar_separation"] == 300)
        launch = next(c["origin"] for c in inlet["cases"] if c["case"] == "fresh-b")
        rows.append(decode(s.fixture_report(fixture, dol, module, (f"--world-{name}-b-flight",), payload), model, launch))
    old = next(snapshot for snapshot in prior[GEOMETRY]["parent_samples"]
               if snapshot["parent_token"] == 1 and snapshot["visit"] == 6)
    remote_six = next(sample for sample in rows[1]["samples"] if sample["visit_from_b"] == 6)
    if (remote_six["position_bits"], remote_six["speed_bits"]) != (old["position_bits"], old["speed_bits"]):
        raise ValueError("Remote paid flight does not reproduce the earlier cascade root")
    raw = s.encode({
        "kind": "gf-retail-bomber-flight", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "shared_operands": {"initial_speed_bits": remote.SPEED, "speed_step_bits": remote.SPEED_STEP,
                            "post_stop_angle_step": f"{ANGLE_RATE:04X}", "angle_radians_scale_bits": SINE_SCALE,
                            "bob_amplitude": AMPLITUDE, "floor_margin": FLOOR_MARGIN, "anchor_fall_step": ANCHOR_STEP,
                            "swept_shape_distance_threshold": SWEEP_DISTANCE},
        "witnesses": rows,
        "notes": [
            "Both loaded actors pay for one real B and continue in the initialized empty grid. No asset, timing state, pose, root, input clock, or collision shape is edited in the retained visits.",
            "The paid visit publishes at the launch point. Speed decreases before translation. A small positive binary32 residual keeps moving substate through visit 51 even when the position bits do not change. Visit 52 clamps speed and initializes the anchor; angle advancement begins on 53.",
            "The lower empty-grid fallback and nonzero RNG-byte controls replay only the update callback on discarded copies of the naturally moving inlet, not the full coordinator. The minimum governs anchor decay, not directly clamped output height.",
            "The same dual-role descriptor publishes a swept capsule only when consecutive centres travel farther than 0.5. Parent root and swept broad centre must not be treated as the same point.",
            "This does not qualify expiry, real-stage floor contacts, a live random distribution, changed-rate motion, native binding, hardware or whole-game behavior.",
        ],
    }, expanded=("witnesses",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "coordinator_visits": VISITS*len(rows), "isolated_stop_updates": 15*len(rows)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
