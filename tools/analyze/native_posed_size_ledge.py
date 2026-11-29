"""Verify an installed native size cast from its pose socket to a short ledge."""
import argparse
from hashlib import sha256
import json
from math import dist, isfinite
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_ledge_thresholds as short
from tools.analyze import retail_live_size_ledge as source

s, d, live = source.s, source.d, source.live
PRIOR = {
    "gg4e08-live-size-ledge.json": "daee7b9491de5fa582958c7d148c8f7545b6b3455d1a61d33a51192485f00528",
    **source.PRIOR,
}
ROLES = {"gameplay.txt": 16 << 10, "visual/body.hsd": 16 << 20, "visual/body.motions": 32 << 20,
         "visual/body.pose": 1 << 16, "visual/body.prefix": 1 << 16}
ASSETS = {
    "0902": (
        "b8ea039634d5271ec6be160819c95080de19db5f54aac75fe1a50ff9b22d1a0c",
        "168a322a15b12c9db239f45059a4c5d76aa2eed970a66aee7b9b726ad8cc2f15",
        "4f2c93a87a4791f321b283a12608770eec3a1ba96c63e8ffe8ee3c292b4b82af",
        "e99807b09172869e2ba9c6f9378d6fbd9af868a4e12f8de800e4acd2786264a0",
        "62d0516ea2005a9c5d5067b86cf9222c0dd56e41eb7737093c0f794be95d3157",
    ),
    "000a": (
        "33ab95862c074962dc7d99f83f710e574571a69ad26d343fec12a9e0e06d0214",
        "f279a2e99c6a3a81f0b96a1bdd500b93d964355a8c381ab4c3ec7ea0187f2543",
        "965b57fb4994a6274c3c5e0d7f77fc67eabb9326617db84f5a08f6f4de9ae284",
        "8724f70c37c033fd4373f95e9b32662b10eb45c1e9e81e9e8c5716e9c0eef484",
        "968831a19a0dd1cb6bab022f4c4e5a349d4876c877e4818117220dfa992b3646",
    ),
}


def installed_actor(root, model, identity, digests, clip=None):
    folder = root/f"gg4e08-{model}"
    if folder.is_symlink() or (folder/"visual").is_symlink():
        raise ValueError("the posed test requires regular installed package directories")
    index = json.loads(s.read_bounded(folder/"source-index.json", 256 << 10))
    manifest = s.read_bounded(folder/"borg.manifest", 4096).decode("ascii").splitlines()
    if ((index["id"], index["variant"], index["member"], index["member_sha256"])
            != (identity["borg"], 0, identity["member"], identity["member_sha256"])
            or not {f"id={identity['borg']}", "gameplay=gameplay.txt", "animations=visual/body.motions",
                    "model=visual/body.hsd"}.issubset(manifest)):
        raise ValueError("wrong installed normal body for the posed ledge")
    if clip is not None and clip not in index["raw_animation_slots"]:
        raise ValueError("local clip lost its exact archive selection")
    qualified = {}
    for (role, budget), digest in zip(ROLES.items(), digests, strict=True):
        if sha256(s.read_bounded(folder/role, budget)).hexdigest() != digest or index["asset_sha256"][role] != digest:
            raise ValueError(f"wrong installed role for the posed ledge: {model} {role}")
        qualified[role] = digest
    return {**identity, "installed_role_sha256": qualified}


def installed_inputs(root):
    return [installed_actor(root, model, d.actor(next(r for r in live.PAIR if r[0] == int(model, 16))), digests,
                            [4, 1, 178208] if model == "0902" else None)
            for model, digests in ASSETS.items()]


