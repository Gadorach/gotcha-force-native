"""Qualify normal Bomber B routing and pre-flight placement geometry."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze import retail_bomber_hero_melee as close
from tools.analyze import retail_world_b_placement as placement


s = placement.s
PRIOR = {
    "gg4e08-world-b-placement.json": "48389dcc5341ae5863709d6e694296a1f7809e3fbb58348640b7c98f08089f38",
    "gg4e08-support-carry.json": "c6549651548a5d27de30f3bcd81497567305b84de4893199f34acc69796f7498",
}
TEXT = (
    (0x8002A3E4, 204, "f81d60fc1ac257d0009a46d9c3d7e12a011879055876880a3f136643b3ffc58f"),
    (0x80047AA4, 404, "d1034c09b0f68dabce25aa8dc2fd55eb99b31ee2e017cf379fad8fa7c23eb779"),
    (0x8006EBB4, 104, "201d17ad7abefe31590660343265d11c0da4f33daf132d109edfe191ec173ee2"),
    (0x80069DD0, 212, "d47e5fab253284676c8062bab436402e6ba6e75cfcc3e3df2c8b86b1ead76830"),
)
CONFIGS = {0x0106: (0x80335F48, 0x80336328), 0x0107: (0x80336060, 0x80336310)}
POSES = {10: (8, "420076C9", 16384), 11: (8, "420076C9", 16384), 12: (4, "C20076C9", -16384)}
CASES = ("fresh-b", "one-unit-cooldown-inlet", "two-unit-cooldown-inlet", "empty-stock", "declared-even-post-debit")
ORIGINS = {
    (False, 8): ("43F7B581", "4310671D", "439B0B70"),
    (True, 8): ("435F6B00", "4310671D", "439B0B70"),
    (False, 4): ("43CCD71E", "43140C8F", "4395926F"),
    (True, 4): ("4309AE3A", "43140C8F", "4395926F"),
}
ZERO_GQR = ("39490FDA", "00000000", "3F7FFFFF")


def decode(report, model):
    remote = model == 0x0107
    model_id = f"{model:04X}"
    _, cap, key, first_pose, *_ = placement.SCOPE[model]
    config, table = (f"{a:08X}" for a in CONFIGS[model])
    rows = placement.dual.scene.Report(report, 18 if remote else 16)
    layouts = []
    for near in (False, True):
        geometry = ("43160000", "43320000" if near else "43E10000", "43960000", "43960000")
        rows.take("b-context-open", (model_id, int(near), 174, config, table, *geometry, "00070007"))
        cases = []
        for path in range(1 if near else 5 if remote else 4):
            before = 0 if path == 3 else cap-int(path == 4)
            fired = path not in (2, 3)
            after = before-int(fired)
            entry_clock = "3F800000" if path == 2 else "00000000"
            after_clock = "3F800000" if path == 2 else "40A00000"
            pose = 11 if path == 4 else first_pose
            rows.take("b-context-select", (model_id, int(near), path, 0, "00", 0, 0, after, after_clock))
            rows.take("b-context-gate", (model_id, int(near), path, before, entry_clock, int(fired), after,
                                         key if fired else 0, pose if fired else 0))
            case = {
                "case": CASES[path], "seeded_cooldown": path if path in (1, 2) else None,
                "seeded_stock": before if path in (3, 4) else None,
                "processed_pad_b_edge": True, "normal_selector_calls_for_owner": 0, "close_callback_ran": False,
                "state_after_actor_pass": [0, 0], "before_debit_stock": before, "after_actor_pass_stock": after,
                "cooldown_at_owner_hook_bits": entry_clock, "cooldown_after_actor_pass_bits": after_clock,
                "factory_request": {"key": key, "pose": pose} if fired else None,
                "origin": None,
            }
            if fired:
                slot, local_x, yaw = POSES[pose]
                origin = ORIGINS[near, slot]
                local = (local_x, "41CEFDF4", "00000000")
                direction = ("BF7FFFFF" if pose == 12 else "3F7FFFFF", "00000000", "B33BBD2D")
                rows.take("b-context-origin", (model_id, int(near), path, slot, 1, *local, *origin,
                                               *direction, "40A00000"))
                case["origin"] = {
                    "owner_pose_matrix_slot": slot, "local_point_bits": list(local), "world_root_bits": list(origin),
                    "direction_basis_matrix_slot": 1, "yaw_operand": yaw,
                    "unit_direction_bits": list(direction), "launch_speed_scale_bits": "40A00000",
                    "boundary": "before-countdown-rng-or-flight",
                }
                if not (remote or near or path):
                    rows.take("b-context-unset-gqr", ZERO_GQR)
                    case["origin"]["unset_gqr5_control"] = {
                        "same_world_root": True, "direction_bits": list(ZERO_GQR), "qualified_direction": False,
                    }
            cases.append(case)
        layouts.append({
            "declared_start_planar_separation": 28 if near else 300, "observed_scene_opening_visit": 174,
            "world_xz_bits_at_opening": [[geometry[0], geometry[2]], [geometry[1], geometry[3]]],
            "cases": cases,
        })
    if rows.pos != len(rows.lines):
        raise ValueError("extra Bomber B context observations")
    return layouts


def verify_source(image):
    placement.verify_source(image)
    close.verify_source(image)
    s.verify_text(image, TEXT)
    for address, target in ((0x800E07F4, 0x80047AA4), (0x80047AE4, 0x8020AF28), (0x80047B24, 0x8020B7A8),
                            (0x800E0854, 0x8020AF28), (0x800E089C, 0x8020B238), (0x800E093C, 0x8006EBB4),
                            (0x800E0968, 0x800055FC)):
        s.link(image, address, target)
    if (any(image.read(cfg+0xB8, 2, "data") != b"\x01\xFF" for cfg, _ in CONFIGS.values())
            or image.read(0x80335E30+0xB8, 2, "data") != b"\x01\x00"
            or image.read(0x80439E78, 8, "data") != bytes.fromhex("00000000 40800000")):
        raise ValueError("Bomber B profile or cooldown operands changed")
    for pose, (slot, x, yaw) in POSES.items():
        row = image.read(0x80316EF8+pose*28, 28, "data")
        if row[1] != slot or row[4:16] != bytes.fromhex(f"{x} 41CEFDF4 00000000") or (
                struct.unpack(">3h", row[22:]) != (0, yaw, 0)):
            raise ValueError("Bomber placement pose operands changed")


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Bomber B context output already exists")
    dol = Path(dol).resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS / name, digest)
    inputs = placement.payloads(afs)
    witnesses = []
    for model, member, digest, _ in (placement.TIME, placement.REMOTE):
        name = placement.SCOPE[model][0]
        report = s.fixture_report(fixture, dol, module, (f"--world-{name}-b-context",), inputs[model])
        config, table = CONFIGS[model]
        witnesses.append({
            "borg": f"gg4e08:{model:04x}", "variant": "normal", "afs_member": member, "member_sha256": digest,
            "installed_config": f"{config:08X}", "context_table": f"{table:08X}",
            "ordinary_b_mode": 1, "close_b_mode": -1, "layouts": decode(report, model),
        })
    raw = s.encode({
        "kind": "gf-retail-bomber-b-context", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "source_boot_gqr5": "00070007",
        "witnesses": witnesses,
        "notes": [
            "Explicit stage start coordinates are installed by the original entry path before the loaded actors see fresh normal B. Other actor is neutral normal Sasuke. No distance threshold is inferred from two separations.",
            "Actor-pass and factory cuts start from the same pose and input inlet. Seeded stock and cooldown controls are not replays of a preceding attack, and empty stock does not fall back to a close hit.",
            "For admitted cases the actual bucket initializer inlet supplies the allocated carrier. The fixture isolates that initializer with the inlet's FP/quantization state, and checks the owner slot transform before RNG, flight, and shape/contact.",
            "The unset-GQR control does not qualify a launch direction. This receipt does not assign SDK matrix ordinals to package bones, bind a native move, or claim original hardware.",
        ],
    }, expanded=("witnesses",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "cases": 11, "origin_cases": 7}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    opts = parser.parse_args()
    print(json.dumps(export(opts.dol, opts.afs, opts.fixture, opts.module, opts.output), sort_keys=True))
