"""Join Remote-area receiver descriptors to exact installed normal rig identities."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
from subprocess import run

from tools.analyze import retail_bomber_pose_binding as binding
from tools.analyze import retail_remote_area_geometry as geometry
from tools.extract.retail_borg_roster import logical_joints, word, wrapper_model


s = geometry.s
GEOMETRY = "gg4e08-remote-area-geometry.json"
PRIOR = {**geometry.PRIOR, GEOMETRY: "d9cf3ce1f4c374ed962aa6143d4ad4b9b22fcb5c49dd6590aa0c12f9722470f5"}
MASKS = (
    (2, "FFFFF", "31B85", "01000", "00B85"),
    (3, "C01FF", "7FB85", "40000", "00185"),
    (8, "001FF", "F7BC7", "00002", "00001"),
    (19, "FFFFF", "30B85", "00000", "30B85"),
)
ROOT = ("43B40000", "42700000", "433E0000")


class Report:
    def __init__(self, text, limit):
        if not text.isascii() or len(text) > limit:
            raise ValueError("Remote receiver report extent")
        self.rows = text.splitlines()
        self.pos = 0

    def take(self, tag, fields, extra=0):
        expected = [f"{tag}:", *map(str, fields)]
        if self.pos >= len(self.rows):
            raise ValueError("missing Remote receiver observation")
        row = self.rows[self.pos].split()
        self.pos += 1
        if row[:len(expected)] != expected or len(row) != len(expected)+extra:
            raise ValueError(f"Remote receiver {tag} changed at row {self.pos}")
        return row[len(expected):]

    def done(self):
        if self.pos != len(self.rows):
            raise ValueError("extra Remote receiver observations")


def read_packages(root):
    packages = {}
    for borg in geometry.BORGS:
        model = int(borg[-4:], 16)
        folder = root / f"gg4e08-{model:04x}"
        packages[borg] = {
            **binding.package_roles(root, model),
            "motion_bank": s.read_bounded(folder / "visual/body.motions", 4 << 20),
            "manifest": s.read_bounded(folder / "borg.manifest", 16 << 10),
            "gameplay": s.read_bounded(folder / "gameplay.txt", 64 << 10),
        }
        manifest = packages[borg]["manifest"].splitlines()
        if b"animations=visual/body.motions" not in manifest or b"gameplay=gameplay.txt" not in manifest:
            raise ValueError("Remote receiver observation needs the declared installed motion/profile roles")
    return packages


def normal_rigs(payload, packages):
    policy = geometry.policy
    sources = (policy.command.placement.dual.MODELS[0][3], policy.command.placement.REMOTE[3], policy.tau.ROLES)
    out, offset = [], 0
    for seat, (borg, roles) in enumerate(zip(geometry.BORGS, sources, strict=True)):
        if seat == 2:
            offset = len(payload)-sum(size for _, size, _ in roles)
        for role, size, digest in roles:
            if role == 4:
                wrapper = payload[offset:offset+size]
                if sha256(wrapper).hexdigest() != digest:
                    raise ValueError("Remote receiver normal wrapper identity changed")
            offset += size
        prefix, body = wrapper_model(wrapper)
        joints = logical_joints(prefix, body)
        if len(joints) != 20:
            raise ValueError("Remote receiver normal rig extent changed")
        authored = {"rig_prefix": prefix, "model": body, "pose_profile": binding.whole_body_pose(joints)}
        for role, expected in authored.items():
            if packages[borg][role] != expected:
                raise ValueError("Remote receiver package uses a foreign normal rig or binding")
        order = prefix[word(prefix, 8):][:len(joints)]
        out.append({
            "borg": borg, "root_offset": f"{joints[0]['descriptor_offset']:08X}",
            "installed_role_sha256": {role: sha256(data).hexdigest() for role, data in packages[borg].items()},
            "joint_bindings": [
                {"logical_bone": slot, "preorder_ordinal": order.index(slot),
                 "descriptor_offset": f"{joint['descriptor_offset']:08X}", "links": list(joint["child_next_parent"])}
                for slot, joint in enumerate(joints)
            ],
        })
    return out


def check_joint_rows(probe, rigs, prefix):
    for rig in rigs:
        model = rig["borg"][-4:].upper()
        probe.take(f"{prefix}-rig", (model, rig["root_offset"], len(rig["joint_bindings"])))
        for expected in rig["joint_bindings"]:
            probe.take(f"{prefix}-joint", (model, expected["logical_bone"], expected["preorder_ordinal"],
                                           expected["descriptor_offset"], *expected["links"]))


def decode_loaded(text, prior, descriptors, rigs):
    if not text.isascii() or len(text) > 64_000:
        raise ValueError("Remote receiver combined report extent")
    old, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith("area-receiver-") else old).append(line)
    qualified = geometry.decode("\n".join(old), prior, descriptors)
    if any(value != prior[GEOMETRY][key] for key, value in qualified.items()):
        raise ValueError("Remote receiver observation changed the original geometry record")
    probe = Report("\n".join(extra), 12_000)
    samples = []
    for visit, relation, broad, sphere, capsule in MASKS:
        probe.take("area-receiver-pair", (visit, relation, broad, sphere, capsule))
        if visit == 3:
            check_joint_rows(probe, rigs, "area-receiver")
            probe.take("area-receiver-root", (0, *ROOT, *ROOT))
            probe.take("area-receiver-root", (1, *ROOT, "43BC0000", *ROOT[1:]))
            probe.take("area-receiver-mask-fork", (3, "0000", "0002", "001FF", 0, 60))
        samples.append({"visit_from_x": visit, "relation_mask": relation, "broad_mask_before_relation": broad,
                        "sphere_attempt_mask": sphere, "capsule_attempt_mask": capsule})
    probe.done()
    return samples


def decode_native(text, rigs, launches):
    probe = Report(text, 12_000)
    check_joint_rows(probe, rigs, "package-receiver")
    observations = []
    for launch in launches:
        tick = launch["visit"]+1
        data = probe.take("package-receiver-launch", (tick, launch["stock_after_debit"], launch["point_slot"],
                                                     launch["direction_slot"]), 6)
        point, direction = geometry.values(data[:3]), geometry.values(data[3:])
        offset = math.dist(point, geometry.values(launch["origin_bits"]))
        delta = math.dist(direction, geometry.values(launch["direction_bits"]))
        if abs(math.hypot(*direction)-1) > .001 or offset <= .001:
            raise ValueError("Remote receiver no longer observes a distinguishable, admitted native launch")
        observations.append({
            "press_visit": launch["visit"], "original_initializer_visit": launch["visit"], "native_marker_visit": tick,
            "point_slot": launch["point_slot"], "direction_slot": launch["direction_slot"],
            "source_origin_bits": launch["origin_bits"], "native_origin_bits": data[:3],
            "source_direction_bits": launch["direction_bits"], "native_direction_bits": data[3:],
            "origin_distance": f"{offset:.6f}", "direction_vector_distance": f"{delta:.6f}",
        })
    probe.done()
    return observations


def export(dol, afs, fixture, module, native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote receiver binding output already exists")
    dol, module, native, packages, art = (Path(p).resolve(strict=True) for p in (dol, module, native, packages, art))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    geometry.verify_source(image)
    s.verify_text(image, binding.TEXT)
    s.link(image, 0x80056B9C, 0x80006F98)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    if descriptors != prior[GEOMETRY]["receiver_descriptors_in_registry_order"]:
        raise ValueError("Remote receiver descriptors differ from the geometry receipt")
    installed = read_packages(packages)
    rigs = normal_rigs(payload, installed)
    cases = decode_loaded(s.fixture_report(fixture, dol, module, ("--world-remote-area-receivers",), payload),
                          prior, descriptors, rigs)
    native_report = run([native, "--installed-area-receivers", packages, art], capture_output=True, text=True, timeout=45)
    if native_report.returncode or native_report.stderr or read_packages(packages) != installed:
        raise ValueError("installed receiver observation refused or changed its inputs: " + native_report.stderr.strip())
    native_samples = decode_native(native_report.stdout, rigs, prior[GEOMETRY]["launches"])
    mapping = []
    for row in descriptors:
        slot = row["matrix_selector"]
        joint = rigs[row["seat"]]["joint_bindings"][slot] if slot != 0x80 else None
        mapping.append({
            "registry_ordinal": row["registry_ordinal"], "borg": row["borg"], "descriptor": row["descriptor"],
            "source_roles": row["roles"], "source_matrix_selector": slot,
            "basis": "logical-joint" if joint else "separate-source-root",
            "native_bone": joint["logical_bone"] if joint else None,
            "normal_joint_descriptor_offset": joint["descriptor_offset"] if joint else None,
        })
    raw = s.encode({
        "kind": "gf-retail-remote-receiver-binding", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "rigs": rigs, "descriptor_bindings": mapping, "observed_pair_masks": cases,
        "tau_root_control": {"visit_from_x": 3, "registry_ordinal": 19, "x_tag": 16,
                             "bone_zero_changes_receiver": False, "special_root_changes_receiver": True,
                             "normal_slot_three_unchanged": True},
        "tau_mask_control": {"visit_from_x": 3, "actor_target_mask_before": "0000", "actor_target_mask_after": "0002",
                             "masked_relation_mask": "001FF", "registry_unchanged": True, "body_hp_writes": 0, "tau_hp_after": 60},
        "native_installed_launch_comparison": native_samples,
        "notes": [
            "All 60 logical slots join the loaded SDK view owner to the exact record-zero wrapper and installed native rig. Nineteen receiving descriptors select one of these joints; Tau's other descriptor selects the separate source root.",
            "The root and target-mask controls use discarded copies of the same loaded pair inlet. Root controls rebuild the shapes without taking a world visit; the target mask gates a still-published pair.",
            "Relation and broad masks are helper probes before pair visitation. Actual narrow masks record the source pair's calls, not all eligible descriptors and not amount or HP writes.",
            "Installed Remote samples use matched starting roots and B inputs on the authored clocks, not source animation state. Matching logical slots is insufficient to reproduce the live release. No receiver layout or area key is installed.",
        ],
    }, expanded=("rigs", "descriptor_bindings", "observed_pair_masks", "native_installed_launch_comparison"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "receiver_descriptors": len(mapping), "logical_slots": 60, "pair_visits": len(cases)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "art", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.art, args.output),
                     sort_keys=True))