def decode(text, powered=False):
    trace = d.Report(text, 5 if powered else 4)
    rows, geometry = [], {}
    for arm, name in enumerate(("no-x", "current-release", "stale-release")):
        release, contact, cross, lower, entering, actor_y, limit, x0, z0, x1, z1 = trace.take(
            "installed-posed-ledge", (arm,), "dddd"+"h"*7)
        grows = arm == 1
        drop = d.scalar(entering)-5
        if ((release, bool(contact), actor_y, limit) != (
                30 if arm else 0, grows, d.bits(5) if grows else entering, d.bits(56 if grows else 40))
                or not 40 < drop <= 45 or not 55 < cross <= lower <= 130 or (lower==cross) != grows
                or (grows and not 30<=contact<55) or not 800<d.scalar(x1)<d.scalar(x0)<850
                or z0!=d.bits(4100) or z1!=z0):
            raise ValueError("installed posed ledge did not distinguish the expected contact and support decisions")
        if rows and (cross, entering, [x0, z0], [x1, z1]) != (
                rows[0]["crossing_visit"], rows[0]["entering_root_y"], rows[0]["entering_xz"], rows[0]["accepted_xz"]):
            raise ValueError("posed controls did not use the same native approach")
        rows.append({"case": name, "paid_release_visit": release or None, "contact_visit": contact or None,
                     "crossing_visit": cross, "first_lower_ground_visit": lower, "entering_root_y": entering,
                     "crossing_root_y": actor_y, "used_limit": limit, "entering_xz": [x0, z0], "accepted_xz": [x1, z1]})
        if grows:
            points = trace.take("installed-posed-cast", (), "h"*9)
            vectors = [tuple(map(d.scalar, points[i:i+3])) for i in (0, 3, 6)]
            if (not all(isfinite(v) and abs(v) < 7500 for p in vectors for v in p)
                    or abs(dist(*vectors[1:])-(22 if powered else 72)) >= .002):
                raise ValueError("installed posed cast lost its moving-sphere contact geometry")
            geometry = {"origin": points[:3], "current_receiver_centre": points[3:6], "carrier_terminal_position": points[6:]}
            if powered:
                refresh, returned = trace.take("installed-powered-cast", (), "dd")
                if not 0<refresh<=contact-release or returned!=contact+3:
                    raise ValueError("installed powered cast lost its refresh or separate slot return")
                geometry.update({"scheduled_refreshes": refresh, "closed_slot_return_visit": returned})
    if rows[0]["first_lower_ground_visit"] != rows[2]["first_lower_ground_visit"]:
        raise ValueError("stale release changed neutral support")
    return rows, geometry


def export(afs, root, art, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("posed ledge output already exists")
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    bodies = live.actor_payload(afs)
    descriptor = bodies[432+32+9*80:432+32+10*80]
    if descriptor[:4] != bytes.fromhex("00020002") or struct.unpack_from(">4f", descriptor, 12) != (0, -14, 0, 22):
        raise ValueError("the declared Sasuke sphere no longer has its normal source geometry")
    actors = installed_inputs(root)
    grid = short.stage_inputs(afs)[446][0]
    result = run([native.resolve(strict=True), "--posed-ledge", root.resolve(strict=True), art.resolve(strict=True)],
                 input=grid, capture_output=True, timeout=45)
    if result.returncode or result.stderr:
        raise ValueError("installed posed ledge failed: "+result.stderr.decode("utf-8", "replace").strip())
    text = result.stdout.decode("ascii")
    rows, geometry = decode(text)
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-native-posed-size-ledge", "revision": 1, "prior_receipts": PRIOR, "actors": actors,
            "primary_stage_member": 446, "primary_grid_sha256": sha256(grid).hexdigest(), "secondary_grids_used": False,
            "native_cast": {"local_clip": [4, 1], "release_frame": 18, "joint": 7, "local_origin": [0, 0, 0],
                            "speed": 36, "sweep_radius": 50, "geometry_at_release_and_contact": geometry},
            "native_receiver": {"joint": 2, "local_centre": [0, -14, 0], "unit_core_radius": 22},
            "walk_start": 55, "native_report_sha256": sha256(text.encode("ascii")).hexdigest(), "cases": rows,
        }, expanded=("actors", "cases")))
    print("Installed posed size ledge: live socket hit, stale refusal and accepted-stage support contrast")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("afs", "root", "art", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
