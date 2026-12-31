"""Recover ordinary direct-contact visual descriptors, not retail emitter execution."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze import contact_sound, retail_dragon_art
from tools.analyze.retail_movement_operands import ACTOR_BYTES
from tools.extract.battle_initial_target import SOURCE_SHA256
from tools.extract.source_image import DolImage, ReadOnlyFile

DESCRIPTORS = 0x802C7ED0
FAMILIES = 0x802C8154
REVIEWED = (1, 2, 3, 4, 8)
TEXT = (
    (0x8002F850, 48, "6aec693abade4f28b13baf5987166ffacc2391908cacf9acda76a1d4b8618363"),
    (0x80019550, 76, "ba4e00a2bbd856928326f87a46b029a0fb26319ac6de39f8a776a1199df467f1"),
    (0x8001959C, 308, "8c9a81ff9a8f4589b8b3cc525efd66e18b7f53f6c4829778ccd2cf6b9f43b2cc"),
    (0x80019AEC, 336, "437d2c16fae1fc5cc426cc37e48f0cce52dc1c78db20bfb982df777f32f9bfac"),
    (0x8001A344, 96, "d507653e7b3a98246a20d6e42435b29660b6fc498af6189e6d76146158231749"),
    (0x8001A550, 456, "e6fbcd8e8ccab30b79c7ba2c509095ce1f7b5da97fa40ddad4134fc3c4e7a4eb"),
    (0x8001A730, 100, "44b32f8cee0a60750fa10a38f2321f4d04919c06e628cf58e912c79826d5fe3c"),
    (0x8001A950, 532, "ba38acf823472b62ac109fb890064397b670bcd9abc73cd5d3546c2f7d06b633"),
    (0x80007198, 212, "c5285fd127a1f512f1c162fa638dbea07019a652b42c8a1e275789d237d94c61"),
)


def recover(image):
    if image.sha256 != SOURCE_SHA256:
        raise ValueError("unqualified source revision")
    for site, size, digest in TEXT:
        if sha256(image.read(site, size, "text")).hexdigest() != digest:
            raise ValueError(f"contact visual binding changed: {site:08X}")
    retail_dragon_art.art_source_matches(image)  # shared effect archive and scene ownership
    families = struct.unpack(">4I", image.read(FAMILIES, 16, "data"))
    if families != (0x802C7F54, 0x802C7F60, 0x802C8098, 0x802C813C):
        raise ValueError("contact visual family pointers changed")
    raw = list(struct.iter_unpack(">4B", image.read(DESCRIPTORS, 9 * 4, "data")))
    descriptors = {str(i): {"family": family, "variant": variant, "allocation_code": code,
                            "reviewed": i in REVIEWED}
                   for i, (_, family, variant, code) in enumerate(raw)}
    templates = {}
    for family, count in ((1, 2), (2, 3), (3, 2)):
        rows = list(struct.iter_unpack(">hhII", image.read(families[family], count * 12, "data")))
        if any(not 0 < rec < 256 or not 0 < span <= 120 for rec, span, _, _ in rows):
            raise ValueError("contact visual template extent")
        templates[str(family)] = [{"record": rec, "halfword_02": ticks, "curves": [f"{a:08X}", f"{b:08X}"]}
                                  for rec, ticks, a, b in rows]
    if ([r["record"] for r in templates["1"]], [r["record"] for r in templates["2"]],
            [r["record"] for r in templates["3"]]) != ([2, 3], [144, 145, 146], [53, 54]):
        raise ValueError("contact visual common records changed")
    if any((descriptors[str(i)]["family"], descriptors[str(i)]["allocation_code"]) != (
            (1, 1) if i == 1 else (3, 8) if i == 8 else (2, 3)) for i in REVIEWED):
        raise ValueError("contact visual selector mapping changed")
    return {"kind": "gf-contact-impact-visuals", "revision": 1, "source_dol_sha256": SOURCE_SHA256,
            "source": {"selector_offset": 9, "ordinary_call": "8002F87C", "selector_table": f"{DESCRIPTORS:08X}",
                       "family_templates": f"{FAMILIES:08X}", "visual_gate_offset": 687,
                       "descriptor_payload": ["family", "variant", "allocation code"],
                       "source_family_1": "bind source slot record at 80019B8C, clone JObjs, spawn in two randomized groups",
                       "source_family_2": "records 144..146 are sublayers (not alternative records per selector); "
                                          "8001A628 binds each, lifetime at template+2",
                       "source_family_3": "records 53 and 54 bind at 8001AA30; second sublayer can start later",
                       "normal_archive": {"member": retail_dragon_art.EFFECT_MEMBER, "slot": 1,
                                          "sha256": retail_dragon_art.EFFECT_BLOCKS[1][1]}},
            "descriptors": descriptors, "templates": templates,
            "native": {"scope": "ordinary direct contacts with single normal receiver",
                       "scale_percent": 100, "family_1_ticks": 16,
                       "clock": "one representative family-1 particle by attacking team; families 2/3 layered immediately "
                                "for template+2 native ticks; static source geometry, authored placement and scale"}}


def qualify_archive(report, archive):
    if sha256(archive).hexdigest() != report["source"]["normal_archive"]["sha256"]:
        raise ValueError("ordinary contact visual archive identity")
    keys = {row["record"] for family in report["templates"].values() for row in family}
    arts = retail_dragon_art.record_receipts(archive, keys)
    if any(row["empty_static"] for row in arts["records"].values()):
        raise ValueError("empty ordinary contact visual record")
    return arts


def layers(report, selector, team):
    if selector not in REVIEWED or team not in (0, 1):
        raise ValueError("contact visual selector or team outside reviewed scope")
    family = report["descriptors"][str(selector)]["family"]
    rows = report["templates"][str(family)]
    if family == 1:
        return [(rows[team]["record"], report["native"]["family_1_ticks"])]
    return [(row["record"], row["halfword_02"]) for row in rows]


def neutral_rows(image, files):
    """Group 31, selectors 1, 2 and 4. No representative-particle timing."""
    report = recover(image)
    for address, size, digest in (
        (0x800196D0, 0x190, "6187927b2aab009518af703b4c397f376bf08320fca811052bcba14049f33b83"),
        (0x80019A14, 0xD08, "ec7e7d62f2401adcedc6b5496f0fbb53e9602389e5df11695e56349356ef6db5"),
        (0x800484E8, 0xA0, "d0dc3054add6e95f6f86f1851b20436207686b5fcdc1b05a69f220418889f774"),
        (0x8000C7CC, 0x64, "89ab5398607e0038292ea3a721d3f02d537b8ada958dc6fb46e0525f9d19a48b"),
        (0x80045EF4, 0xD4, "9078a77f10df335efefbc86ef7a833d76170b0f604c29d3b7bbc4c5616c565be"),
        (0x80046090, 0xC8, "93033c83cc0d0187cd71d1b7c133e2b9adfa6d7fcc9acce82c24041c085f2002"),
        (0x80046220, 0xC4, "1dfec48023f191c4f1d31ad59f5a591721cc513c63c6e227056e7b4c5f0abbc5"),
        (0x80007CAC, 0x24, "2af8e7082b2a07fd4fc57c68efcc63dac08aad89b83702dad57bf3f59efd7d80"),
        (0x800091E4, 0xD8, "054da283adbbb47d7e6be9383f2211105c4979bef1f79710b4667c0348cd40e3"),
        (0x8024FF64, 0x2A8, "b9d2339240f4017a717f75f0a45144352a040eb79f86ba3d49296de785259d37"),
        (0x8008893C, 0x164, "ca5d566a4630c0e0846ee4c3fed9ab52590fc334db7c2d539a4eb2d5a473f276"),
        (0x80089898, 0xE4, "126a25b8262b9ec16da7e6121fd72318cce3c39faab481f718d2a559307c1299"),
        (0x80018F88, 0x1F0, "50c318de3dc9c6ea614b89cdde1861af5abffcc2976df50d963b99bf1fb1d550"),
        (0x80019338, 0x118, "521866c1f8a07e0f3e07532d8eb60d3bc9afce1322d66d8f6030dba7b194f311"),
        (0x80006FB4, 0x7C, "e307fd696e8a8bd309200cf2acd71ced60a4bee61433b45373034f58fc96096e"),
        (0x802C7ED0, 0x324, "776dcf474e67ae5ea261c9c6a6b97d20590e1144a6aad894305f7a3e76ace28f"),
        (0x80436D68, 0x44, "8f58c93df3fef2274e59dc2b8022f39240c8426218f230d5f60a4ee765838cf1"),
    ):
        if sha256(image.read(address, size)).hexdigest() != digest:
            raise ValueError(f"neutral impact callback or operands changed at {address:08X}")
    if (image.read(0x802B0CA8, 24) != struct.pack(">6f", 1, 0, 0, 0, 1, 0) or
            image.read(0x80437078, 4) != bytes.fromhex("38c90fdb") or
            image.read(0x80437080, 4) != bytes.fromhex("2edbe6fe") or
            image.read(0x802D0D48, 4) != bytes.fromhex("80046090") or
            image.read(0x802D0D50, 4) != bytes.fromhex("80046220")):
        raise ValueError("neutral impact basis mismatch")
    sparks, flash = (report["templates"][key] for key in ("1", "2"))
    records = [row["record"] for row in sparks+flash]
    for slot, path in enumerate(("visual/impact.hsd", "visual/impact-split.hsd"), 1):
        archive = files[path]
        if sha256(archive).hexdigest() != retail_dragon_art.EFFECT_BLOCKS[slot][1]:
            raise ValueError("unqualified impact archive")
        for record in retail_dragon_art.record_receipts(archive, records)["records"].values():
            if record["empty_static"] or record["shape_table_offset"] or record["joint_table_offset"]:
                raise ValueError("impact needs a static joint hierarchy")
    delay, gain, fade, extent = (struct.unpack(">f", image.read(at, 4))[0]
                                 for at in (0x80436D78, 0x80436D98, 0x80436DA8, 0x80436D80))
    lifetime = int.from_bytes(image.read(0x80019EDA, 2), "big")
    lines = [f"neutral-sparks={records[0]}|{records[1]}|{delay:g}|{lifetime}|{gain:.9g}|{fade:.9g}|{extent:g}"]
    for i in range(2):
        ranges = struct.unpack(">8f", image.read(0x802C81B4+32*i, 32))
        lines.append(f"neutral-wave={i}|"+"|".join(f"{v:.9g}" for v in ranges))
    for i, row in enumerate(flash):
        for kind, pointer, width in zip(("scale", "alpha"), row["curves"], (3, 1), strict=True):
            for j in range(9):
                time, *values = struct.unpack(">i"+"f"*width, image.read(int(pointer, 16)+4*(1+width)*j, 4*(1+width)))
                if time == -1:
                    break
                if len(set(values)) != 1 or not 0 <= time <= row["halfword_02"]:
                    raise ValueError("unsupported hand flash key")
                lines.append(f"neutral-flash-key={i}|{row['record']}|{row['halfword_02']}|{kind}|{time}|{values[0]:.9g}")
            else:
                raise ValueError("missing hand flash sentinel")
    return ("\n".join(lines)+"\n").encode("ascii"), records


def profile_rows(report, image, bindings, binding, actor_size, *, actor_retirement_art=False):
    receiver = actor_size == ACTOR_BYTES and binding and (
        binding["status"] == "one-static-slot-0-record" and binding["selected_record"] == 0)
    lines = ["contact-impact-receive=normal"] if receiver else []
    moves = {}
    for name, route in sorted(bindings.items()):
        rows = contact_sound.contact_records(image, route)
        selectors = {row["visual"] for row in rows}
        refusal = contact_sound.ordinary_refusal(rows)
        if not refusal and (len(selectors) != 1 or not selectors <= set(REVIEWED)):
            refusal = "source selectors disagree" if len(selectors) != 1 else "unsupported visual selector"
        if not refusal and actor_retirement_art:
            refusal = "package retains authored actor-retirement art"
        row = {"table": route["table"], "entries": rows, "status": refusal or "qualified ordinary contact visual"}
        if not refusal:
            selector, = selectors
            row["selector"] = selector
            row["teams"] = []
            for team in (0, 1):
                timing = layers(report, selector, team)
                row["teams"].append([{"record": rec, "ticks": ticks} for rec, ticks in timing])
                for record, ticks in timing:
                    lines.append(f"contact-impact={name}|{team}|{record}|{report['native']['scale_percent']}|{ticks}")
        moves[name] = row
    return {"receiver": bool(receiver), "moves": moves, "lines": lines,
            "requires_records": any("selector" in move for move in moves.values())}


def export(dol, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("contact visual output already exists")
    with ReadOnlyFile(dol) as source:
        if not 0 < source.size <= 8 << 20:
            raise ValueError("source DOL extent")
        result = recover(DolImage(source.read(0, source.size), SOURCE_SHA256))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("x", encoding="ascii") as stream:
        stream.write(json.dumps(result, indent=2, sort_keys=True) + "\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dol", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    export(args.dol, args.output)
