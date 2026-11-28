"""Join Remote's two-foot spring and delimit what a Y-only pose can match."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_idle_pose as idle

s, basis, geometry, receivers = idle.s, idle.basis, idle.geometry, idle.receivers
bits, f32, values, rounded = geometry.bits, geometry.f32, geometry.values, geometry.rounded
IDLE = "gg4e08-remote-idle-pose.json"
PRIOR = {**idle.PRIOR, IDLE: "ebc5e23dbd2ec5827225e29b4f8be76ebbe346a712b4828133187e5241c5f512"}
COEFFICIENTS = ("40000000", "3E000000", "40400000", "3E800000")
ARMS = ((16, 19), (19,), (16,), (), (16, 19))


def sources(text, prior, descriptors, image):
    old, spring = idle.split(text, "ground-spring-", 90_000)
    old, trace = idle.split(old, "source-idle-", 80_000)
    original = basis.decode_source(old, prior, descriptors)
    if original != prior[idle.BASIS]["original_paid_initializer"]:
        raise ValueError("ground spring changed the joined paid launch")
    neutral = [trace.take("source-idle-visit", (n, bits(idle.FIRST_CURSOR+n)), 13)
               for n in range(idle.VISITS+1)]
    digest = sha256("\n".join(" ".join(r) for r in neutral).encode("ascii")).hexdigest()
    if digest != prior[IDLE]["neutral_repeat"]["source_pose_observation_sha256"]:
        raise ValueError("ground spring changed the retained neutral visit series")
    paid = [idle.paid(trace, image, launch, source, marker, neutral)
            for launch, source, marker in zip(prior[receivers.GEOMETRY]["launches"], original,
                                              prior[idle.BASIS]["installed_paid_markers"], strict=True)]
    trace.done()
    if (paid != prior[IDLE]["paid_grounded_translation"]
            or any(p["first_world"]["ground_velocity_y_bits"] != neutral[p["press_visit"]-1][3] for p in paid)):
        raise ValueError("ground spring changed the previous single-field causal control")
    return spring, neutral, paid


def spring_cases(probe, paid, geometry_rows):
    visit = paid["press_visit"]
    probe.take("ground-spring-root", (visit, *basis.ROOT))
    adjust = paid["first_world"]["adjust_y_bits"]
    prior = paid["first_world"]["ground_velocity_y_bits"]
    scale, clearance, max_drop = "3F800000", "417DC28F", "42200000"
    probe.take("ground-spring-inlet", (visit, "05", scale, clearance, max_drop, adjust, prior, "10", "13", "FF", "FF"))
    operands, cases = {}, []
    for arm, expected in enumerate(ARMS):
        after, velocity = probe.take("ground-spring-arm", (visit, arm, len(expected)), 2)
        candidates = []
        for index, bone in enumerate(expected):
            row = probe.take("ground-spring-foot", (visit, arm, index, bone), 6)
            _, y, _, floor, argument, target = values(row)
            if (floor != 0 or row[4] != clearance or bits(floor+argument) != row[5]
                    or rounded(rounded(y-argument)-f32(basis.ROOT[1])) > 10
                    or rounded(target-y) < -f32(max_drop)):
                raise ValueError("ground spring foot outside the qualified query/admission bands")
            if arm == 0:
                operands[bone] = row
            elif row != operands[bone]:
                raise ValueError("spring control changed the other foot's first-world input")
            candidates.append(rounded(target-y))
        lift = min(candidates, default=0)
        old_velocity = 0 if arm == 4 else f32(prior)
        # For these supplied words the inner multiply/add is exact in
        # binary64; round it once, at the recovered fmadds boundary.
        expected_velocity = rounded(rounded(3*old_velocity+rounded(lift/f32(scale)))*.25)
        if bits(expected_velocity) != velocity or bits(f32(adjust)+expected_velocity) != after:
            raise ValueError("ground spring binary32 comparison failed")
        cases.append({"included_bones": list(expected), "chosen_lift_bits": bits(lift),
                      "prior_velocity_cleared": arm == 4, "velocity_bits": velocity, "adjusted_y_bits": after})
    grounded = paid["grounded_world"]
    if (cases[0]["velocity_bits"] != grounded["ground_velocity_y_bits"]
            or cases[0]["adjusted_y_bits"] != grounded["adjust_y_bits"]
            or cases[0]["velocity_bits"] != cases[2]["velocity_bits"]
            or len({case["velocity_bits"] for i, case in enumerate(cases) if i != 2}) != 4):
        raise ValueError("ground spring controls no longer isolate both the minimum lift and prior velocity")

    first, final, spring_only = [[probe.take("ground-spring-matrix", (visit, stage, bone), 12) for bone in range(20)]
                                 for stage in (0, 1, 2)]
    changed = [[j for j, (a, b) in enumerate(zip(old, new, strict=True)) if a != b]
               for old, new in zip(first, final, strict=True)]
    if (changed[:14] != [[]]+[[7]]*13 or spring_only[:14] != final[:14]
            or any(row == control for row, control in zip(final[14:], spring_only[14:], strict=True))
            or any(not set(row).intersection({0, 1, 2, 4, 5, 6, 8, 9, 10}) for row in changed[14:])
            or first[1][7] != adjust or final[1][7] != grounded["adjust_y_bits"]
            or any([first[bone][j] for j in (3, 7, 11)] != row[:3] for bone, row in operands.items())):
        raise ValueError("ground spring changed the first/second body-matrix scope")
    projected = []
    for desc, bone, slot in ((4, 15, 17), (5, 18, 16)):
        shape = geometry_rows[slot]
        if (shape["borg"], shape["descriptor"], shape["kind"], shape["matrix_selector"]) != ("gg4e08:0107", desc, 2, bone):
            raise ValueError("unexpected foot-chain receiver descriptor")
        translation_only, live = values(spring_only[bone]), values(final[bone])
        center, extent = values(shape["local_center_bits"]), values(shape["local_extent_bits"])
        ends = [tuple(a+sign*b for a, b in zip(center, extent, strict=True)) for sign in (-1, 1)]
        errors = [math.dist(geometry.transform(translation_only, end), geometry.transform(live, end)) for end in ends]
        if min(errors) <= .001:
            raise ValueError("foot-chain receiver no longer distinguishes translation-only matrices")
        projected.append({"descriptor": desc, "logical_bone": bone,
                          "spring_only_endpoint_errors": [f"{e:.9f}" for e in errors]})
    return {"press_visit": visit, "scale_bits": scale, "foot_clearance_bits": clearance, "down_limit_bits": max_drop,
            "first_world_y_bits": adjust, "prior_velocity_bits": prior,
            "foot_inputs": [{"bone": bone, "first_world_point_bits": row[:3], "floor_y_bits": row[3]}
                            for bone, row in operands.items()],
            "controls": cases, "only_y_changed_bones": list(range(1, 14)),
            "spring_only_matches_final_bones": list(range(14)),
            "basis_changed_bones": list(range(14, 20)), "capsule_projections": projected}


def installed(text, prior, neutral, paid, cases):
    old, probe = basis.split(text, "native-spring-", 24_000)
    markers = receivers.Report(old, 12_000)
    receivers.check_joint_rows(markers, prior[basis.BINDING]["rigs"], "package-receiver")
    markers.take("package-opening-controls", ("seam", "restart", "reentry", "invalid-frame", "stale-view"))
    for p, launch, native in zip(paid, prior[receivers.GEOMETRY]["launches"],
                                 prior[idle.BASIS]["installed_paid_markers"], strict=True):
        aligned = native["arms"][-1]
        markers.take("package-receiver-launch", (p["press_visit"]+1, launch["stock_after_debit"],
                                                   launch["point_slot"], launch["direction_slot"],
                                                   *aligned["point_bits"], *aligned["direction_bits"]))
    markers.done()

    feet_error = []
    for p, case in zip(paid, cases, strict=True):
        row = probe.take("native-spring-feet", (p["installed_corresponding_frame"], *basis.ROOT), 9)
        if row[1] != case["first_world_y_bits"]:
            raise ValueError("installed probe changed the aligned first-world bone-one height")
        for i, foot in enumerate(case["foot_inputs"]):
            feet_error.append(math.dist(values(row[3+3*i:6+3*i]), values(foot["first_world_point_bits"])))

    if max(feet_error) > .0001:
        raise ValueError("installed first-world feet differ from the joined original")
    errors, velocity_errors, projections = [], [], []
    for warm, limit in enumerate((7, len(neutral))):
        for n in range(1, limit+1):
            words = probe.take("native-spring-visit", (warm, n, (n+9) % idle.PERIOD), 4)
            _, velocity, first, applied = values(words)
            if bits(first+velocity) != words[3]:
                raise ValueError("native spring adjustment did not reach shared world composition")
            if warm:
                src = neutral[n-1]
                errors.append(abs(applied-f32(src[2])))
                velocity_errors.append(abs(velocity-f32(src[3])))
            if n in (2, 7):
                fields = probe.take("native-spring-projection", (warm, n), 6)
                p = paid[n == 7]
                marker = prior[idle.BASIS]["installed_paid_markers"][n == 7]["arms"][-1]
                point, direction = basis.pair(fields)
                error = math.dist(point, values(p["live_source_point_bits"]))
                if (fields[:3:2] != marker["point_bits"][::2] or fields[3:] != marker["direction_bits"]
                        or math.dist(direction, values(prior[receivers.GEOMETRY]["launches"][n == 7]["direction_bits"])) > .000001
                        or (warm and error > .0001) or (not warm and not .001 < error < .01)):
                    raise ValueError("installed spring projection lost its cold/warmed separation")
                projections.append({"native_marker_aligned_visit": n, "warmup_periods": warm,
                                    "point_bits": fields[:3], "error_from_live_source_point": f"{error:.9f}"})
    probe.done()
    if max(errors) > .000025 or max(velocity_errors) > .00001:
        raise ValueError("installed warmed-up idle spring exceeded its comparison margin")
    return {"max_first_world_foot_distance": f"{max(feet_error):.9f}", "warmed_pose_samples": len(errors),
            "warmed_exact_bone_one_heights": errors.count(0), "max_warmed_bone_one_y_error": f"{max(errors):.9f}",
            "max_warmed_velocity_error": f"{max(velocity_errors):.9f}", "split_pose_projections": projections}


def export(dol, afs, fixture, module, native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote ground spring output already exists")
    dol, module, native, packages, art = (Path(p).resolve(strict=True) for p in (dol, module, native, packages, art))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    idle.verify_source(image)
    s.link(image, 0x80047000, 0x8003D6E4)
    if image.read(0x804370A4, 16, "data").hex().upper() != "".join(COEFFICIENTS):
        raise ValueError("Remote ground spring static operands changed")
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    before = receivers.read_packages(packages)
    if receivers.normal_rigs(payload, before) != prior[basis.BINDING]["rigs"]:
        raise ValueError("Remote ground spring needs the exact installed inputs")
    spring, neutral, paid = sources(s.fixture_report(fixture, dol, module, ("--world-remote-ground-spring",), payload),
                                    prior, descriptors, image)
    cases = [spring_cases(spring, p, descriptors) for p in paid]
    spring.done()
    proc = run([native, "--installed-ground-spring", packages, art], capture_output=True, text=True, timeout=45)
    if proc.returncode or proc.stderr or receivers.read_packages(packages) != before:
        raise ValueError("Remote ground probe refused or changed an input: " + proc.stderr.strip())
    compared = installed(proc.stdout, prior, neutral, paid, cases)
    blob = s.encode({
        "kind": "gf-retail-remote-ground-spring", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "mode_zero_coefficients_bits": dict(zip(("query_band_scale", "rejected_drop_factor", "inertia", "gain"),
                                                 COEFFICIENTS, strict=True)),
        "source_cases": cases, "installed_projection": compared,
        "notes": [
            "The original paid layout and unedited first/second-world outputs are still joined to the paid initializer. Foot-mask and velocity changes run only in discarded forks.",
            "The installed probe uses the shared pose and scalar kernels with supplied flat-floor operands; its prior is zero before either cold or warm sampling. Its projections are not paid runtime outputs.",
            "The two tested launch heights are reproduced closely after one warmup loop. Neither the original startup velocity nor the general ground/IK rule is bound to native packages.",
            "Capsule endpoint errors use the retained descriptors at the original paid pose inlets. They are projections, not observed pair admission or terminal-area hits.",
        ],
    }, expanded=("source_cases",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "paid_visits": len(cases), "spring_controls": len(cases)*len(ARMS),
            "warmed_pose_samples": compared["warmed_pose_samples"]}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "art", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.art,
                            args.output), sort_keys=True))
