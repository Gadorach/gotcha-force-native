"""Verify Remote's neutral idle period and the grounded launch-height adjustment."""
import argparse
from collections import Counter
from hashlib import sha256
import json
import math
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_remote_launch_basis as basis


s = basis.s
geometry = basis.geometry
receivers = basis.receivers
BASIS = "gg4e08-remote-launch-basis.json"
PRIOR = {**basis.PRIOR, BASIS: "2e8384f22c489d8a9c35cf179a11cc81c156529eafc41190013756454ea83e74"}
TEXT = (
    (0x800465FC, 156, "7ed4ac7350606317cb9c955ccda304c0989e84dfa9b16052184c41b33a5be24f"),
    (0x80046754, 72, "dab21dfac6dedaabc6b1c10ef17f7adb824ffe7e5742e8161fbb1db015a4fdde"),
    (0x80046BD0, 304, "8eb7629551da53d25aedebd78bd1a11804468247065eb4685b79f68cfa013cbd"),
    (0x80046E7C, 120, "0d3af7347d1335ae1992342a6a7b467fcb746d25c904521df36b9e89fd4d6d0f"),
    (0x80046F08, 604, "7fc36ec2addbca5604997cf3b8977c264e6dce3ba94fd21e305850ea7843db24"),
    (0x80047904, 296, "79704ea5e729833d36b5d4bb4164d21d3711b0db9e51b63a6bbef9da0ffda41e"),
)
PERIOD, FIRST_CURSOR, VISITS = 116, 126, 123
bits, f32, values = geometry.bits, geometry.f32, geometry.values


def verify_source(image):
    geometry.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x80054160, 0x800465FC), (0x8004661C, 0x80046754),
                         (0x80046628, 0x80046BD0), (0x8004663C, 0x80046E7C),
                         (0x80046648, 0x80046BD0), (0x80046668, 0x80047904)):
        s.link(image, site, target)


def split(text, prefix, limit):
    if not text.isascii() or len(text) > limit:
        raise ValueError("Remote idle report extent")
    prior, new = [], []
    for line in text.splitlines():
        (new if line.startswith(prefix) else prior).append(line)
    return "\n".join(prior), receivers.Report("\n".join(new), 32_000)


def series(report, native):
    rows = []
    for n in range(VISITS+1):
        fields = report.take("source-idle-visit", (n, bits(FIRST_CURSOR+n)), 13)
        if not re.fullmatch(r"[0-9A-F]{16}", fields[0]):
            raise ValueError("Remote idle local-pose digest encoding")
        values(fields[1:])
        if fields[2] != fields[5]:
            raise ValueError("neutral source bone-one height differs from the applied grounded adjustment")
        rows.append(fields)
    matches = lambda length: sum(a == b for a, b in zip(rows[:-length], rows[length:], strict=True))
    if matches(PERIOD) != 8 or matches(PERIOD+1) or len({r[0] for r in rows[:PERIOD]}) != PERIOD:
        raise ValueError("Remote idle local and world observations do not repeat at the qualified period")
    n = len(native)
    if n != PERIOD+1 or native[0] != native[-1]:
        raise ValueError("installed Remote idle endpoint differs from the first sample")
    errors = Counter()
    other_exact = 0
    for cursor, row in enumerate(rows, FIRST_CURSOR):
        errors[abs(int(row[1], 16)-int(native[cursor % PERIOD], 16))] += 1
        other_exact += row[1] == native[cursor % n]
    if max(errors) > 2 or other_exact:
        raise ValueError("Remote idle local lane does not agree only with the end-excluding comparison")
    return rows, {
        "first_cursor": FIRST_CURSOR, "last_cursor": FIRST_CURSOR+VISITS, "returning_neutral_visits": VISITS,
        "period_at_unit_rate": PERIOD, "matching_observations_at_plus_116": matches(PERIOD),
        "matching_observations_at_plus_117": matches(PERIOD+1),
        "source_pose_observation_sha256": sha256("\n".join(" ".join(r) for r in rows).encode("ascii")).hexdigest(),
        "installed_bone_one_local_y_ulp_counts": dict(errors), "end_inclusive_exact_bone_one_local_y_count": other_exact,
        "wrap_samples": [
            {"cursor": c, "installed_corresponding_frame": c % PERIOD, "source_bone_one_local_y_bits": rows[c-FIRST_CURSOR][1],
             "installed_bone_one_local_y_bits": native[c % PERIOD], "source_local_pose_digest": rows[c-FIRST_CURSOR][0]}
            for c in (230, 231, 232, 233, 234)
        ],
    }


def stamp(probe, stage, visit, cursor):
    fields = probe.take(f"source-idle-{stage}", (visit, bits(cursor)), 18)
    values(fields)
    local_y, retained_y, adjust_y, velocity_y, bone_one_y, point_bone_y = fields[:6]
    matrix = fields[6:]
    if retained_y != "00000000" or matrix[7] != point_bone_y:
        raise ValueError("Remote idle paid pose left the scoped vertical lane")
    return {"local_y_bits": local_y, "adjust_y_bits": adjust_y, "ground_velocity_y_bits": velocity_y,
            "bone_one_world_y_bits": bone_one_y, "point_bone_world_y_bits": point_bone_y}, matrix


