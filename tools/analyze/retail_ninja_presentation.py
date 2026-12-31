"""Bind the ordinary seed-zero Ninja throw to the two exact normal packages."""
from hashlib import sha256
import struct

from tools.analyze.retail_action_links import ActionLinker
from tools.analyze.retail_basic_shot_test import whole_body_pose
from tools.analyze.retail_dragon_art import EFFECT_BLOCKS, record_receipts
from tools.analyze.retail_ninja_bomb_test import MOTION_SHA256, PILOTS, POSE_BANKS
from tools.analyze.retail_seeded_shot_pose import THROW_KEYS
from tools.extract.battle_initial_target import SOURCE_SHA256


BODY = {
    0: "ef0e10938d2f6f5e52c69d1476342ade609e3c081c23909e84ed3b5463439499",
    10: "f279a2e99c6a3a81f0b96a1bdd500b93d964355a8c381ab4c3ec7ea0187f2543",
}
PREFIX = "968831a19a0dd1cb6bab022f4c4e5a349d4876c877e4818117220dfa992b3646"
CONFIGS = (0x802D3DC8, 0x802D3EE0)
ORDER = bytes((*range(2, 13), 0, 1, *range(13, 20)))
MIRROR = bytes.fromhex("0001020308090a0b040506070c0d1112130e0f10")


STAR_ART = {
    0: (15, BODY[0]),
    2: (13, "521a4c6f697cd5704a8b476d22ec4662aa44a152817a2592d43ed704746cf20c"),
    3: (15, "dc4b67d275378cca2b79d457f76e2822c08f6aa50094a20079a1a57bab1d77b2"),
    8: (2, "8a0eb63ec00f33b970d6530633e58586015ddab4239b618f8200405ba953cb64"),
    10: (15, BODY[10]),
    11: (13, "ef4e299e12c8d6865420b28281c15dce0de7b04ca68843489af7a88ebb5ad085"),
    12: (3, "58a5da568676b9444bad4dddecf3f8652846a6e525537cd0968bdbc2dcd600c1"),
}


