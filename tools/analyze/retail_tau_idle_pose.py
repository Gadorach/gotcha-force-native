"""Join Tau's original idle translation scale to its installed motion track."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_remote_terminal_pose as terminal

s, geometry, receivers = terminal.s, terminal.geometry, terminal.receivers
TERMINAL = "gg4e08-remote-terminal-pose.json"
PRIOR = {**terminal.PRIOR, TERMINAL: "8b8ae872ec01cbcd7dfa1d0439bda95fb94336436b9c2da3347be70051d7f073"}
TEXT = (
    (0x8004BB14, 756, "63f0151abf89a6275e77bc14f1b6e842d74cc6b5bc2d7d27430690d5dad89c8a"),
    (0x8004ACDC, 236, "0051dcdd293da9bac65fb7946b5264033ab06d53e83b23cf3bef352e7b1d8ed2"),
)
BORGS = geometry.BORGS
CONFIG = 0x80377918
PERIOD, VISITS, START = 120, 125, 143
SCALE_SLOT = 1
SCALE = "3F6C4A56"
bits, f32, values = geometry.bits, geometry.f32, geometry.values


def verify_source(image):
    terminal.idle.verify_source(image)
    s.verify_text(image, TEXT)
    s.link(image, 0x8004ADB0, 0x8020BA9C)
    s.link(image, 0x8004ACB8, 0x8004ACDC)
    return [image.read(CONFIG+i, 4, "data").hex().upper() for i in range(0x58, 0x6C, 4)]


def scaled(row, factor):
    return [bits(x*factor) for x in values(row)]


def read_native(text):
    rows = receivers.Report(text, 12_000)
    bind = rows.take("tau-native-idle", (0, 0, PERIOD, 100, 20, 0, 3), 3)
    values(bind)
    tracks = []
    for channel, frac, slope, size in ((5, 46, 136, 7), (6, 73, 0, 41), (7, 46, 0, 41)):
        rows.take("tau-native-track", (channel, frac, slope, "00000000", size))
        tracks.append({"channel": channel, "value_format": frac, "slope_format": slope, "payload_size": size})
    samples = [rows.take("tau-native-frame", (frame, "00E0"), 3) for frame in range(PERIOD+1)]
    rows.done()
    if samples[PERIOD] != samples[0] or any(values(p)[1] <= 0 for p in samples):
        raise ValueError("Tau idle clip endpoint or local animation samples changed")
    return bind, tracks, samples


def read_source(text, prior, descriptors, operands):
    if not text.isascii() or len(text) > 110_000:
        raise ValueError("Tau idle source report extent")
    old, extra = [], []
    for row in text.splitlines():
        (extra if row.startswith("tau-idle-") else old).append(row)
    _, actors, retained_roots, inputs, _ = terminal.original("\n".join(old), prior, descriptors)
    if retained_roots != prior[TERMINAL]["tau_root_controls"]:
        raise ValueError("Tau idle observation changed the retained collider controls")
    actor_receipt = {(r["visit_from_x"], r["seat"]): r for r in prior[TERMINAL]["poses"]}
    for key, state in actors.items():
        if any(v != actor_receipt[key][k] for k, v in state.items() if k not in ("logical", "special")):
            raise ValueError("Tau idle observation changed a retained actor pose")
    exact_locals = {key: row[17:20] for key, row in zip(actors, inputs, strict=True) if key[1] == 2}
    report = receivers.Report("\n".join(extra), 18_000)
    poses = []
    for visit in range(VISITS):
        d = report.take("tau-idle-visit", (visit,), 7)
        clock, frame = values(d[1:3])
        if (not re.fullmatch(r"[0-9A-F]{8}", d[0]) or int(d[0], 16) == 0 or
                (poses and d[0] != poses[0][0]) or clock != START+visit or frame != clock%PERIOD or
                not re.fullmatch(r"[0-9A-F]{16}", d[3])):
            raise ValueError("Tau idle sequence changed the live clip, cursor or digest")
        values(d[-3:])
        poses.append(d)
    repeated_head = poses[:VISITS-PERIOD]
    if not repeated_head or any(a[2:] != b[2:] for a, b in zip(repeated_head, poses[PERIOD:], strict=True)):
        raise ValueError("Tau locals do not repeat after the observed 120-visit cycle")
    factors = [bits(f32(operands[4])/f32(v)) for v in operands[:4]]
    if factors[SCALE_SLOT] != SCALE:
        raise ValueError("selected Tau initializer scale changed")
    controls = []
    for visit, frame in ((2, 25), (3, 26)):
        report.take("tau-idle-scale-bank", (visit, f"{CONFIG:08X}", *operands, *factors))
        for lane in range(2):
            report.take("tau-idle-selection", (visit, lane, SCALE_SLOT, bits(144+visit), bits(frame)))
        observed = report.take("tau-idle-unity", (visit,), 6)
        if (observed[:3] != poses[visit][-3:] or observed[:3] != exact_locals[visit, 2] or
                scaled(observed[3:], f32(SCALE)) != observed[:3] or observed[:3] == observed[3:]):
            raise ValueError("a one-factor unity control did not isolate Tau joint-one local XYZ")
        controls.append({"visit_from_x": visit, "idle_frame": frame, "retained_local_bits": observed[:3],
                         "unity_local_bits": observed[3:]})
    report.done()
    if not (exact_locals[8, 2] == exact_locals[19, 2] == exact_locals[3, 2]):
        raise ValueError("post-hit Tau must retain the already scaled local sample")
    return poses, factors, controls


def compare(source, native):
    modes = {"unscaled": 0., "exact_scale": 0., "rounded_percent_92": 0., "scale_y_only": 0.}
    exact = [0]*3
    for p in source:
        frame = int(f32(p[2]))
        expected = values(p[-3:])
        raw = native[frame]
        fixed = scaled(raw, f32(SCALE))
        variants = (raw, fixed, scaled(raw, f32(bits(.92))), [raw[0], fixed[1], raw[2]])
        for name, variant in zip(modes, variants, strict=True):
            modes[name] = max(modes[name], math.dist(expected, values(variant)))
        for i, (a, b) in enumerate(zip(fixed, p[-3:], strict=True)):
            exact[i] += int(a == b)
    if (modes["exact_scale"] > .00002 or modes["unscaled"] < 7 or
            modes["rounded_percent_92"] < .2 or modes["scale_y_only"] < .02):
        raise ValueError("Tau idle projection failed to distinguish exact, all-axis scale")
    return {"local_xyz_max_errors": {k: f"{v:.9f}" for k, v in modes.items()},
            "exact_scaled_axis_sample_counts": exact}


def export(dol, afs, fixture, module, native, packages, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Tau idle output already exists")
    dol, module, native, packages = (Path(p).resolve(strict=True) for p in (dol, module, native, packages))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    operands = verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    before = receivers.read_packages(packages)
    motion_hash = next(d for role, _, d in geometry.policy.tau.ROLES if role == 3)
    if (receivers.normal_rigs(payload, before) != prior[terminal.idle.basis.BINDING]["rigs"] or
            sha256(before[BORGS[2]]["motion_bank"]).hexdigest() != motion_hash):
        raise ValueError("Tau idle requires the same normal rig and original motion bank")
    trace = s.fixture_report(fixture, dol, module, ("--world-tau-idle-pose",), payload)
    poses, factors, controls = read_source(trace, prior, descriptors, operands)
    ret = run([native, packages], capture_output=True, text=True, timeout=30)
    if ret.returncode or ret.stderr or receivers.read_packages(packages) != before:
        raise ValueError("installed idle probe refused or changed its inputs: "+ret.stderr.strip())
    bind, tracks, native_samples = read_native(ret.stdout)
    results = compare(poses, native_samples)
    for control in controls:
        native_raw = native_samples[control["idle_frame"]]
        error = math.dist(values(native_raw), values(control["unity_local_bits"]))
        if error > .00002:
            raise ValueError("unity control did not reproduce the installed raw XYZ sample")
        control["installed_raw_bits"] = native_raw
        control["installed_unity_error"] = f"{error:.9f}"
    blob = s.encode({
        "kind": "gf-retail-tau-idle-pose", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "config_address": f"{CONFIG:08X}", "numerator_bits": operands[4], "denominator_bits": operands[:4],
        "initializer_scale_bits": factors, "idle_slot": SCALE_SLOT, "idle_scale_bits": SCALE,
        "installed_motion_bank_sha256": motion_hash, "installed_bone1_bind_translation_bits": bind,
        "installed_bone1_tracks": tracks, "idle_period": PERIOD, "neutral_visits_including_inlet": VISITS,
        "unity_controls": controls, **results,
        "notes": [
            "The living normal Tau lane selects a per-group initializer scale for logical joint-one XYZ; the installed motion bytes are unchanged.",
            "The two unity controls run to the publisher and pair inlet in discarded copies. They do not authorize a hit or change a root, local rotation, or any other joint's translation.",
            "The curve compares the observed resolved frames, not a native runtime clock. No gameplay, extracted package or retail key is bound.",
        ],
    }, expanded=("unity_controls", "installed_bone1_tracks"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "samples": VISITS, "controls": len(controls), **results}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.output), sort_keys=True))
