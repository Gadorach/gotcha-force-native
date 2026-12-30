"""Bind the ordinary seed-zero Ninja throw to the two exact normal packages."""
from hashlib import sha256
import struct

from tools.analyze.retail_action_links import ActionLinker
from tools.analyze.retail_basic_shot_test import whole_body_pose
from tools.analyze.retail_dragon_art import EFFECT_BLOCKS, record_receipts
from tools.analyze.retail_ninja_bomb_test import MOTION_SHA256, PILOTS, POSE_BANKS
from tools.extract.battle_initial_target import SOURCE_SHA256


BODY = {
    0: "ef0e10938d2f6f5e52c69d1476342ade609e3c081c23909e84ed3b5463439499",
    10: "f279a2e99c6a3a81f0b96a1bdd500b93d964355a8c381ab4c3ec7ea0187f2543",
}
PREFIX = "968831a19a0dd1cb6bab022f4c4e5a349d4876c877e4818117220dfa992b3646"
CONFIGS = (0x802D3DC8, 0x802D3EE0)
ORDER = bytes((*range(2, 13), 0, 1, *range(13, 20)))
MIRROR = bytes.fromhex("0001020308090a0b040506070c0d1112130e0f10")


def throw_rows(move="basic-shot", projectile="shot", duration=10):
    # 8004CD24 observes the previous sample. Mode 1/6 holds 7 for
    # visits 0..6; the wait for end-2 (9) runs opcode 7 on visit 9.
    # The end of the selector's lifetime is the native move boundary.
    return (f"part-record=hand-a|7|1\npart-record=hand-b|11|6\n"
            "part-record=dagger|7|11\npart-basis=dagger|bone-zyx\npart-pose=dagger|-8|-3.2|6.2|0|0|0\n"
            f"pose-start={move}|7\npose-walk-aim={move}|3:6|3:5|3:7|6|4|16|2048|18432\n"
            f"part-swap={move}|hand-a|9|{duration-1}|3\n"
            f"part-swap={move}|dagger|9|{duration-1}|11\npart-swap-bone={move}|dagger|13\n"
            f"part-swap-pose={move}|dagger|-31.52|-1.73|-13.2|-90|0|90\n"
            f"projectile-spin-record={projectile}|15|100|-4096\n").encode("ascii")


def qualify_dagger(image, model):
    # 8006F708 creates the even child (blade) and the independent odd
    # child (held bomb). 8004D978 uses mode*10+key for positions, but
    # mode*2+(key&1) for joints and angles. X mode 2 keeps the blade in hand.
    key = 6 if model else 0
    if (image.read(0x802D3AD8, 4) != bytes.fromhex("8006f708") or
            image.read(0x802D0DE8+2*key, 4) != bytes.fromhex("000b000e") or
            image.read(0x804336B0, 6) != bytes((7, 11, 13, 11, 7, 11))):
        raise ValueError("Ninja equipment selectors mismatch")
    for mode, point, angles in ((0, (-8, -3.2, 6.2), (0, 0, 0)),
                                (1, (-31.52, -1.73, -13.2), (-16384, 0, 16384)),
                                (2, (-8, -3.2, 6.2), (0, 0, 0))):
        if (image.read(0x802D0DFC+120*mode+12*key, 12) != struct.pack(">3f", *point) or
                image.read(0x802D0F64+12*mode, 6) != struct.pack(">3h", *angles)):
            raise ValueError("Ninja dagger mount mismatch")