def bind_neutral_chain(image, model, actor, files, receipt, clips, timing, hit):
    """GFNC1: preserve two source pose requests; keep allocations outside the motion VM."""
    from tools.analyze.gred_animation_controller import decode_program
    from tools.analyze.retail_action_tables import action_candidates
    from tools.extract.native_bundle import fnv32

    body = files["visual/body.hsd"]
    if (image.sha256 != SOURCE_SHA256 or model not in BODY or sha256(body).hexdigest() != BODY[model] or
            sha256(files["visual/body.motions"]).hexdigest() != MOTION_SHA256 or
            files["visual/body.pose"][32:72] != ORDER + MIRROR or
            not receipt.get("star_flight", {}).get("retained_target") or not receipt.get("ground_pulses") or
            b"\nneutral-" in files["gameplay.txt"] or b"\nvariant=normal\n" not in files["gameplay.txt"] or
            b"target-anchor=7|3|0|1|0\n" not in files["gameplay.txt"]):
        raise ValueError("neutral chain needs the qualified ordinary rig, throw, anchor and effects")
    if [row for row in clips if row[:2] in ((1, 1), (1, 2))] != [(1, 1, 84480), (1, 2, 95744)]:
        raise ValueError("neutral chain clip map")
    for offset, end in ((84480, 59), (95744, 46)):
        records = [row for row in timing if row["archive_offset"] == offset]
        if (len(records) != 1 or records[0]["authored_end_frames"] != [end] or
                records[0]["animated_joint_count"] != 20 or records[0]["public_joint_count"] != 20 or
                records[0]["aobj_flags"] != [0] or records[0].get("strict_metadata_refusals")):
            raise ValueError("neutral chain clip timing")
    profiles = action_candidates(image, 0x8006F4F8, model)["profiles"]
    if sorted(p["config"] for p in profiles) != [f"{a:08X}" for a in CONFIGS]:
        raise ValueError("neutral chain configurations")
    for profile in profiles:
        rows = [r for g in profile["groups"] if g["group"] == "B-close" for r in g["rows"]
                if (0, 0) in map(tuple, r["contexts"])]
        if (profile["program_and_descriptor_roots"] != [f"{a:08X}" for a in POSE_BANKS] or len(rows) != 1 or
                [rows[0][k] for k in ("state", "substate", "selector", "handler_pair")] != [1, 0, 44, [61, 0]]):
            raise ValueError("unsupported neutral close selector")
    approach = image.read(0x802D3BFC, 24)
    epsilon = image.read(0x804375EC, 4)
    dimensions = image.read(CONFIGS[0]+0x44, 20)
    turn, ranges = actor[0xac:0xae], actor[0x140:0x14c]
    if (approach != struct.pack(">IfI3f", 1, 150, 20, .95, .95, .8) or
            epsilon != struct.pack(">f", .0001) or turn != struct.pack(">h", 2560) or
            dimensions != image.read(CONFIGS[1]+0x44, 20) or dimensions[-4:] != struct.pack(">f", 40) or
            ranges != struct.pack(">3f", 800, 800, 800)):
        raise ValueError("unsupported approach or movement operands")
    data = bytearray(b"GFNC\x01\x03"+turn+struct.pack(">I", fnv32(body))+approach[10:12]+b"\x01\x02"+
                     approach[4:8]+dimensions[-4:]+approach[12:]+epsilon+dimensions+ranges)
    linker = ActionLinker(image, {}, ())
    keys = []
    for i, waits in enumerate(((3, 6, 13, 17, 27), (3, 9, 11, 20))):
        address = linker.table_choice(POSE_BANKS[0], 3, i+1)
        program = decode_program(linker.data, address, max_commands=32, max_span=128)
        commands = [bytes.fromhex(c["raw"]) for c in program["commands"]]
        descriptor = image.read(linker.table_choice(POSE_BANKS[2], 3, i), 20)
        if (program["status"] != "terminal_wait" or commands[0] != bytes((10, 2+i, 127*i, 255)) or
                commands[1][:5] != bytes((1, 3, i, i+1, 4)) or
                descriptor[4:7] != descriptor[12:15] or descriptor[4:7] != bytes((1, i+1, 1))):
            raise ValueError("neutral chain allocation, program or descriptor")
        motion, events, thresholds = bytearray(), [], []
        for raw in commands[1:]:
            if raw[0] == 17 and not raw[1] and thresholds:
                events.append((thresholds[-1][0], thresholds[-1][1], raw[2:]))
            elif raw[0] in (0, 1, 2, 3):
                if raw[:2] == b"\0\2":
                    thresholds.append((int.from_bytes(raw[2:], "big"), len(motion)))
                motion.extend(raw)
            else:
                raise ValueError("unsupported neutral chain operation")
        if (tuple(t for t, _ in thresholds) != waits or [(t, e) for t, _, e in events] !=
                [(3, b"\2\0"), (waits[-2], bytes((1, i))), (waits[-1], b"\3\0")]):
            raise ValueError("neutral chain event order")
        key = image.read(0x80437700 + 3*i + (2 if model else 0), 1)[0]
        row = image.read(0x802F3DD8 + 60*key, 60)
        if row != struct.pack(">BBhhh8fhHIIIhH", 15, 16, 0, 4, 15, 0, 100, 50, 30, -2, .25, .25, .25,
                              -8192*i, 1, 0, 0, 0, -1, 0):
            raise ValueError("unsupported projected slash")
        keys.append(key)
        data += descriptor + commands[0][1:] + bytes([len(motion)])
        data += b"".join(struct.pack(">H", offset)+e for _, offset, e in events) + row[:44] + motion
    rules = files["gameplay.txt"] + b"neutral-chain-preview=" + data.hex().encode("ascii") + b"\n"
    if len(hit)!=7840 or sha256(hit).hexdigest()!="8d90bfdd7a4d598b4c0869fff93364b785d4cc98c876d56c99ce44fc86579414":
        raise ValueError("unexpected neutral ground collision bank")
    from tools.analyze.reaction_installer_tables import model_table
    if model_table(image, model) != (0x8006F4F8, 0x802D4160):
        raise ValueError("unqualified neutral reaction rows")
    contacts = struct.pack(">4sIII", b"GFHC", 1, fnv32(body), fnv32(hit)) + image.read(0x802D4160, 120)
    contacts += b"".join(struct.pack(">HB", i, value) for i,value in enumerate(hit) if value)
    rules += b"neutral-contacts-preview=" + contacts.hex().encode("ascii") + b"\n"
    if len(data)>512 or len(contacts)>4096 or len(rules)>16 << 10:
        raise ValueError("neutral chain byte budget")
    files["gameplay.txt"] = rules
    receipt["neutral_chain_preview"] = dict(choices=[1, 2], slash_keys=keys, retail_behavior_verified=False,
        contact_bank_sha256=sha256(hit).hexdigest(),
        scope="unit rank; native body resolution; motion, effects and contact probes without melee damage")


