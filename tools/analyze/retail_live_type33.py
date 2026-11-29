"""Compare the allocated original Patra recipient effect with the unfunded cast."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_type60 as live
from tools.analyze import retail_live_size_ledge as ledge_size
from tools.analyze import retail_scene_bomb_area as common

s, d = live.s, live.d
PRIOR = {
    "gg4e08-live-type60.json": ledge_size.PRIOR["gg4e08-live-type60.json"],
    "gg4e08-contact-effect-source-art.json": common.SOURCE_ART_SHA256,
}
TEXT = (
    (0x80176FF0, 60, "d3f68bade34db518d503bde34786d3a07ec888e1eeeca6751db4f88cfeba0edb"),
    (0x8017702C, 276, "00c492dc3c73e3dd2ac48d276f4b0ec152cb1b09835cea2352d39007f51f37ec"),
    (0x80177140, 128, "88ebc2732215538c77be719bc7b59462a7e627b7e1c75e4f357a9429483eb73b"),
    (0x801771C0, 20, "9212e9caa3a25e54a968e0a58a25f7946023df4677e5701fd0ee94e4396d8819"),
    (0x801771D4, 72, "e9c2e0d2e77df4664b3714bff18a4a2f05f4ff7b382de03ccbb1bc7fcdbed283"),
    (0x8017721C, 216, "d00f3b627d037133be40573c37df171ae702ae976b4dd408ca681e55bbcc8b51"),
    (0x80177378, 468, "c9a6b63aebfc86f9e0f94aaf0c2f7d401449f9ff8d6c563168b6e649ef5b3e96"),
    (0x8017754C, 232, "74f1b3159d9590ba9da0d874a76e433655f32b98161af4f70e97813781c82648"),
)
VISITS = 74


def verify_source(image):
    live.verify_source(image)
    common.art.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x80176EF8, 0x80088AA0), (0x801770EC, 0x8020B7A8), (0x80177108, 0x80089100),
                         (0x80177114, 0x80177378), (0x80177180, 0x80177378), (0x80177194, 0x8017754C),
                         (0x801774D4, 0x80006FB4), (0x80177204, 0x80088E50)):
        s.link(image, site, target)
    if (image.read(0x80352AD8, 16, "data").hex().upper()!="8017702C80177140801771C0801771D4"
            or struct.unpack(">I3f", image.read(0x80352A20, 16, "data"))!=(1, 0., 20., 0.)
            or tuple(struct.unpack(">hh", image.read(addr, 4, "data")) for addr in (0x80352AC0, 0x80352ACC))
            != ((12, 15), (13, 15))):
        raise ValueError("type-33 initializer/part operands changed")


def payload(afs):
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        bank = common.area.common_bank(s.RetailArchive(stream))
        if s.archive_stamp(stream)!=stamp:
            raise ValueError("type-33 common collision inlet changed")
    view = next(raw for slot, raw in common.art.source_blocks(afs) if slot==1)
    actors = live.actor_payload(afs)
    grid = live.ledge.st42.source_inputs(afs)[-sum(r[0] for r in live.ledge.st42.GRIDS):]
    return actors+bank+view+grid, sha256(view).hexdigest()


def split(text, funded=False):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("type-33 world report extent")
    world, prefix, effect = [], [], []
    visits, contacts = {}, set()
    for line in text.splitlines(keepends=True):
        if line.startswith(("type33-visit:", "type33-anchor:")):
            effect.append(line)
            continue
        if line.startswith("live-size-hit:"):
            fields = line.split()
            key = tuple(fields[1:3])
            if len(fields)!=14 or key not in (("1", "36"), ("2", "41")) or key in contacts or fields[8]!=str(int(funded)):
                raise ValueError("type-33 contact allocation did not match its inlet")
            contacts.add(key)
            # All other contact fields are combat observations. Compare
            # those exactly without conflating them with visual admission.
            fields[8] = "0"
            line = " ".join(fields)+"\n"
        world.append(line)
        if line.startswith("live-size-visit:"):
            fields = line.split()
            arm, visit = map(int, fields[1:3])
            if len(fields)!=25 or not 0<=arm<=2 or not 1<=visit<=VISITS or (arm, visit) in visits:
                raise ValueError("type-33 world visit extent")
            visits[arm, visit] = fields
            if visit>63:
                continue
        prefix.append(line)
    if len(visits)!=3*VISITS or len(contacts)!=2:
        raise ValueError("type-33 missing returning world visits")
    return "".join(world), "".join(prefix), "".join(effect), visits


def decode(funded, dry, prior, packet):
    world_funded, prefix, effect, visits = split(funded, funded=True)
    world_dry, dry_prefix, dry_effect, _ = split(dry)
    if world_funded!=world_dry or dry_effect or prefix!=dry_prefix or (
            sha256(prefix.encode("ascii")).hexdigest()!=prior["source_report_sha256"]):
        raise ValueError("allocated type-33 altered the matched combat/size report")
    trace = d.Report(effect, (VISITS-36+2)+(VISITS-41+2)+2)
    zero_vec = [d.ZERO]*3
    cases = []
    for arm, name, hit in ((1, "grounded-contact", 36), (2, "jumping-contact", 41)):
        anchor = None
        anchor_packet = None
        ticks = []
        rows = []
        for visit in range(hit-1, VISITS+1):
            elapsed = visit-hit
            if elapsed==1:
                applied, factor, scale, *anchor_words = trace.take("type33-anchor", (arm, visit), "h"*21)
                local, root = anchor_words[12:15], anchor_words[15:]
                if (applied, factor, scale, local)!=(visits[arm, visit][12], d.bits(1), d.bits(1.05),
                                                     [d.ZERO, d.bits(20), d.ZERO]):
                    raise ValueError("type-33 anchor did not sample recipient growth and socket")
                anchor = {"visit": visit, "joint": 1, "joint_matrix": anchor_words[:12], "local_offset": local,
                          "recipient_applied": applied, "recipient_visual_factor": factor, "scale": scale, "root": root}
                anchor_packet = (applied, factor, scale, *anchor_words)
            fields = trace.take("type33-visit", (arm, visit), "d"*20+"h"*4)
            active, phase, draw, mask, delay, free, desc, wrappers, heap, returned, bucket = fields[:11]
            parts = [fields[i:i+3] for i in (11, 14, 17)]
            root, scale = list(fields[20:23]), fields[23]
            held = 0<=elapsed<32
            expected_phase = 0 if elapsed<=0 or elapsed>=32 else 1 if elapsed<30 else elapsed-28
            has_parts = 1<=elapsed<=31
            models = tuple(row[0] for row in parts)
            expected_models = (0, 0, 0) if not has_parts else (12, 0, 0) if elapsed<16 else (12, 13, 13)
            if ((active, phase, draw, free, desc, wrappers, heap, returned, bucket, models)!=(
                    int(held), expected_phase, int(1<=elapsed<=30), int(not held),
                    28+4*(elapsed>=3)-3*held, 7-int(has_parts), int(has_parts), int(elapsed>=32), 25 if held else 0,
                    expected_models)
                    or any(limit!=(15 if model else 0) or age>limit for model, age, limit in parts)
                    or (root, scale)!=((anchor["root"], anchor["scale"]) if has_parts else
                                       (zero_vec, d.bits(1) if elapsed==0 else d.ZERO))):
                raise ValueError(f"type-33 phase, model binding, storage or held origin changed: {arm}/{visit}")
            if elapsed>=0:
                native_phase = 4 if returned else phase
                bound = sum(1<<i for i, (model, _, _) in enumerate(parts) if model)
                ticks.append(tuple(f"{v:08X}" for v in (native_phase, draw, mask, delay, bound, *(p[1] for p in parts))))
            rows.append({
                "visit": visit, "active": bool(active), "phase": phase if active else None, "draw_enabled": bool(draw),
                "playing_mask": mask, "wave_delay": delay, "parts": [
                    {"record": model, "age": age, "life": limit} if model else None for model, age, limit in parts],
                "heap_parts_retained": bool(heap), "free_part_wrappers": wrappers, "free_descriptors": desc,
                "effect_cell_free": bool(free), "retirement_verified": bool(returned),
                "receiver_size_lease": int(visits[arm, visit][11]),
            })
        packet.append(anchor_packet)
        packet.extend(ticks)
        if (visits[arm, hit+32][6:12]!=["0", "3", "0", "1", "0", "868"]):
            raise ValueError("the effect return was incorrectly joined to the carrier or size lease")
        cases.append({"case": name, "hit_visit": hit, "carrier_return_visit": hit+3,
                      "second_wave_visit": hit+16, "last_playing_visit": hit+29, "draining_visit": hit+30,
                      "hidden_visit": hit+31, "return_visit": hit+32, "anchor": anchor, "samples": rows})
    return cases, sha256(world_dry.encode("ascii")).hexdigest()


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-33 output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    source, view_digest = payload(afs)
    if prior["gg4e08-contact-effect-source-art.json"]["slots"][0]["archive_sha256"]!=view_digest:
        raise ValueError("type-33 escaped the qualified common archive")
    funded = s.fixture_report(fixture, dol, module, ("--live-type33",), source)
    dry = s.fixture_report(fixture, dol, module, ("--live-type33-no-cell",), source)
    packet = []
    cases, world_hash = decode(funded, dry, prior["gg4e08-live-type60.json"], packet)
    result = run([native.resolve(strict=True), "--source"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(row)+"\n" for row in packet))
    if (result.returncode or result.stderr or
            result.stdout!="Recipient effect: two live anchors and 73 effect states PASS\n"):
        raise ValueError("portable recipient effect timing did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-type33", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "common_view_sha256": view_digest, "funded_report_sha256": sha256(funded.encode("ascii")).hexdigest(),
            "shared_combat_report_sha256": world_hash, "returning_visits_compared": 3*VISITS,
            "stage": "st42", "type60_key": 0, "type33_request_arguments": [1, 1], "effect_bucket": 25,
            "effect_owned_descriptors": 3, "cases": cases,
        }, expanded=("cases",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
