"""Check contact and carrier custody across the indexed normal type-0 cohort."""
import argparse
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
import struct

from tools.analyze import retail_type0_contact as contact, retail_contact_effect_source_art as art
from tools.analyze import retail_live_b_carrier as live

s = live.s
PRIOR = {
    "gg4e08-type0-roster.json": "14aa6bc3d10c9edfb7d11414a53c674dccb769e762a23ceb7c8d9718da4f8475",
    "gg4e08-type0-contact.json": live.PRIOR["gg4e08-type0-contact.json"],
    "gg4e08-live-b-carrier.json": "67848772a5e9f76792db0737395b9dc08448e0a25f514f7f23c8927a5411dd64",
    "gg4e08-contact-effect-source-art.json": live.PRIOR["gg4e08-contact-effect-source-art.json"],
}
ROWS, MODELS = 31, 25
NORMAL = "uniform-positive-power"


def selection(census):
    replay, refused = defaultdict(list), defaultdict(list)
    for row in census["candidates"]:
        key = (int(row["borg"][-4:], 16), row["key"])
        if row["spec_record"] == 0 and row["queue"]["status"] == NORMAL:
            replay[key].append(row)
        elif row["spec_record"] != 0 and row["queue"]["status"] == "alternate-spec-unqualified":
            refused[(*key, row["spec_record"])].append(row)
        else:
            raise ValueError("type-0 cohort normal or alternate scope changed")
    if len(replay) != ROWS or len({m for m, _ in replay}) != MODELS or len(refused) != 4:
        raise ValueError("type-0 cohort indexed normal or alternate extent changed")
    return replay, refused


def inlets(image, afs, census):
    art.verify_source(image)
    s.verify_text(image, tuple((entry, *contact.CONTACT_SLICES[entry]) for entry in contact.PAIR_TEXT))
    s.link(image, 0x80082F00, 0x8008AC80)
    s.link(image, 0x8002F1D8, 0x8003D344)
    rows = contact.carrier_rows(image, contact.origin_tables(image)["type-0"])
    replay, refused = selection(census)
    view = next(raw for slot, raw in art.source_blocks(afs) if slot == 1)
    packet = [view, bytes((ROWS,))]
    cohort = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        af = s.RetailArchive(stream)
        body, spec = contact.read_normal(af, contact.RECEIVER, contact.RECEIVER_BLOCK_SHA256,
                                         contact.ACTOR_SHA256[contact.RECEIVER])
        packet.extend((body, spec))
        for (model, key), bindings in sorted(replay.items()):
            row = rows[key]
            if row["basis"] != "credited-actor-joint":
                raise ValueError("type-0 cohort lacks an exact normal joint")
            group, joint = row["collision_group_selector"], row["source_joint_selector"]
            visual = image.read(int(row["row"], 16)+1, 1, "data")[0]
            hit = contact.reaction_emit.qualified_hit_block(af, model)
            member, _ = af.member(af.names.index(f"pl{model:04x}.pzz".encode()), model)
            spec_bank, _ = member.read(0, 8*432)
            if not spec_bank or len(spec_bank) % 432:
                raise ValueError("type-0 cohort normal spec extent")
            normal = spec_bank[:432]
            group_steps = contact.reaction_emit.read_group(hit, group)
            if len(group_steps) != 1:
                raise ValueError("type-0 cohort requires one opening shape")
            step, index = group_steps[0]
            offset = contact.reaction_emit.STEPS+step*contact.reaction_emit.STEP_SIZE
            radius, = struct.unpack_from(">f", hit, offset+24)
            if hit[offset] != 0 or radius not in (15., 18., 20.) or visual not in (6, 25, 26):
                raise ValueError("type-0 cohort opening sphere or common visual changed")
            hp = contact.levels(image, model)[0][0]
            _, table = contact.reaction_installer_tables.model_table(image, model)
            record = table+index*contact.reaction_attack_table.SIZE
            power, = struct.unpack(">H", image.read(record, 2, "data"))
            reaction = contact.reaction_attack_table.entry(image, table, index)["mode"]
            sites = sorted({b["site"] for b in bindings})
            for binding in bindings:
                if binding["queue"]["steps"] != [{"descriptor": step, "raw_power": power, "reaction_index": index}]:
                    raise ValueError("type-0 cohort static and archived queue disagree")
                s.link(image, int(binding["site"], 16), contact.FACTORY)
            cohort.append({
                "borg": f"gg4e08:{model:04x}", "key": key, "normal_spec_sha256": sha256(normal).hexdigest(),
                "hit_block_sha256": sha256(hit).hexdigest(), "static_call_sites": sites,
                "opening_group": group, "descriptor": step, "radius": radius, "reaction_mode": reaction,
                "raw_power": power, "amount_record": f"{record:08X}",
            })
            packet.extend((struct.pack(">HBBBBH2If", model, key, joint, visual, step, hp, table, record, radius), hit, normal))
        if s.archive_stamp(stream) != stamp:
            raise ValueError("type-0 cohort archive changed while reading")
    skipped = [{"borg": f"gg4e08:{m:04x}", "key": k, "spec_record": v,
                "reason": "alternate-spec-unqualified"} for m, k, v in sorted(refused)]
    return b"".join(packet), cohort, skipped