def bind_star(image, model, actor, binding, gameplay, receipt, body, *, retain=False):
    """Qualify the primary type-14 launch, excluding the optional clone."""
    key = THROW_KEYS[model]
    if (image.sha256 != SOURCE_SHA256 or receipt.get("source_normal_factory_family") != "type-14" or
            receipt.get("source_normal_factory_key") != key or
            image.read(0x802D3AC4, 12) != bytes.fromhex("8006f11c 8006f268 8006f3ec")):
        raise ValueError("unqualified star factory or phase table")
    # Factory through the end of active flight, including the phase dispatch,
    # immediate visit and 8006F388 stage crossing. Pin the query itself too.
    for at, size, digest in (
        (0x8006EE14, 0x5D8, "74c390bc70e341d21d84bea65bbfd76ed297e312b9d7219773e20ae4b32adb1c"),
        (0x8003ECB8, 0x8C, "ebb87e8412a555cd1103d43c2bf77b026157aae3745899f05b11dbeaf21e070e"),
        (0x8006F448, 0xB0, "6ab53f0daa2c872e1749e133e71316bc5a3744fe5f767386243558a7d57437a1"),
        (0x8000726C, 0xCC, "2cd2179ba4d407b0f5e11d39542df2aad38ebee11cbf6f381a459c3c208f3b9f"),
        (0x800086B8, 0x8C, "73bbbd92c9fb08a6508e0240ad5419c354152291a624d283a0f1c5b120d42c64"),
    ):
        if sha256(image.read(at, size, "text")).hexdigest() != digest:
            raise ValueError("star flight or stage query mismatch")
    row = image.read(0x802D39B0+52*key, 52)
    joint, x, y, z, speed = struct.unpack_from(">bx4f", row, 2)
    axis, invert, degrees = struct.unpack_from(">hhf", row, 44)
    if ((joint, x, y, z, speed, axis, invert, degrees) !=
            (11 if key == 1 else 7, 50 if key == 1 else -50, 0, 20, 40, 0, int(key != 1), 85 if key == 4 else 60)):
        raise ValueError("star launch operands mismatch")
    lines = gameplay.splitlines()
    old = b"projectile=shot|shuriken|1|32|0|0|0|12|70|8|ignore-floor"
    origin = f"origin=shot|{joint}|{x:g}|{y:g}|{z:g}|target-height".encode()
    if (lines.count(old) != 1 or lines.count(origin) != 1 or
            any(line.startswith((b"guidance=shot|", b"throw-aim=")) for line in lines)):
        raise ValueError("star requires the original primary shot and socket")
    # 600 is decremented BEFORE movement, including the immediate visit.
    # The portable projectile counts completed segments.
    lines[lines.index(old)] = f"projectile=shot|shuriken|1|{speed:g}|0|0|0|12|599|8|stop-on-stage".encode()
    flight = dict(key=key, speed=speed, segments=599, stage_call="8006F388", retail_behavior_verified=False)
    # 6F1D0 indexes by the low model byte, independently of the throw key.
    record, digest = STAR_ART[model]
    if (image.read(0x802D3AB4+model, 1) != bytes((record,)) or sha256(body).hexdigest() != digest or
            image.read(0x8006F2A8, 4) != bytes.fromhex("3804f000")):
        raise ValueError("star record, bank or spin mismatch")
    art = record_receipts(body, (record,))["records"][record]
    spin = f"projectile-spin-record=shot|{record}|100|-4096".encode()
    existing = [line for line in lines if line.startswith((b"projectile-spin-record=shot|", b"projectile-record=shot|",
                b"projectile-yaw-record=shot|", b"projectile-team-material=shot|", b"look=shot|", b"projectile-animation=shot|"))]
    if (art["empty_static"] or art["joint_table_offset"] is not None or art["shape_table_offset"] is not None or
            art["material_table_offset"] is None or existing != ([spin] if model in PILOTS else [])):
        raise ValueError("star requires its own material-only record and unambiguous presentation")
    if not existing:
        lines.append(spin)
    lines.append(b"projectile-team-material=shot|0|1")
    flight.update(record=record, viewer_material=[0, 1])
    if model in PILOTS:
        for at, size, digest in (
            (0x8006C334, 0x10C, "0c7e49897b7236010b1ff1c7114ee1912f85e2e6d6cee825194e0a12a9f2a3ef"),
            (0x80083D60, 0x104, "8ce18e479fb680ac6c5bd6df0e0474574b9d8a6519e08ecf9683433746e6ee44"),
            (0x8006FB44, 0x3BC, "9d504daea7cfcbfa5455ad5720428c56def03b1bd1d3c416f6b683d4552930ab"),
            (0x80070530, 0xD4, "c09e4dad1cbcf28b05e49fb08a303863e8a8999022bab50e5cec45fb62c1ef7e"),
            (0x8006DEE8, 0x11C, "764a781f2846fa51d883998c3c63eddb63737926fe27a48250efa5d9450bb3ea"),
            (0x800669D0, 0xF0, "e2dc89715dc80f06710ee845da27194ed96bbf7e85f873a44e22e33ee63ba37d"),
            (0x8006A104, 0x36C, "ea385c2f08fe5bf517fa2051c084dead9c1a56e8e68db9ace5bf8e3ac2b53eab"),
            (0x8006A6FC, 0x54, "4efe53e520303e6ad0cf238f8a53d503a8f6ad394e161cc93649b7484b847b0c"),
        ):
            if sha256(image.read(at, size, "text")).hexdigest() != digest:
                raise ValueError("star throw handler mismatch")
        old_release = b"release=basic-shot|6|shot-stock|1|shot"
        if (binding.get("status") != "one-static-slot-0-record" or binding.get("selected_record") != 0 or
                sha256(actor[:432]).hexdigest() != "bd5c6a7611df76737868e6d34580ff4e8dc464e288d23340c753e3f45cfec6c5" or
                image.read(0x802D4060, 4) != bytes.fromhex("2c030005") or
                image.read(0x802D3B90, 4) != bytes.fromhex("8006fb44") or
                image.read(0x804376E0, 4) != struct.pack(">f", -1) or
                image.read(0x80437708, 4) != struct.pack(">f", 30) or
                receipt["ninja_throw"]["hand_cue_visit"] != 9 or lines.count(old_release) != 1):
            raise ValueError("star turn, cue or stationary successor mismatch")
        step, = struct.unpack_from(">h", actor, 0xAE)
        lines[lines.index(old_release)] = b"release=basic-shot|9|shot-stock|1|shot"
        if retain:
            for at, size, digest in (
                (0x8006660C, 188, "0805ebaf566c682fe0604a684e4de825f78cdc1cbafc9ceea69d1de44bbb9004"),
                (0x8006672C, 116, "a1f2dec48bf19f9d826bd31f33e894b485cab7431e2a9ad386a29526c06b8360"),
                (0x8006A3D0, 164, "6e3e98f9b1da00d7d1f37b88f3e81aeede6f6a6c9304d9ad4fd00e302699cc16"),
                (0x8006BDA8, 472, "175c8cf36b7dc4bb7bc5c76ce86651b067ff08ff5cfdc0eb0c394411acb28dc9"),
                (0x8006D0DC, 104, "7c3977a1fcfdece6267237efcfa5d40ea35f883b71030ae8ea2756ceff4b6129"),
            ):
                if sha256(image.read(at, size, "text")).hexdigest() != digest:
                    raise ValueError("throw retention or stationary re-entry changed")
            flight["retained_target"] = "ordinary preferred anchor; native owner selection"
        lines.append(f"throw-aim=basic-shot|-x|{degrees:g}|{step}|30".encode() + (b"|retain" if retain else b""))
        receipt["native_timing"]["release_tick"] = 9
        flight.update(hand_axis="-x", half_angle=degrees, stationary_turn=step, aim_budget=30)
    receipt["star_flight"] = flight
    return b"\n".join(lines)+b"\n"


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