def qualify(image, model, profiles, parts, clips, timing, bomb):
    if image.sha256 != SOURCE_SHA256 or model not in PILOTS:
        raise ValueError("unqualified Ninja presentation source")
    roots = [f"{p:08X}" for p in POSE_BANKS]
    if (sorted(p["config"] for p in profiles) != [f"{p:08X}" for p in CONFIGS] or
            any(p["configured_lanes"] != 3 or list(p["program_and_descriptor_roots"]) != roots for p in profiles)):
        raise ValueError("Ninja program bank mismatch")
    for config in CONFIGS:
        if (image.read(config+2, 1) != b"\x03" or image.read(config+12, 3) != bytes((11, 20, 20)) or
                image.read(config+0x6c, 20) != MIRROR or image.read(config+0x8c, 20) != ORDER):
            raise ValueError("Ninja upper/lower ownership mismatch")
    if parts["raw_default_selectors"] != [0, 0] or parts["default_candidates"] != [
            dict(selector=0, default=0, joint=7, record=1, group_records=list(range(1, 6))),
            dict(selector=1, default=0, joint=11, record=6, group_records=list(range(6, 11 if model else 10)))]:
        raise ValueError("Ninja hand selectors or mounts disagree")
    qualify_dagger(image, model)
    linker = ActionLinker(image, {}, ())
    for program, mask, request, choices in (
        (0, 1, "0102000106000007", [(0, 0)]),
        (9, 2, "0102000204000000", [(0, 0)]),
        (6, 1, "0d02070608060007", [(7, 6), (6, 5), (8, 7)]),
    ):
        at = linker.table_choice(POSE_BANKS[0], 2, program)
        if image.read(at, 8) != bytes.fromhex(request):
            raise ValueError("Ninja throw transition mismatch")
        if mask == 1 and (image.read(at+8, 8) != bytes.fromhex("02ff0000 00000000") or
                          image.read(at+24, 16) != bytes.fromhex("0002fffe 02ff0100 01000000 070002ff")):
            raise ValueError("Ninja cue or hand command mismatch")
        for descriptor, clip in choices:
            desc = linker.table_choice(POSE_BANKS[2], 2, descriptor)
            if (image.read(desc+4+(mask-1)*8, 3) != bytes((3, clip, 1)) or
                    image.read(desc+9, 2) != b"\xff\xff"):
                raise ValueError("Ninja descriptor clip or default hands mismatch")
    for choice, offset, count in ((0, 196000, 19), (5, 213152, 11), (6, 216832, 11), (7, 220384, 18)):
        rows = [r for r in timing if r["archive_offset"] == offset]
        if ([p[2] for p in clips if tuple(p[:2]) == (3, choice)] != [offset] or len(rows) != 1 or
                rows[0].get("animated_joint_count") != count or rows[0].get("public_joint_count") != 20 or
                rows[0].get("authored_end_frames") != [11.] or rows[0].get("aobj_flags") != [0] or
                rows[0].get("strict_metadata_refusals")):
            raise ValueError("Ninja throw requires its exact strict clip bank")
    if (image.read(0x802D3BA4, 24) != bytes.fromhex("8006fb8c 8006fc24 8006fcb8 8006fdf4 8006fe54 8006ff00") or
            image.read(0x8006FBD4, 12) != bytes.fromhex("38800002 38a00002 38c00009") or
            image.read(0x8006FE30, 8) != bytes.fromhex("38c60006 4bfdc085") or
            image.read(0x8006DF14, 4) != bytes.fromhex("2c044800") or
            image.read(0x8006DFB0, 4) != bytes.fromhex("2c000800") or
            image.read(0x8006FFFC, 4) != bytes.fromhex("38800010")):
        raise ValueError("Ninja throw dispatch, steering or return mismatch")
    if (image.read(0x802D3AB4+model, 1) != b"\x0f" or
            image.read(0x8006F248, 8) != bytes.fromhex("b01f0072 4800001d") or
            image.read(0x8006F2A8, 4) != bytes.fromhex("3804f000") or
            image.read(0x8006F47C, 4) != bytes.fromhex("38800079")):
        raise ValueError("Ninja star record or spin mismatch")
    if bomb:
        row = image.read(0x802D6D68+56*PILOTS[model][4], 56)
        program = linker.table_choice(POSE_BANKS[0], 4, 0)
        if (row[:2] != b"\x00\x0e" or struct.unpack_from(">f", row, 48) != (2.,) or row[53] != 1 or
                image.read(program, 8) != bytes.fromhex("0104000106000000") or
                linker.descriptors(POSE_BANKS, 3, 4, 0)[0][0][-1] != ((0, 4, 0), (1, 4, 0))):
            raise ValueError("Ninja bomb record, scale or lanes mismatch")
        # The constructor registers matrix callback 80047AA4 in list zero.
        # 80029434 runs 80089554 after the object buckets, so the first
        # displayed matrix already includes the immediate active visit.
        for at, words in (
            (0x8007DDC0, "38047aa4"), (0x8007DDD4, "90030100 38800000 38a00001 7fc63a14 4800b31d"),
            (0x8007DDF4, "a81f0072 b01d0072"), (0x8007E1CC, "7fa3eb78 4bfc98d5 7fa3eb78 48000029"),
            (0x8007E2A0, "881f0035 7c000774 2c000001 41820030"), (0x8007E2DC, "a87e0072 38031800 b01e0072"),
            (0x800294C8, "4806008d"), (0x8008957C, "819d0100 280c0000 41820010 7fa3eb78 7d8903a6 4e800421"),
            (0x80047B9C, "e03ed072 38610008 c00286c0 38800079"),
        ):
            expected = bytes.fromhex(words)
            if image.read(at, len(expected), "text") != expected:
                raise ValueError("Ninja bomb heading or matrix callback mismatch")


