"""Separate original terminal pose inputs, current receiver transforms and overlap."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_idle_pose as idle

s, geometry, receivers = idle.s, idle.geometry, idle.receivers
PRIOR = idle.basis.PRIOR
VISITS = (2, 3, 8, 19)
MODELS = ("000A", "0107", "0807")
values, f32 = geometry.values, geometry.f32
ZERO, ONE = "00000000", "3F800000"


def translation(matrix):
    return [matrix[i] for i in (3, 7, 11)]


def original(text, prior, descriptors):
    if not text.isascii() or len(text) > 90_000:
        raise ValueError("terminal source report extent")
    old, extra = [], []
    for row in text.splitlines():
        (extra if row.startswith("terminal-pose-") else old).append(row)
    rows = receivers.Report("\n".join(extra), 50_000)
    observed = geometry.decode("\n".join(old), prior, descriptors)
    if any(v != prior[receivers.GEOMETRY][k] for k, v in observed.items()):
        raise ValueError("terminal pose observation changed the retained geometry")
    home = {int(a[1]): a[-3:] for line in old if (a := line.split())[0] == "remote-area-body:"}
    if sorted(home) != [0, 1, 2]:
        raise ValueError("missing terminal opening roots")
    published = {(int(a[1]), int(a[2])): a[12:] for line in old
                 if (a := line.split())[0] == "remote-geometry-body:"}
    last, inputs, actors, collider_trials = {}, [], {}, []
    for visit in VISITS:
        for seat in range(3):
            state = rows.take("terminal-pose-owner", (visit, seat, MODELS[seat]), 22)
            hp = int(state[0])
            pos, scale, angles = state[1:4], state[4:7], state[7:10]
            spin, token, mode, spin_control, upper, lower, ground_mode, control = state[10:18]
            offset, raw, adjust_y, velocity_y = state[18:]
            values(pos+scale+[offset, raw, adjust_y, velocity_y])
            if spin != "0000" or mode != "00" or spin_control != "00" or scale != [ONE]*3 or control != "05":
                raise ValueError("terminal pose actor left ordinary unit-scale source basis")
            roots = rows.take("terminal-pose-roots", (visit, seat), 36)
            logical, actor114, special = (roots[i:i+12] for i in (0, 12, 24))
            values(roots)
            if (logical != actor114 or translation(logical) != pos or special[:7]+special[8:] != logical[:7]+logical[8:]
                    or special[7] != geometry.bits(f32(pos[1])+f32(offset))):
                raise ValueError("terminal collider root is not the explicitly composed actor base plus Y")
            lanes = [rows.take("terminal-pose-lane", (visit, seat, i), 8) for i in range(4)]
            if lanes[0][:7] != lanes[1][:7] or any(any(x != ZERO for x in lane[:7]) for lane in lanes[2:]):
                raise ValueError("terminal pose lost its two identical or inactive observed lanes")
            local = [rows.take("terminal-pose-local", (visit, seat, bone), 10) for bone in range(1, 20)]
            if any(values(row)[7:] != (1., 1., 1.) for row in local):
                raise ValueError("terminal source local scales left the unit comparison")
            live = lanes[0][0] != ZERO
            if live:
                if token != "0000" or ground_mode != "00" or lanes[0][4] != raw:
                    raise ValueError("live terminal pose left the ordinary active idle inlet")
                frame, prev = values([lanes[0][3], lanes[0][5]])
                if any(not 0 <= k <= 599 or k != int(k) for k in (frame, prev)):
                    raise ValueError("active terminal idle sample outside the installed integer span")
                last[seat] = int(frame), int(prev), local
            else:
                if (token != "0003" or ground_mode != "03" or [upper, lower] != ["00", "3E"]
                        or lanes[0][2:6] != [ZERO]*4 or seat not in last or last[seat][2] != local):
                    raise ValueError("terminal post-hit pose did not retain the observed local data")
            resolved, previous, _ = last[seat]
            actors[visit, seat] = {
                "seat": seat, "hp": hp, "root_bits": pos, "yaw_bits": angles[1], "prior_hit_token": int(token, 16),
                "raw_pose_cursor_1cdc_bits": raw, "idle_frame_active_or_retained": resolved, "idle_lanes_live": live,
                "previous_idle_sample_control": previous,
                "displacement_from_open_units": f"{math.dist(values(pos), values(home[seat])):.9f}",
                "ground_mode": int(ground_mode, 16), "bone_one_adjustment_y_bits": adjust_y,
                "ground_velocity_y_bits": velocity_y, "collider_y_offset_bits": offset,
                "local_pose_sha256": sha256("\n".join(" ".join(row) for row in local).encode("ascii")).hexdigest(),
                "logical": logical, "special": special,
            }
            inputs.append([str(resolved), str(previous), *pos, *scale, *(a.rjust(8, "0") for a in angles), offset, adjust_y,
                           *(v for row in local for v in row)])
        tau = actors[visit, 2]
        original_point = published[visit, 19][12:15]
        if published[visit, 19][:12] != tau["special"]:
            raise ValueError("special root not tied to the actual published descriptor")
        control_points = []
        for arm in (0, 1):
            result = rows.take("terminal-pose-root-control", (visit, arm), 4)
            expected_y = geometry.bits(f32(tau["root_bits"][1])+geometry.rounded(f32(tau["collider_y_offset_bits"])+16*arm))
            if (result[0] != expected_y or result[1] != original_point[0] or result[3] != original_point[2]
                    or abs(f32(result[2])-f32(original_point[1])-16*arm) > .0001):
                raise ValueError("special root operand did not relocate the published shape")
            control_points.append(result[1:])
        collider_trials.append({"visit_from_x": visit, "ordinary_centre_unchanged": True,
                                "actual_centre_bits": control_points[0], "offset_plus_16_centre_bits": control_points[1]})
    rows.done()
    return published, actors, collider_trials, inputs, home


def measure(desc, matrix, publication, area):
    centre = values(desc["local_center_bits"])
    capsule = desc["kind"] == 2
    projected = geometry.transform(matrix, centre)
    errors = [math.dist(projected, values(publication[12:15]))]
    area_centre = values(area["centre_bits"])
    reach = f32(desc["local_radius_bits"])+f32(area["radius_bits"])
    if capsule:
        extent = values(desc["local_extent_bits"])
        ends = [geometry.transform(matrix, tuple(x+sign*y for x, y in zip(centre, extent, strict=True))) for sign in (-1, 1)]
        errors.extend(math.dist(end, values(publication[20+3*i:23+3*i])) for i, end in enumerate(ends))
        distance = geometry.segment_distance(area_centre, ends)
    else:
        distance = math.dist(projected, area_centre)
    return max(errors), distance < reach if capsule else distance <= reach


def compare(text, published, actors, descriptors, areas, home):
    rows = receivers.Report(text, 120_000)
    matches, summary = [], []
    for area in areas:
        visit = area["visit_from_x"]
        masks = [0]*5
        for seat in range(3):
            actor = actors[visit, seat]
            local_error, old_error = [rows.take("terminal-native-local", (visit, seat, actor[key]), 4)
                                      for key in ("idle_frame_active_or_retained", "previous_idle_sample_control")]
            frame_root = rows.take("terminal-native-root", (visit, seat, 0, 128), 12)
            matrix = [[rows.take("terminal-native-matrix", (visit, seat, arm, bone), 12) for bone in range(20)]
                      for arm in range(3)]
            root_error = max(abs(a-b) for a, b in zip(values(actor["logical"]), values(matrix[0][0]), strict=True))
            collider_error = max(abs(a-b) for a, b in zip(values(actor["special"]), values(frame_root), strict=True))
            if max(root_error, collider_error) > .000001:
                raise ValueError("supplied terminal actor/collider root basis mismatch")
            errors = [0.]*3
            worst = [None]*3
            for n, d in enumerate(descriptors):
                if d["seat"] != seat:
                    continue
                src = published[visit, n]
                if measure(d, values(src[:12]), src, area)[1]:
                    masks[0] |= 1<<n
                at_open = list(values(src[:12]))
                for axis, (x, y) in enumerate(zip(values(home[seat]), values(actor["root_bits"]), strict=True)):
                    at_open[4*axis+3] += x-y
                if measure(d, at_open, src, area)[1]:
                    masks[4] |= 1<<n
                for arm in range(3):
                    selector = d["matrix_selector"]
                    sample = frame_root if selector == 128 else matrix[arm][selector]
                    err, overlaps = measure(d, values(sample), src, area)
                    if err > errors[arm]:
                        errors[arm], worst[arm] = err, d["descriptor"]
                    if overlaps:
                        masks[arm+1] |= 1<<n
            q, t = values(local_error[:2])
            if q > .000001 or f32(old_error[0]) < .0001:
                raise ValueError("terminal local comparison no longer distinguishes current and previous idle samples")
            matches.append({
                "visit_from_x": visit, **{k: v for k, v in actor.items() if k not in ("logical", "special")},
                "installed_local_quaternion_max_error": f"{q:.9f}", "installed_local_translation_max_error": f"{t:.9f}",
                "installed_local_translation_error_axis": list(map(int, local_error[2:])),
                "previous_sample_quaternion_max_error": f"{f32(old_error[0]):.9f}",
                "actor_root_max_error": f"{root_error:.9f}", "collider_root_max_error": f"{collider_error:.9f}",
                "receiver_max_error": [f"{e:.9f}" for e in errors], "worst_receiver_descriptor": worst,
            })
        if f"{masks[0]:05X}" != area["geometric_narrow_mask"]:
            raise ValueError("source projected overlap no longer agrees independently of the broad gate")
        summary.append({"visit_from_x": visit, "area_token": area["area_token"],
                        "masks": [f"{m:05X}" for m in masks]})
    rows.done()
    return matches, summary


def export(dol, afs, fixture, module, native, packages, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote terminal pose output already exists")
    dol, module, native, packages = (Path(p).resolve(strict=True) for p in (dol, module, native, packages))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    idle.verify_source(image)
    s.link(image, 0x80046CA4, 0x8020AF28)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    before = receivers.read_packages(packages)
    if receivers.normal_rigs(payload, before) != prior[idle.basis.BINDING]["rigs"]:
        raise ValueError("terminal pose requires the exact normal installed inputs")
    joined = s.fixture_report(fixture, dol, module, ("--world-remote-terminal-pose",), payload)
    published, actors, collider_trials, inputs, home = original(joined, prior, descriptors)
    payload = "\n".join(" ".join(row) for row in inputs)+"\n"
    probe = run([native, packages], input=payload, capture_output=True, text=True, timeout=45)
    if probe.returncode or probe.stderr or receivers.read_packages(packages) != before:
        raise ValueError("terminal native pose probe refused or changed an input: "+probe.stderr.strip())
    matches, masks = compare(probe.stdout, published, actors, descriptors, prior[receivers.GEOMETRY]["area_samples"], home)
    blob = s.encode({
        "kind": "gf-retail-remote-terminal-pose", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "poses": matches, "tau_root_controls": collider_trials,
        "receiver_error_order": ["installed-local", "installed-local-plus-source-y", "source-local-plus-source-y"],
        "projected_narrow_mask_order": ["source-published", "installed-local", "installed-local-plus-source-y",
                                        "source-local-plus-source-y", "source-published-with-opening-roots"],
        "projected_narrow_masks": masks,
        "notes": [
            "A retained local quaternion/translation/scale is not a held receiver world pose. The original current actor roots and heading still compose it.",
            "The installed and exact-local projection arms borrow the original current root and heading. The two source-Y arms also borrow the observed per-pose adjustment; none runs the original action or hit motion in the native world.",
            "The opening-roots arm translates each published matrix without changing its basis, shape or area centre. It is only a geometry counterfactual, not pair admission.",
            "Tau's selector 0x80 uses the actor basis plus the independently written world-Y term. The unedited offset is zero at these inlets; changing the source operand moves only that receiver.",
        ],
    }, expanded=("poses", "tau_root_controls", "projected_narrow_masks"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "actor_poses": len(matches), "root_controls": len(collider_trials)*2}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.output),
                     sort_keys=True))