def held_bomb_rows():
    return (b"part-record=held-bomb|11|0\n"
            b"part-basis=held-bomb|bone-zyx\n"
            b"part-pose=held-bomb|20|-20|0|0|0|0\n"
            b"part-swap=ninja-bomb|held-bomb|10|21|14|bomb-stock\n")


def qualify_held_bomb(image, model, program):
    # 4C424 writes byte 4 to +6E8 on lane zero. The odd equipment
    # child draws only for mode 2 with a positive signed +784.
    for at, size, pin in (
        (0x8006F708, 184, "415eb157bfe22141c3216e612b9f399f02b3cfc870cc7bb93f920a000a3486e1"),
        (0x8004C424, 100, "be8ac95c75902d94a0afcbb214ac797ca8f501e0676336d015a424da509cc839"),
        (0x8004D978, 608, "fb9a4da5c955e1893eb96ef17f518c40c64a7171464586e0a20c4bf675362b03"),
    ):
        if sha256(image.read(at, size, "text")).hexdigest() != pin:
            raise ValueError("Ninja equipment callback mismatch")
    key = 7 if model else 1
    if (image.read(0x802D0F88, 8) != bytes.fromhex("8004d850 8004d978") or
            image.read(0x802D0DFC+240+12*key, 12) != struct.pack(">3f", 20, -20, 0) or
            image.read(0x802D0F64+30, 6) != bytes(6) or
            image.read(0x804336B0+5, 1) != b"\x0b" or image.read(0x802D0DE8+2*key, 2) != b"\0\x0e"):
        raise ValueError("Ninja held bomb mount mismatch")
    # The old-frame waits at 2 and 14 are twelve unit visits apart.
    # At wait 11 opcode 8 changes lower-lane pose height, leaving +6E8 alone.
    if (program != 0x802BE5EE or image.read(program+24, 32) != bytes.fromhex(
            "00020002 02ff0000 02000000 0002000b 08000001 0002000e 02ff0100 00000000")):
        raise ValueError("Ninja held bomb selector window mismatch")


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
        qualify_held_bomb(image, model, program)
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


