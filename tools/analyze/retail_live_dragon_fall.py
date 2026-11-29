"""Join the live Dragon fall shapes to exact source HP and retirement cuts."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct

from tools.analyze import reaction_emit as hit, retail_live_dragon_air as air, retail_type0_contact as contact

s, d = air.s, air.d
PRIOR = {**air.PRIOR, "gg4e08-live-dragon-air.json": "123b53b820b5d527094615f91f3831b72d11214eb1f86b6c4ea90e507125d9d3"}
LAYOUTS = ("offset", "near", "mirror")
TOKENS = ((141, 1), (142, 2), (171, 3), (172, 4))
GROUP, STEPS = 6, (11, 10)  # Original publication order, not group table order.
BODY_START = 32
RECORDS = {
    "p060": (0x802D5C38, 50, 44, 250., 120., ((189, 13), (187, 6))),
    "p061": (0x802D5D58, 25, 22, 125., 60., ((185, 6), (183, 6))),
}
VISIT_ROW = "d"*9+"h"+"d"*7+"shhhh"


def qualify_shapes(image, payload, pilot):
    # Both actors are the exact already-qualified archive roles in air.payloads.
    start = sum(n for _, n, _ in air.scene.PAIR[0][-1])+432
    block = payload[start:start+hit.HIT_BYTES]
    record, power, _, radius, z, _ = RECORDS[pilot.profile]
    if hit.read_group(block, GROUP) != [(10, 6), (11, 6)]:
        raise ValueError("Dragon fall queue is not the exact two normal wing descriptors")
    _, table = hit.reaction_installer_tables.model_table(image, pilot.model)
    size = hit.reaction_attack_table.SIZE
    params = hit.reaction_attack_table.entry(image, table, 6)
    if (table+6*size != record or int.from_bytes(image.read(record, 2, "data"), "big") != power or
            (params["mode"], params["flags"], params["yaw"], params["pitch"], params["repeat"]) != (4, 33, 0, -64, 30)):
        raise ValueError("Dragon fall source amount or reaction record changed")
    shapes = []
    for step, joint in ((10, 23), (11, 26)):
        at = hit.STEPS+step*hit.STEP_SIZE
        if (struct.unpack_from(">BBHHhh", block, at) != (0, joint, 1, 6, 20, -2) or
                struct.unpack_from(">4f", block, at+12) != (0., 0., z, radius)):
            raise ValueError("Dragon fall archived wing shape changed")
        shapes.append({"step": step, "joint": joint, "authored_kind": "sphere", "local_z": z, "radius": radius})
    return {"group": GROUP, "source_amount_record": f"{record:08X}", "raw_power": power, "reaction": params, "shapes": shapes}


def decode(text, pilot, layout):
    if not text.isascii() or len(text) > 55_000:
        raise ValueError("live Dragon fall report extent")
    lines = iter(text.splitlines())

    def take(tag, shape):
        return air.fields(next(lines, ""), tag, shape)

    hp, config, _ = air.MOVEMENT[pilot.profile]
    if (take("dragon-air-open", "sddhdddhdd") != (f"{pilot.model:04X}", 174, hp, config, 4, 1, 5, air.FLOOR, 0, air.CAP)
            or next(lines, "") != "dragon-air-warm: 64"):
        raise ValueError("Dragon fall lost the selected normal warm actor")
    choice, *start = take("dragon-fall-layout", "dhhhh")
    if choice != layout:
        raise ValueError("Dragon fall report used the wrong receiver layout")
    record, _, amount, radius, _, alignments = RECORDS[pilot.profile]
    hit_visit, receiver_shape = alignments[layout-1] if layout else (0, None)
    attack_shape = STEPS[layout-1] if layout else None
    contact_visit = 199 if layout else 194
    token_changes, shape_samples, receiver_samples = [], [], []
    accepted = None
    carry = air.CAP
    keep = {141, 142, 171, 172, hit_visit, contact_visit, contact_visit+1, contact_visit+2, air.WINDOW}
    previous_token = 0
    landing = []
    for n in range(1, air.WINDOW+1):
        slot = air.cost_slot(1, n)
        if slot < 4:
            caller = air.LIFT_CONTINUE if slot == 1 and n > 53 else air.CALLS[slot]
            if take("dragon-air-cost", "ddhh") != (n, slot, f"{caller:08X}", air.RATE):
                raise ValueError("Dragon fall did not enter from the known held-jump costs")
        arm, visit, jump, right, prev_cache, resource_cache, before, d0, p0, recovered, meter, d1, p1, selector, lower, cache, attacks, _, _, _, y, pose = take(
            "dragon-air-visit", VISIT_ROW)
        if ((arm, visit, jump, right) != (1, n, int(n <= 110), 0) or prev_cache != resource_cache or max(cache, prev_cache) > 1
                or any((d0, p0, d1, p1)) or before != carry):
            raise ValueError("Dragon fall input or accounting changed outside contact")
        after_refill = min(air.CAP, before+air.REFILL) if not resource_cache else before
        if int(recovered, 16) != after_refill<<16 or meter != after_refill-(air.COSTS[slot] if slot < 4 else 0):
            raise ValueError("Dragon fall contact unexpectedly changed meter accounting")
        carry = meter
        if attacks != (2 if 141 <= n <= contact_visit else 0):
            raise ValueError("Dragon fall published a different shape lifetime")
        if n in (contact_visit, contact_visit+1, contact_visit+2):
            first_refill = n == contact_visit+2
            if ((selector, lower, cache, resource_cache, pose, meter) !=
                    (7, 8, int(n == contact_visit), int(not first_refill), air.ZERO, air.CAP if first_refill else 8450)
                    or (n == contact_visit and y != air.FLOOR)):
                raise ValueError("Dragon fall shapes did not separate contact from landing unlink")
            landing.append({"visit": n, "root_y": y, "previous_cache": resource_cache,
                            "airborne_cache": cache, "owned_attack_shapes": attacks, "meter_after": meter})
        if n == hit_visit:
            if (take("dragon-fall-amount", "dhdd") != (n, f"{record:08X}", hit.STEPS+attack_shape*hit.STEP_SIZE,
                                                     BODY_START+receiver_shape*hit.STEP_SIZE)
                    or take("dragon-fall-hp", "ddd") != (n, amount, 180)):
                raise ValueError(f"Dragon fall amount or HP call changed: {pilot.borg}/{LAYOUTS[layout]}/{n}")
        if 140 <= n <= 201 or n == air.WINDOW:
            seen, health, token, cursor, received, credit, x, fy, z = take("dragon-fall-peer", "ddddddhhh")
            landed = bool(hit_visit and hit_visit <= n)
            damage = amount*int(landed)
            if (seen, health, token, cursor, received, credit) != (n, 180-damage, 4*int(landed), int(landed), damage, damage):
                raise ValueError("Dragon fall admitted an extra hit or miscredited removal")
            if n in keep or n == 140:
                receiver_samples.append({"visit": n, "hp": health, "receiver_token": token, "cursor": cursor,
                                         "received": received, "owner_credit": credit, "root": (x, fy, z)})
            if n == hit_visit:
                accepted = {"visit": n, "source_amount_record": f"{record:08X}", "wing_step": attack_shape,
                            "receiver_body_step": receiver_shape, "token": token, "requested_hp": amount,
                            "hp_before": 180, "hp_after": health, "hp_removed": 180-health, "credited_hp": credit}
        for j in range(attacks):
            seen, ordinal, descriptor, token, shape, sx, sy, sz, broad, narrow = take("dragon-fall-shape", "ddddhhhhhh")
            expected = STEPS[j]
            if ((seen, ordinal, descriptor) != (n, j, hit.STEPS+expected*hit.STEP_SIZE) or shape not in ("00000000", "00000002")
                    or narrow != d.bits(radius) or d.scalar(broad) < radius or
                    not all(abs(d.scalar(q)) < 6000 for q in (sx, sy, sz, broad)) or
                    (n == 141 and shape != "00000000") or (n == 142 and shape != "00000002")):
                raise ValueError("Dragon fall world shape no longer matches its original wing descriptor")
            if j == 0 and token != previous_token:
                token_changes.append((n, token))
                previous_token = token
            if token != previous_token:
                raise ValueError("Dragon wing shapes did not share their actor token")
            if n in keep:
                shape_samples.append({"visit": n, "step": expected, "token": token,
                                      "kind": "sphere" if shape == air.ZERO else "swept-capsule",
                                      "centre": (sx, sy, sz), "broad_radius_bits": broad, "base_radius_bits": narrow})
    if next(lines, None) is not None or tuple(token_changes) != TOKENS or (accepted is None) != (not layout):
        raise ValueError("Dragon fall token chronology or completed report changed")
    return {"layout": LAYOUTS[layout], "opened_xz_receiver_then_caster": start,
            "first_published_visit": 141, "token_changes": token_changes, "floor_contact_visit": contact_visit,
            "landing_unpublish_visit": contact_visit+1, "landing_samples": landing, "accepted_hit": accepted,
            "shape_samples": shape_samples, "receiver_samples": receiver_samples,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live Dragon fall output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    air.verify_source(image, prior)
    s.verify_text(image, tuple((pc, *contact.CONTACT_SLICES[pc]) for pc in contact.PAIR_TEXT))
    s.link(image, 0x8002F108, 0x8003CD5C)
    s.link(image, 0x8002F1D8, 0x8003D344)
    pilots = []
    for i, (pilot, payload) in enumerate(zip(air.PILOTS, air.payloads(afs), strict=True)):
        evidence = qualify_shapes(image, payload, pilot)
        cases = [decode(s.fixture_report(fixture, dol, module, (f"--dragon-fall-{mode}", str(i)), payload), pilot, arm)
                 for arm, mode in enumerate(LAYOUTS)]
        pilots.append({"borg": pilot.borg, "profile": pilot.profile, "source": evidence, "cases": cases})
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-dragon-fall", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "prior_receipts": PRIOR, "stage": "st42", "receiver": "gg4e08:000a", "observed_world_visits": air.WINDOW*18,
            "accepted_hits": 12, "pilots": pilots,
        }, expanded=("pilots",)))
    print("Dragon fall: six exact wing pairs, 12 original HP calls and six offset controls")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