def paid(probe, image, launch, source, native, neutral):
    visit, cursor = launch["visit"], source["paid_pose_cursor"]
    opened, _ = stamp(probe, "publisher-inlet", visit, cursor)
    first, first_mat = stamp(probe, "first-pass", visit, cursor)
    index, handler = 0, "80046F08"
    probe.take("source-idle-ground", (visit, index, handler))
    if handler != image.read(0x802D0D60+4*index, 4, "data").hex().upper():
        raise ValueError("Remote idle grounded handler does not match its checked source table")
    before, before_mat = stamp(probe, "before-look", visit, cursor)
    final, final_mat = stamp(probe, "final", visit, cursor)
    control, control_mat = stamp(probe, "prior-adjust-y", visit, cursor)
    restored = probe.take("source-idle-adjust-launch", (visit,), 6)
    point, direction = basis.pair(restored)
    local = values(launch["local_point_bits"])
    corrected, compared_direction = basis.pair(native["arms"][-1]["point_bits"]+native["arms"][-1]["direction_bits"])
    source_point, source_direction = basis.pair(launch["origin_bits"]+launch["direction_bits"])
    basis.require_near(source_point, geometry.transform(values(final_mat), local), "Remote idle paid final matrix changed")
    basis.require_near(point, geometry.transform(values(control_mat), local), "Remote idle grounded-y launch control changed")
    if (first["local_y_bits"] != first["adjust_y_bits"] or first["bone_one_world_y_bits"] != first["adjust_y_bits"]
            or first["local_y_bits"] != neutral[visit][1]
            or any(r["local_y_bits"] != first["local_y_bits"] for r in (opened, before, final, control))
            or before != final or before_mat != final_mat or first_mat != control_mat
            or final_mat[:7]+final_mat[8:] != first_mat[:7]+first_mat[8:]
            or first["adjust_y_bits"] != control["adjust_y_bits"]
            or control["ground_velocity_y_bits"] != final["ground_velocity_y_bits"]
            or bits(f32(first["adjust_y_bits"])+f32(final["ground_velocity_y_bits"])) != final["adjust_y_bits"]
            or final["adjust_y_bits"] != final["bone_one_world_y_bits"] or source_direction != direction
            or point[0] != source_point[0] or point[2] != source_point[2] or point[1] <= source_point[1]
            or math.dist(point, corrected) > .0001 or math.dist(direction, compared_direction) > .000001):
        raise ValueError("Remote grounded-y control no longer isolates the remaining launch height")
    return {
        "press_visit": visit, "source_cursor": cursor, "installed_corresponding_frame": native["arms"][-1]["installed_frame"],
        "grounded_table_slot": index, "grounded_handler": handler,
        "first_world": first, "grounded_world": final, "prior_y_control": control,
        "look_tail_preserves_selected_matrix": True,
        "live_source_point_bits": launch["origin_bits"], "prior_y_source_point_bits": restored[:3],
        "aligned_installed_point_bits": native["arms"][-1]["point_bits"],
        "live_launch_y_shift_from_ground": f"{source_point[1]-point[1]:.9f}",
        "remaining_point_distance_after_control": f"{math.dist(point, corrected):.9f}",
    }


def export(dol, afs, fixture, module, native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote idle pose output already exists")
    dol, module, native, packages, art = (Path(p).resolve(strict=True) for p in (dol, module, native, packages, art))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    desc = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    before = receivers.read_packages(packages)
    if receivers.normal_rigs(payload, before) != prior[basis.BINDING]["rigs"]:
        raise ValueError("Remote idle needs the exact previously qualified installed inputs")
    old, observation = split(s.fixture_report(fixture, dol, module, ("--world-remote-idle-pose",), payload),
                             "source-idle-", 80_000)
    original = basis.decode_source(old, prior, desc)
    if original != prior[BASIS]["original_paid_initializer"]:
        raise ValueError("Remote idle observation changed the prior original paid launch")
    cursors = " ".join(str(row["paid_pose_cursor"]) for row in original)
    p = run([native, "--installed-idle-wrap", packages, art], input=cursors, capture_output=True, text=True, timeout=45)
    if p.returncode or p.stderr or receivers.read_packages(packages) != before:
        raise ValueError("Remote idle installed probe refused or changed an input: " + p.stderr.strip())
    old, curve_report = split(p.stdout, "native-idle-", 32_000)
    installed = basis.decode_native(old, prior, original)
    if installed != prior[BASIS]["installed_paid_markers"]:
        raise ValueError("Remote idle observation changed the prior installed marker comparison")
    curve = [curve_report.take("native-idle-local", (n,), 1)[0] for n in range(PERIOD+1)]
    values(curve)
    curve_report.done()
    neutral, repeat = series(observation, curve)
    cases = [paid(observation, image, launch, source, marker, neutral)
             for launch, source, marker in zip(prior[receivers.GEOMETRY]["launches"], original, installed, strict=True)]
    observation.done()
    blob = s.encode({
        "kind": "gf-retail-remote-idle-pose", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "neutral_repeat": repeat, "paid_grounded_translation": cases,
        "notes": [
            "The neutral continuation uses the loaded three-body scene and initialized empty grid. Nothing in its clock, pose, actor root or sampled local fields is seeded. The raw cursor continues increasing across the loop seam.",
            "The observed unit-rate period is independently witnessed by repeated source pose digests and the installed bone-one local Y curve. It qualifies this neutral clip and layout, not every original playback mode or rate.",
            "At each real paid initializer the original complete publisher matches the staged first-world, indexed grounded, second-world and look passes. A discarded fork restores only the prior vertical adjustment, then requests the same already-authorized initializer with its resulting matrices.",
            "Release-height causality is scoped to these supplied inputs. No native grounding, release timing, heading policy, extracted package, receiver sampling or key 19/20 binding changed.",
        ],
    }, expanded=("paid_grounded_translation",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "neutral_visits": VISITS, "repeat_matches": repeat["matching_observations_at_plus_116"],
            "paid_y_controls": len(cases)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "art", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.art, args.output),
                     sort_keys=True))