def check_explosion_bank(archive, slot):
    if slot not in (1, 2) or not archive or sha256(archive).hexdigest() != EFFECT_BLOCKS[slot][1]:
        raise ValueError("explosion needs the exact common effect bank for the selected layout")
    records = record_receipts(archive, {18, 22, 23})["records"]
    if any(r["empty_static"] or r["joint_table_offset"] is not None or r["shape_table_offset"] is not None or
           (r["material_table_offset"] is not None) != (record == 22) for record, r in records.items()):
        raise ValueError("explosion record channels mismatch")


def bind_split_explosion_bank(files, archive):
    path = "visual/impact-split.hsd"
    lines = files["gameplay.txt"].splitlines()
    if (path in files or any(line.startswith(b"area-visual-split-bank=") for line in lines) or
            lines.count(b"impact-record-bank=visual/impact.hsd") != 1 or
            not any(line.startswith(b"area-visual-key=") for line in lines)):
        raise ValueError("split explosion requires existing layers and an unclaimed archive path")
    check_explosion_bank(files.get("visual/impact.hsd"), 1)
    check_explosion_bank(archive, 2)
    files["gameplay.txt"] += f"area-visual-split-bank={path}\n".encode("ascii")
    files[path] = archive


def bind_ground_pulses(image, files, receipt, *, trail=True):
    """Normal Ninja/Sasuke: bit 2 clear on dash, independent melee calls."""
    lines = files["gameplay.txt"].splitlines()
    if (sum(line.startswith(b"ground-dash-timing=") for line in lines) != 4 or
            any(image.read(config+76, 8) != bytes.fromhex("4327c28f41e7ae14") or
                image.read(config+8, 4) != bytes(4) for config in CONFIGS)):
        raise ValueError("Ninja ground effect dimensions or bindings changed")
    bind_ground_art(image, files, receipt, CONFIGS, "melee" if trail else None)


