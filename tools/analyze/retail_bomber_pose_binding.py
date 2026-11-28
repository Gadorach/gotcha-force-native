"""Join original Bomber placement matrix slots to validated package bones."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
from subprocess import run

from tools.analyze import retail_bomber_b_context as context
from tools.analyze import retail_world_b_placement as placement
from tools.analyze.retail_basic_shot_test import whole_body_pose
from tools.extract.retail_borg_roster import logical_joints, word, wrapper_model


s = context.s
PRIOR = "gg4e08-bomber-b-context.json"
PRIOR_SHA256 = "4cdb7c7332477427c3a47e937587c18581fca83731d6e3783c31f0880ea1c90c"
TEXT = (
    (0x80006F98, 28, "f60303935eb09bd98a7dc923acee50f14334cc5f73b27ced28c6d436dd00eda1"),
    (0x80006FB4, 124, "e307fd696e8a8bd309200cf2acd71ced60a4bee61433b45373034f58fc96096e"),
    (0x80041678, 88, "97d3e895dff642dc6394f14b722393d8a6089458044e9a59cf586c7933c437f4"),
    (0x8005380C, 284, "0581d5c5455483e6a83cc578da47715685be52f9ae02743aa5d8e710880953e8"),
    (0x80056AA8, 568, "5520ebdeeed6ae803da170eb20ac516ac25c2faa63f05b3c32d64de485648c75"),
    (0x80067E18, 316, "90b2746bd3cad6713e374b48f444e3e03978dcb70f41c3b7d538271ba81f467b"),
)
MODELS = (placement.TIME, placement.REMOTE)
FOCAL = (1, 4, 8)


def verify_source(image):
    context.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x800416BC, 0x80006C88), (0x80006FF8, 0x8024F834),
                         (0x80053848, 0x80067E18), (0x80053868, 0x80067E18),
                         (0x80056B9C, 0x80006F98), (0x80056C20, 0x8020AF28), (0x80056CA4, 0x800097B4)):
        s.link(image, site, target)


def binding_rows(prefix, body):
    joints = logical_joints(prefix, body)
    if len(joints) != 20:
        raise ValueError("Bomber normal record-zero joint extent changed")
    order = prefix[word(prefix, 8):][:len(joints)]
    return joints, [{
        "source_matrix_slot": i, "package_logical_bone": i, "descriptor_preorder_ordinal": order.index(i),
        "record_zero_descriptor_offset": f"{joints[i]['descriptor_offset']:08X}",
        "child_next_parent": list(joints[i]["child_next_parent"]),
    } for i in FOCAL]


def joint_fields(row):
    return (row["package_logical_bone"], row["descriptor_preorder_ordinal"], row["record_zero_descriptor_offset"],
            *row["child_next_parent"])


def decode(report, model, root, binding, known_layouts):
    context_lines, pose_lines = [], []
    for line in report.splitlines():
        if line.startswith("b-context-"):
            context_lines.append(line)
        elif line.startswith("b-pose-"):
            pose_lines.append(line)
        else:
            raise ValueError("unexpected Bomber bind report row")
    if context.decode("\n".join(context_lines), model) != known_layouts:
        raise ValueError("Bomber bind did not use the already verified context")
    cases = [(near, layout, ctl, case) for near, layout in enumerate(known_layouts)
             for ctl, case in enumerate(layout["cases"]) if case["origin"]]
    stream = placement.dual.scene.Report("\n".join(pose_lines), 4*len(cases))
    model_hex = f"{model:04X}"
    result = []
    for near, layout, ctl, case in cases:
        point = case["origin"]["owner_pose_matrix_slot"]
        stream.take("b-pose-map", (model_hex, near, ctl, point, root, 20, 20, 3))
        for row in binding:
            stream.take("b-pose-joint", (model_hex, near, ctl, *joint_fields(row)))
        result.append({
            "case": case["case"], "planar_separation": layout["declared_start_planar_separation"],
            "pose": case["factory_request"]["pose"], "point_slot": point,
            "direction_slot": case["origin"]["direction_basis_matrix_slot"],
            "record_zero_matrices_copied": 20, "tagged_slots": list(FOCAL), "other_matrices_changed_by_tags": False,
        })
    return result


def package_roles(packages, model):
    folder = packages / f"gg4e08-{model:04x}" / "visual"
    return {role: s.read_bounded(folder / name, limit) for role, name, limit in (
        ("rig_prefix", "body.prefix", 64 << 10), ("model", "body.hsd", 256 << 10),
        ("pose_profile", "body.pose", 4096),
    )}


def export(dol, afs, fixture, module, native, packages, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Bomber pose bind output already exists")
    dol, native, packages = (Path(p).resolve(strict=True) for p in (dol, native, packages))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    previous = s.read_metadata(s.MAPS / PRIOR, PRIOR_SHA256)
    if previous["kind"] != "gf-retail-bomber-b-context":
        raise ValueError("Bomber pose bind prerequisite receipt changed kind")
    verified_cases = {w["borg"]: w["layouts"] for w in previous["witnesses"]}
    inputs = placement.payloads(afs)
    package_bytes = {model: package_roles(packages, model) for model, *_ in MODELS}
    portable = run([native, "--installed", packages], check=True, capture_output=True, text=True, timeout=45)
    if portable.stderr or any(package_roles(packages, model) != snapshot for model, snapshot in package_bytes.items()):
        raise ValueError("Bomber package bind warning or input changed across the native check")
    portable_rows = placement.dual.scene.Report(portable.stdout, 8)
    witnesses = []
    for model, member, digest, roles in MODELS:
        model_hex = f"{model:04X}"
        borg = f"gg4e08:{model:04x}"
        # The qualified loaded replay payload ends in this normal actor's role 4.
        role, size, checksum = roles[-1]
        wrapper = inputs[model][-size:]
        if role != 4 or sha256(wrapper).hexdigest() != checksum:
            raise ValueError("Bomber source view role changed")
        prefix, body = wrapper_model(wrapper)
        joints, bindings = binding_rows(prefix, body)
        root = f"{joints[0]['descriptor_offset']:08X}"
        expected = {"rig_prefix": prefix, "model": body, "pose_profile": whole_body_pose(joints)}
        if package_bytes[model] != expected:
            raise ValueError(f"installed {borg} is not the exact converted normal body and pose profile")
        portable_rows.take("package-pose-map", (model_hex, root, 20))
        for row in bindings:
            portable_rows.take("package-pose-joint", (model_hex, *joint_fields(row)))
        name = placement.SCOPE[model][0]
        report = s.fixture_report(fixture, dol, module, (f"--world-{name}-b-bones",), inputs[model])
        witnesses.append({
            "borg": borg, "variant": "normal", "afs_member": member, "member_sha256": digest,
            "record_zero_root_offset": root, "joint_count": 20, "bindings": bindings,
            "installed_role_sha256": {role: sha256(data).hexdigest() for role, data in expected.items()},
            "original_publication_cases": decode(report, model, root, bindings, verified_cases[borg]),
        })
    raw = s.encode({
        "kind": "gf-retail-bomber-pose-binding", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipt": {PRIOR: PRIOR_SHA256}, "witnesses": witnesses,
        "portable_refusals": ["foreign pose profile with same slot count", "swapped wrapper traversal order"],
        "notes": [
            "At the actual paid initializer inlet, the original record-zero descriptor and live JObj trees agree with the actor's wrapper order, logical links and view-owner table.",
            "A fork of each origin case runs the original body publisher to its queue call. A separate fork tags translations at slots 1, 4 and 8 and checks that only their matched JObjs change.",
            "The native check admits exact converted normal assets and uses the shared rig, pose and Borg loaders. Authored native pose sampling is not compared to the original animation phase or launched carrier.",
            "This maps slot identities only. No launch binding, source pose parity, draw queue execution or hardware is qualified.",
        ],
    }, expanded=("witnesses",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "models": 2, "publication_cases": 7}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.output),
                     sort_keys=True))