def explosion_rows(image, archive):
    # 80085E00 allocates type 5. The first successful bind starts both
    # 80086504 draws; 80086350 exchanges the primary model on unlink.
    for at, size, pin in (
        (0x80085E00, 0x128, "8e4e9e754e10d0a9aa506f32a6ddd8b707fa79eb6eda278760bd6bcf4a03d3e4"),
        (0x80086048, 0x6E4, "69c8f5cca9f04519085a3dc99c818d5c8f00cc04545f2f9aae79ca4fd02ecc0e"),
        (0x802DA484, 0xDC, "7ad292c5320dcd03a40c5410340d43a47e2cc1951bd0a04c91ad622673d4e2ab"),
    ):
        if sha256(image.read(at, size)).hexdigest() != pin:
            raise ValueError("Ninja explosion callback or key table mismatch")
    if (image.read(0x802DA0B8, 36) != bytes.fromhex(
            "00160003 00040000 3c23d70a 3fa00000 3dcccccd 41100000 3ca3d70a 00000000 0000000c") or
            not archive or sha256(archive).hexdigest() != EFFECT_BLOCKS[1][1]):
        raise ValueError("Ninja explosion needs type-5 row zero and common single-view records")
    records = record_receipts(archive, {18, 22, 23})["records"]
    if any(r["empty_static"] or r["joint_table_offset"] or r["shape_table_offset"] or
           (r["material_table_offset"] is not None) != (key == 22) for key, r in records.items()):
        raise ValueError("Ninja explosion record channels mismatch")
    rows = []

    def emit(record, age, xyz, alpha):
        mode = "material-zero" if record == 22 else "static"
        values = "|".join(f"{x:.9g}" for x in (*xyz, alpha))
        rows.append(f"area-visual-key=ninja-bomb|{record}|{mode}|{age}|{values}")

    # Unit parent scale. Preserve the repeated single-precision addition,
    # including the last shortened step. 8008658C reads +70, not +72.
    _, _, hold, _, scale, cap, gain = struct.unpack(">4h3f", image.read(0x802DA0B8, 20))
    for age in range(14):
        emit(22, age, (scale,)*3, 1)
        if scale == cap:
            break
        scale = min(cap, struct.unpack(">f", struct.pack(">f", scale+gain))[0])
    if age != 13 or scale != cap:
        raise ValueError("Ninja explosion growth mismatch")
    emit(22, age+hold-1, (cap,)*3, 1)
    for i, offset in enumerate((0, 12)):
        record, last, xyz, alpha = struct.unpack(">hhII", image.read(0x802DA52C+offset, 12))
        start = age+hold if i else 0
        for j in range(2 if i else 3):
            frame, x, y, z = struct.unpack(">i3f", image.read(xyz+16*j, 16))
            at, opacity = struct.unpack(">if", image.read(alpha+8*j, 8))
            if at != frame or not 0 <= frame <= last:
                raise ValueError("Ninja explosion key mismatch")
            emit(record, start+frame, tuple(v*(cap if i else 1) for v in (x, y, z)), opacity)
    return [row.encode("ascii") for row in rows]