def bind_ground_art(image, files, receipt, configs, trigger):
    """Shared type-11 operands from an already matched ordinary movement route."""
    for at, size, pin in (
        (0x80029434, 320, "6b951fb1955f3acb931beff0831af002d9b6ff9b108a15796a3114b5020b1b6c"),
        (0x80053A2C, 104, "1a8719769697cc0f7a8a1a711983175c6b9823e6c5e080885fa83dd1430cb177"),
        (0x80088AA0, 416, "800882bf558ba7e7f9e955e1884be71e0c9aad8870807bf7dc0876f56baaeab6"),
        (0x8008997C, 280, "3d628d2b7b32b3cd2c7e0816370547898bb863673bd68351246c797720e57eab"),
        (0x80089A94, 88, "dcb8bf7edce7313e0e258ee526af82153e5e35eac0987938a42cccc6a270dde4"),
        (0x80089554, 260, "14d54d2183c44456974e44418019670cfd857a373e5baced583924c4c74280df"),
        (0x80055DCC, 280, "7f60ab140ba8c7261c2ad34d87e1f41962e0c870e435a5c0efc12f216e6fb4a2"),
        (0x80068004, 44, "f6b33009231fcc4c680dd16c4bbe7b6c08575ee1404186b0c9c499d134b03b76"),
        (0x80065E64, 76, "639d986cce7856b16e4cc71c6a88e2b20df50b7561a816f3e90805d96f37281f"),
        (0x80060228, 340, "6aea155fb310e59309a9ded7745296119e2933376552ba2331cdcd0973b289cf"),
        (0x80060BE8, 684, "05773a7d329eeb2bbc6db85ef6dd0727c6591724b57289b3ad05b75ec02ca287"),
        (0x80065EB0, 520, "22d0b00153a8203bf93062024fc99cba88465631ff55b01b6f920aa51652b5e2"),
        (0x800B2190, 256, "7bd98e5bb7a8aeacb510dee8fdb75c2aea943b7ae401aab6245315270525d624"),
        (0x800B26CC, 1624, "5ca005f1465ed56ee136ba171e1932bafde525f27a6b3cd9e4980852561c0a2b"),
        (0x802FC740, 148, "38770b0f654273b7760b7aa2c5c1b7bc98ad835250c3f605e538263f2d6123ea"),
        (0x802FC510, 120, "5fe3c65c2c7b4f2f0a6f9e4b7062878db7b215dded5b107ffdfbd82e3df4eb34"),
        (0x802FC5D0, 96, "ed91ad9f61dbe415fd90b11188f117c72e421b6ecdc9516f646566e07a2b548f"),
    ):
        if sha256(image.read(at, size)).hexdigest() != pin:
            raise ValueError("ground effect source mismatch")
    lines = files["gameplay.txt"].splitlines()
    if (not configs or trigger not in (None, "dash", "melee") or
            any(line.startswith(b"ground-pulse") for line in lines) or
            lines.count(b"area-visual-split-bank=visual/impact-split.hsd") != 1 or
            image.read(0x8043838C, 4) != struct.pack(">f", .5) or
            image.read(0x80437620, 4) != bytes.fromhex("4327c28f") or
            len({image.read(config+76, 8) for config in configs}) != 1 or
            any(bool(image.read(config+11, 1)[0] & 4) != (trigger == "dash") for config in configs)):
        raise ValueError("ambiguous ground effect dimensions or bindings")
    height, width = struct.unpack(">ff", image.read(configs[0]+76, 8))
    divisor, = struct.unpack(">f", image.read(0x80437620, 4))
    if not (1 <= height <= 4000 and 0 < width <= 4000 and .01 <= max(height, width)/divisor <= 4):
        raise ValueError("ground effect dimensions outside the portable range")
    factor, = struct.unpack(">f", struct.pack(">f", max(height, width)/divisor))
    rows = [f"ground-pulse={height:.9g}|{factor:.9g}"]
    records = []
    segments = [("dash", 0, 0), ("tail", 0, 1), ("landing", 2, 0)]
    if trigger:
        for at, size, pin in (
            (0x800055E0, 80, "6e89b4d8edf58361603d7faf323192aee6488d889aeac88779aa3b1b7e00e393"),
            (0x800457D4, 100, "5834ba9c6bf11389b74fe25a13eaaf04a90d4aa5e6ba376d7a0ea3004613a2e5"),
            (0x80060EC4, 1052, "7eb4d327ffd867f40aebce1965931d0ba96d4522701f746ad9cddb496fac91db"),
            (0x800FED6C, 0x550, "70793d70c16cdc12ad60cb5b4e162b17fe98a6aed559a22dbab1e50eb143887a"),
            (0x800B22F4, 296, "92839d39a3dc0dbb8c3adfd4de5404009199c1766339d20a45020060f767eba7"),
            (0x8020BC88, 40, "a5dc9dd558d92f78fdebc97036e9c4e9b250a0f57eed1b449a8515f13c029e74"),
            (0x802FC588, 72, "cb0ade743e32f898cc78c51e4e386badb51a12c64fae23cef2eb540a7fb1733d"),
            (0x80438368, 52, "a7078f162051b23c645c365fd0477d93c7b9d84f1cef22841c1168331f835c2e"),
        ):
            if sha256(image.read(at, size)).hexdigest() != pin:
                raise ValueError("ground trail source mismatch")
        # Both beq instructions skip the call with +4B0->+8 bit 2 clear.
        # The neutral melee handlers instead test current +44 strictly > 3.
        if (any(image.read(at, 8) != bytes.fromhex("5400077b4182000c") for at in (0x80060F3C, 0x800610B4)) or
                image.read(0x804392C8, 4) != struct.pack(">f", 3) or
                image.read(0x80437078, 4) != bytes.fromhex("38c90fdb")):
            raise ValueError("trail handler gates or angle unit changed")
        interval, distance, offset = (struct.unpack(">f", image.read(addr, 4))[0]
                                      for addr in (0x8043836C, 0x80438380, 0x80438398))
        segments.append(("trail", 1, 0))
    for name, kind, segment in segments:
        if kind == 1:
            rows.append(f"ground-pulse-trail={trigger}|{interval:.9g}|{distance:.9g}|{offset:.9g}")
        base, = struct.unpack(">I", image.read(0x802FC794+kind*4, 4))
        record, end, scale, alpha = struct.unpack(">hhII", image.read(base+segment*12, 12))
        records.append(record)
        for j in range(4):
            frame, x, y, z = struct.unpack(">i3f", image.read(scale+16*j, 16))
            at, opacity = struct.unpack(">if", image.read(alpha+8*j, 8)) if alpha else (frame, 1.)
            if frame == at == -1:
                break
            if at != frame or not 0 <= frame <= end or (kind != 1 and not x == y == z):
                raise ValueError("ground effect curve mismatch")
            axes = f"{x:.9g}|{y:.9g}|{z:.9g}" if kind == 1 else f"{x:.9g}"
            rows.append(f"ground-pulse-key={name}|{record}|{frame}|{axes}|{opacity:.9g}")
        if frame != -1 or at != -1 or not rows[-1].startswith(f"ground-pulse-key={name}|{record}|{end}|"):
            raise ValueError("ground effect duration mismatch")
    for slot, path in enumerate(("visual/impact.hsd", "visual/impact-split.hsd"), 1):
        bank = files.get(path)
        if not bank or sha256(bank).hexdigest() != EFFECT_BLOCKS[slot][1]:
            raise ValueError("ground effect archive mismatch")
        for r in record_receipts(bank, records)["records"].values():
            if r["empty_static"] or any(r[c+"_table_offset"] is not None for c in ("joint", "material", "shape")):
                raise ValueError("ground effect needs static artwork")
    files["gameplay.txt"] += ("\n".join(rows)+"\n").encode("ascii")
    receipt["ground_pulses"] = dict(records=records, unit_rate=True, native_movement=True,
                                    archives=["common-single", "common-split"])
    if trigger:
        receipt["ground_pulses"]["trail"] = dict(trigger=trigger, interval=interval, distance=distance, offset=offset,
                                                rng="native round cosmetic stream", retail_phase_verified=False)