def decode(report, cohort):
    lines = report.splitlines()
    if not report.isascii() or len(report) > 16000 or len(lines) != 3*len(cohort):
        raise ValueError("type-0 cohort report extent")
    out = []
    for i, pilot in enumerate(cohort):
        cases = []
        clear_motion = None
        for line, (case, distance, duplicate) in zip(lines[i*3:(i+1)*3], contact.CASES, strict=True):
            normalized = line.replace("type0-cohort:", "type0-contact:", 1)
            if not line.startswith("type0-cohort:") or contact.ROW.fullmatch(normalized) is None:
                raise ValueError("malformed type-0 cohort row")
            fields = line.split()[1:]
            model, key, dist, dup, flag, token, cursor = map(int, fields[:7])
            record = fields[7]
            amount, hp, phase, stopped, timer, attacks, shape, returned = map(int, fields[8:16])
            motion = tuple(map(float, fields[16:]))
            hit = not distance and not duplicate
            if (f"gg4e08:{model:04x}", key, dist, dup) != (pilot["borg"], pilot["key"], distance, duplicate):
                raise ValueError("type-0 cohort row identity changed")
            if ((flag, token, cursor, record, hp, phase, stopped, timer, attacks, shape, returned) != (
                    16 if hit else 0, int(hit or duplicate), int(hit), pilot["amount_record"] if hit else "00000000",
                    180-amount, 2 if hit else 1, int(hit), 299, int(not hit), int(hit), 3 if hit else 0)
                    or (not 0 < amount < 180 if hit else amount != 0)):
                raise ValueError(f"type-0 cohort contact or custody changed: {pilot['borg']}/{key}/{case}")
            if distance:
                clear_motion = motion
            if motion != ((0., 0.) if hit else clear_motion):
                raise ValueError("type-0 cohort duplicate must continue like a miss; hit must stop")
            cases.append({"case": case, "token_cursor": cursor, "damage": amount, "receiver_hp": hp,
                          "shape_return_followup": 1 if shape else None, "carrier_return_followup": returned or None})
        out.append({**pilot, "cases": cases})
    return out


def export(dol, afs, fixture, module, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-0 cohort output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    packet, inputs, skipped = inlets(image, afs, prior["gg4e08-type0-roster.json"])
    report = s.fixture_report(fixture, dol, module, ("--type0-cohort",), packet)
    cohort = decode(report, inputs)
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type0-contact-cohort", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "receiver": "gg4e08:000a", "replayed_models": MODELS, "replayed_model_keys": ROWS,
            "source_report_sha256": sha256(report.encode("ascii")).hexdigest(), "alternate_spec_refusals": skipped,
            "cases": cohort,
        }, expanded=("cases",)))
    print(f"Type-0 cohort: {ROWS} model/key pairs, {3*ROWS} contact trials PASS")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