def bind(image, model, member, digest, files, receipt, profiles, parts, clips, timing, joints, impact_art=None):
    expected, pin, key, site, _, _ = PILOTS[model]
    if ((member, digest) != (expected, pin) or len(joints) != 20 or
            files["visual/body.pose"] != whole_body_pose(joints) or
            any(sha256(files["visual/body."+kind]).hexdigest() != value for kind, value in
                (("hsd", BODY[model]), ("prefix", PREFIX), ("motions", MOTION_SHA256))) or
            (receipt["source_normal_factory_family"], receipt["source_normal_factory_key"],
             receipt["source_release_site"], receipt["pose_policy"]) != ("type-14", key, site, "single authored lane")):
        raise ValueError("Ninja throw requires its exact normal assets and B route")
    bomb = receipt.get("ninja_bomb_test")
    qualify(image, model, profiles, parts, clips, timing, bomb)
    lines = files["gameplay.txt"].splitlines()
    if (any(lines.count(line) != 1 for line in (b"variant=normal", b"body-record=0", b"walk-cycle=0|25",
            b"move=basic-shot|b|10|grounded|10|3:0", b"release=basic-shot|6|shot-stock|1|shot")) or
            any(line.startswith((b"part-", b"pose-start=", b"pose-walk-aim=", b"pose-both=",
                                 b"projectile-record=", b"projectile-spin-record=", b"projectile-yaw-record=", b"look=shot|",
                                 b"projectile-animation=shot|")) for line in lines)):
        raise ValueError("Ninja throw needs unclaimed presentation and ordinary grounded B")
    if bomb:
        old = b"look=ninja-bomb|18|232|146|43"
        if lines.count(old) != 1:
            raise ValueError("unexpected Ninja bomb presentation")
        lines[lines.index(old)] = b"projectile-yaw-record=ninja-bomb|14|200|6144"
        lines.append(b"pose-both=ninja-bomb|6")
        bank = b"impact-record-bank=visual/impact.hsd"
        if any(line.startswith(b"impact-record-bank=") for line in lines):
            if lines.count(bank) != 1 or files.get("visual/impact.hsd") != impact_art:
                raise ValueError("Ninja explosion archive conflict")
        elif "visual/impact.hsd" in files:
            raise ValueError("Ninja explosion archive path already claimed")
        else:
            lines.append(bank)
        lines.extend(explosion_rows(image, impact_art))
        files["visual/impact.hsd"] = impact_art
        bomb.update(pose_policy="both lanes, mode 1", projectile_record=14, scale_percent=200,
                    spin_y=6144, spin_basis="owner heading at launch",
                    area_visual={"type": 5, "key": 0, "ring": 18, "growth": 22, "smoke": 23,
                                 "unit_rate": True, "archive": "common-single", "last_sample": 47})
    pose = bytearray(files["visual/body.pose"])
    pose[8:12] = bytes((3, 11, 20, 20))
    pose[32:72] = ORDER+MIRROR
    files["visual/body.pose"] = bytes(pose)
    files["gameplay.txt"] = b"\n".join(lines)+b"\n"+throw_rows()
    receipt.update(pose_policy="two lanes; seed-zero moving upper or stationary upper and lower",
                   ninja_throw=dict(configs=[f"{p:08X}" for p in CONFIGS], programs=["2:0", "2:9", "2:6"],
                                    hand_records=[1, 6], hand_cue_visit=9, star_record=15, spin_y=-4096,
                                    dagger_record=11, dagger_joints=[7, 13, 7], dagger_mode1_visit=9,
                                    native_action_clock=True, retail_behavior_verified=False))