def explosion_rows(image, archive, *, key=0):
    # 80085E00 allocates type 5. The first successful bind starts both
    # 80086504 draws; 80086350 exchanges the primary model on unlink.
    for at, size, pin in (
        (0x80085E00, 0x128, "8e4e9e754e10d0a9aa506f32a6ddd8b707fa79eb6eda278760bd6bcf4a03d3e4"),
        (0x80086048, 0x6E4, "69c8f5cca9f04519085a3dc99c818d5c8f00cc04545f2f9aae79ca4fd02ecc0e"),
        (0x802DA484, 0xDC, "7ad292c5320dcd03a40c5410340d43a47e2cc1951bd0a04c91ad622673d4e2ab"),
    ):
        if sha256(image.read(at, size)).hexdigest() != pin:
            raise ValueError("Ninja explosion callback or key table mismatch")
    carrier, group = {0: ("ninja-bomb", 3), 20: ("parent", 180)}.get(key, (None, None))
    if not carrier:
        raise ValueError("unsupported type-5 explosion")
    row = image.read(0x802DA0B8+36*key, 36)
    if row != struct.pack(">HH", 22, group) + bytes.fromhex(
            "00040000 3c23d70a 3fa00000 3dcccccd 41100000 3ca3d70a 00000000 0000000c"):
        raise ValueError("explosion needs the exact type-5 row")
    check_explosion_bank(archive, 1)
    rows = []

    def emit(record, age, xyz, alpha):
        mode = "material-zero" if record == 22 else "static"
        values = "|".join(f"{x:.9g}" for x in (*xyz, alpha))
        rows.append(f"area-visual-key={carrier}|{record}|{mode}|{age}|{values}")

    # Unit parent scale. Preserve the repeated single-precision addition,
    # including the last shortened step. 8008658C reads +70, not +72.
    _, _, hold, _, scale, cap, gain = struct.unpack_from(">4h3f", row)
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
        if lines.count(b"release=ninja-bomb|22|bomb-stock|1|ninja-bomb") != 1:
            raise ValueError("held bomb requires the grounded release clock")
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
                    held_bomb={"record": 14, "joint": 11, "local": [20, -20, 0],
                               "window": [10, 21], "requires_positive_stock": True},
                    spin_y=6144, spin_basis="owner heading at launch",
                    area_visual={"type": 5, "key": 0, "ring": 18, "growth": 22, "smoke": 23,
                                 "unit_rate": True, "archive": "common-single", "last_sample": 47})
    pose = bytearray(files["visual/body.pose"])
    pose[8:12] = bytes((3, 11, 20, 20))
    pose[32:72] = ORDER+MIRROR
    files["visual/body.pose"] = bytes(pose)
    files["gameplay.txt"] = b"\n".join(lines)+b"\n"+throw_rows()
    if bomb:
        files["gameplay.txt"] += held_bomb_rows()
    receipt.update(pose_policy="two lanes; seed-zero moving upper or stationary upper and lower",
                   ninja_throw=dict(configs=[f"{p:08X}" for p in CONFIGS], programs=["2:0", "2:9", "2:6"],
                                    hand_records=[1, 6], hand_cue_visit=9, star_record=15, spin_y=-4096,
                                    dagger_record=11, dagger_joints=[7, 13, 7], dagger_mode1_visit=9,
                                    native_action_clock=True, retail_behavior_verified=False))
