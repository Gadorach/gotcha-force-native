"""Join the current terminal receivers to the original pose-publisher stages."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_remote_leg_pose as legs
from tools.analyze import retail_remote_terminal_pose as terminal

s, geometry, receivers = terminal.s, terminal.geometry, terminal.receivers
TERMINAL = "gg4e08-remote-terminal-pose.json"
PRIOR = {**terminal.PRIOR, TERMINAL: "8b8ae872ec01cbcd7dfa1d0439bda95fb94336436b9c2da3347be70051d7f073"}
TEXT = (
    (0x800465FC, 344, "aee414310d9f27d2d8c9b7d6ea20a2267d52a75b2e7ea967d598961858c9289b"),
    (0x80046754, 428, "5facbea1182eb932bac72bf67ca3e26f184dfa30c2964a294f500a52a609e854"),
    (0x80046E7C, 692, "d788023bf1deef25280a4ad5ad84b7c7e7b8acae958b04175cc1df9369a23f4e"),
    (0x80047904, 380, "ff2603e09a2b623f5b50df9dc9ef6ebd505cb187089ac3c10838f1c418ca13a3"),
)
ZERO, ONE = terminal.ZERO, terminal.ONE
values, f32, bits, rounded = geometry.values, geometry.f32, geometry.bits, geometry.rounded


def verify_source(image):
    legs.verify_source(image)
    s.verify_text(image, TEXT)
    for site, entry in ((0x80054160, 0x800465FC), (0x8004661C, 0x80046754),
                        (0x80046628, 0x80046BD0), (0x8004663C, 0x80046E7C),
                        (0x80046648, 0x80046BD0), (0x80046668, 0x80047904)):
        s.link(image, site, entry)


def validate_angles(words):
    if any(not re.fullmatch(r"[0-9A-F]{4}", v) for v in words):
        raise ValueError("terminal source signed angle words")
    return words


def read_pose(report, visit, seat, actor, base):
    inlet = report.take("terminal-stage-inlet", (visit, seat, 1, "80054164", actor["ground_mode"], "00"), 9)
    flags, look = inlet[:2]
    retained, prior, scale, clearance, drop = inlet[2:5], *inlet[5:]
    values(inlet[2:])
    lifted = actor["ground_mode"] == 0
    if (flags, look, retained, scale) != ("00000000" if lifted else "03000040", "1", [ZERO]*3, ONE):
        raise ValueError("terminal publisher left the observed ordinary unit-scale pose")
    first = report.take("terminal-stage-adjust", (visit, seat, 0), 4)
    local_xyz = base[17:20]  # first non-root joint's XYZ after four quaternion words
    if first[:3] != [bits(a+b) for a, b in zip(values(local_xyz), values(retained), strict=True)] or first[3] != prior:
        raise ValueError("first-world translation differs from the staged source input")
    matrices = {0: [report.take("terminal-stage-matrix", (visit, seat, 0, bone), 12) for bone in range(20)]}
    after = report.take("terminal-stage-adjust", (visit, seat, 1), 4)
    angles = validate_angles(report.take("terminal-stage-angles", (visit, seat), 3))
    extra = [validate_angles(report.take("terminal-stage-extra", (visit, seat, bone), 3)) for bone in range(20)]
    if angles != ["0000"]*3 or any(x != ["0000"]*3 for bone, x in enumerate(extra) if bone != 12):
        raise ValueError("unqualified terminal angle lane")
    count = 2 if lifted else 0
    report.take("terminal-stage-records", (visit, seat, count, count))
    targets = []
    for i in range(count):
        x = report.take("terminal-stage-chain", (visit, seat, i), 7)
        bone = 16+3*i
        pos = terminal.translation(matrices[0][bone])
        if x != [pos[0], clearance, pos[2], f"{bone:02X}", "FE", "03", "01"]:
            raise ValueError("terminal leg target left the observed flat first-world feet")
        targets.append(x[:3])
    for i in range(count):
        report.take("terminal-stage-foot", (visit, seat, i, f"{16+3*i:02X}", "02", "03"))
    if lifted:
        lift = min(rounded(f32(clearance)-f32(matrices[0][i][7])) for i in (16, 19))
        if lift < -f32(drop):
            raise ValueError("terminal source reached an unqualified rejected drop")
        velocity = rounded(.25*rounded(3*f32(prior)+lift))
    else:
        velocity = rounded(f32(prior)*f32("3F4CCCCD"))
    if (bits(velocity), bits(f32(first[1])+velocity)) != (after[3], after[1]) or after[::2] != first[::2] or (
            after[1], after[3]) != (actor["bone_one_adjustment_y_bits"], actor["ground_velocity_y_bits"]):
        raise ValueError("terminal ground step changed its spring or damping join")
    for arm in (1, 4, 2):
        matrices[arm] = [report.take("terminal-stage-matrix", (visit, seat, arm, bone), 12) for bone in range(20)]
    joints = validate_angles(report.take("terminal-stage-joint12", (visit, seat), 9))
    if joints[:3] != extra[12] or joints[3:6] != extra[12]:
        raise ValueError("joint 12 must already be present at publisher entry before either world pass")
    matrices[3] = [report.take("terminal-stage-matrix", (visit, seat, 3, bone), 12) for bone in range(20)]
    chain_bones = [i for i in range(20) if matrices[1][i] != matrices[2][i]]
    angular_bones = [i for i in range(20) if matrices[4][i] != matrices[2][i]]
    if (chain_bones != (list(range(14, 20)) if lifted else []) or matrices[3] != matrices[2] or
            angular_bones != ([12] if extra[12] != ["0000"]*3 else [])):
        raise ValueError("terminal pose controls no longer isolate their selected stages")
    norms = [report.take("terminal-stage-normal", (visit, seat, i), 3) for i in range(count)]
    if any(n != [ZERO, ONE, ZERO] for n in norms):
        raise ValueError("terminal foot normal left the loaded flat floor")
    packet = [*base, *first[:3], *after[:3], *(a.rjust(8, "0") for a in angles),
              *(a.rjust(8, "0") for row in extra for a in row), str(count)]
    for i, (target, normal) in enumerate(zip(targets, norms, strict=True)):
        packet.extend((str(16+3*i), "-2", "3", "1", "2", "3", *target, *normal))
    metadata = {"visit_from_x": visit, "seat": seat, "mode": actor["ground_mode"],
                "first_translation_bits": first[:3], "second_translation_bits": after[:3], "velocity_bits": after[3],
                "foot_records": count, "chain_bones": chain_bones,
                "joint12_at_inlet": joints[:3], "joint12_after_look": joints[6:],
                "look_matrix_changed": False, "bone12_clear_changed_bones": angular_bones}
    return metadata, matrices, packet


def decode(text, prior, descriptors):
    if not text.isascii() or len(text) > 300_000:
        raise ValueError("terminal staged report extent")
    original, extra = [], []
    for row in text.splitlines():
        (extra if row.startswith("terminal-stage-") else original).append(row)
    published, actors, controls, base, _ = terminal.original("\n".join(original), prior, descriptors)
    prior_poses = prior[TERMINAL]["poses"]
    if controls != prior[TERMINAL]["tau_root_controls"]:
        raise ValueError("terminal stages changed the prior collider controls")
    report = receivers.Report("\n".join(extra), 220_000)
    cases, matrices, packet = [], {}, []
    for i, ((visit, seat), actor) in enumerate(actors.items()):
        old = prior_poses[i]
        if (old["visit_from_x"] != visit or any(v != old[k] for k, v in actor.items() if k not in ("logical", "special"))):
            raise ValueError("terminal stages changed the retained actor sample")
        summary, world, words = read_pose(report, visit, seat, actor, base[i])
        for ordinal, desc in enumerate(descriptors):
            if desc["seat"] != seat:
                continue
            selector = desc["matrix_selector"]
            final = actor["special"] if selector == 128 else world[3][selector]
            if final != published[visit, ordinal][:12]:
                raise ValueError("final publisher matrix did not reach the body receiver at the pair inlet")
        cases.append(summary)
        matrices[visit, seat] = world
        packet.append(words)
    report.done()
    return published, actors, cases, matrices, packet


def matrix_delta(a, b):
    x, y = values(a), values(b)
    return (max(abs(x[i]-y[i]) for i in range(12) if i%4 != 3),
            math.dist(x[3::4], y[3::4]))


def compare(text, published, actors, cases, matrices, descriptors, areas):
    rows = receivers.Report(text, 110_000)
    masks = {}
    for case in cases:
        visit, seat = case["visit_from_x"], case["seat"]
        source, actor = matrices[visit, seat], actors[visit, seat]
        area = areas[visit]
        body_matrices = [[rows.take("terminal-native-stage", (visit, seat, arm, bone), 12) for bone in range(20)]
                         for arm in range(3)]
        native_collider = rows.take("terminal-native-stage-root", (visit, seat, 2, 128), 12)
        errors = [matrix_delta(a, b) for arm in (0, 1, 2)
                  for a, b in zip(body_matrices[arm], source[arm], strict=True)]
        errors.append(matrix_delta(native_collider, actor["special"]))
        basis, translation = (max(row[i] for row in errors) for i in (0, 1))
        maximum, clear_delta = 0., 0.
        mask = masks.setdefault(visit, [0]*4)
        for i, desc in enumerate(descriptors):
            if desc["seat"] != seat:
                continue
            ref = published[visit, i]
            selector = desc["matrix_selector"]
            versions = [source[3], source[1], source[4], body_matrices[2]]
            for arm, choices in enumerate(versions):
                matrix = choices[selector] if selector != 128 else native_collider if arm == 3 else actor["special"]
                error, overlap = terminal.measure(desc, values(matrix), ref, area)
                if overlap:
                    mask[arm] |= 1<<i
                if arm == 2:
                    clear_delta = max(clear_delta, error)
                if arm == 3:
                    maximum = max(maximum, error)
        case.update({"native_basis_error": f"{basis:.9f}", "native_translation_error": f"{translation:.9f}",
                     "native_receiver_error": f"{maximum:.9f}", "clear_joint12_receiver_delta": f"{clear_delta:.9f}"})
        if basis > .000005 or translation > .0002 or maximum > .0002:
            raise ValueError(f"terminal numeric stages left the supplied match at {visit}/{seat}: {basis}, {translation}, {maximum}")
    rows.done()
    joined = []
    for visit, mask in masks.items():
        if f"{mask[0]:05X}" != areas[visit]["geometric_narrow_mask"] or mask[3] != mask[0]:
            raise ValueError("terminal stage projection disagrees with the retained narrow geometry")
        joined.append({"visit_from_x": visit, "masks": [f"{m:05X}" for m in mask]})
    return joined


def export(dol, afs, fixture, module, native, packages, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote pose stages output already exists")
    dol, module, native, packages = (Path(p).resolve(strict=True) for p in (dol, module, native, packages))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    before = receivers.read_packages(packages)
    if receivers.normal_rigs(payload, before) != prior[terminal.idle.basis.BINDING]["rigs"]:
        raise ValueError("stage probe requires the exact normal installed rigs")
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-pose-stages",), payload)
    published, actors, cases, matrices, packet = decode(trace, prior, descriptors)
    text = "\n".join(" ".join(row) for row in packet)+"\n"
    ret = run([native, packages, "--stages"], input=text, capture_output=True, text=True, timeout=45)
    if ret.returncode or ret.stderr or receivers.read_packages(packages) != before:
        raise ValueError("terminal stage probe refused or changed its inputs: "+ret.stderr.strip())
    areas = {row["visit_from_x"]: row for row in prior[receivers.GEOMETRY]["area_samples"]}
    masks = compare(ret.stdout, published, actors, cases, matrices, descriptors, areas)
    blob = s.encode({
        "kind": "gf-retail-remote-pose-stages", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "poses": cases, "projected_masks": masks,
        "mask_order": ["retained", "without-ground-records", "without-joint12-extra", "native-supplied"],
        "notes": [
            "Staged source and full publisher match all 20 ordinary matrices at each pair inlet. The retained receiver pointers select those matrices or the separately joined collider root.",
            "The native comparison uses exact source locals, translation operands, extra angles and selected foot records, but no source world matrices. It does not authorize a live pose, movement or hit.",
            "The isolated joint-12 control changes a current matrix independently of the look tail and contact records.",
        ],
    }, expanded=("poses", "projected_masks"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "publisher_inlets": len(cases),
            "receiver_publications": len(descriptors)*len(areas)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.output), sort_keys=True))
