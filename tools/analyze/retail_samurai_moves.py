"""Source-verified Normal Samurai move declarations for the portable profile.

Reads the GG4E08 DOL tables, local motion descriptors and member collision
bank read-only. It emits the portable profile rows only after the exact
programs, clips, reaction rows, projectile tables and slash-arc rows agree.
No original actor or VM is executed.
"""
from hashlib import sha256
import struct

from tools.analyze.gred_animation_controller import decode_program, signed_table
from tools.analyze.lane_descriptors import descriptor_lanes
from tools.extract.battle_initial_target import SOURCE_SHA256

MODEL = 0x0700
PROGRAM_ROOT = 0x803078C0
DESCRIPTOR_ROOT = 0x80307580
COLLISION_BYTES = 7840
REACTION_TABLE = 0x803083B8
PROJECTILE_TYPE_A = 0x8031EA50
PROJECTILE_TYPE_B = 0x8031E978
SLASH_TABLE = 0x802C81F8

# The source movement record stores 11.0 and the native relative conversion
# uses 4.58 units/tick. Keep the derived ratio per Borg rather than assuming a
# cross-model scalar for authored movement rows.
DEFAULT_NATIVE_WALK = 4.58
DEFAULT_SOURCE_WALK = 11.0

EXPECTED_CLIPS = {
    (3, 0): 11.0, (3, 11): 19.0, (3, 22): 23.0,
    (1, 1): 56.0, (1, 2): 58.0, (1, 3): 78.0,
    (4, 0): 14.0, (4, 1): 15.0, (4, 2): 38.0,
}
EXPECTED_GROUPS = {
    0: ([15, 17], 0, [(2, 0, -1, 0)] * 2),
    1: ([1, 18, 19], 1, [(2, 11, 16, 1), (0, 11, 13, 1), (0, 11, 13, 1)]),
    2: ([2, 20, 21], 2, [(2, 17, 22, 2), (0, 17, 20, 2), (0, 17, 20, 2)]),
    3: ([3, 10, 22, 23], 3, [(2, 22, 30, 3), (2, 38, 44, 17), (0, 22, 25, 3), (0, 38, 42, 17)]),
    7: ([7], 19, [(0, 9, -2, 19)]),
    8: ([13, 28], 20, [(2, 1, 3, 20), (0, 1, 3, 20)]),
}
EXPECTED_POWER = {0: (30, 2, 24), 1: (30, 4, 24), 2: (30, 4, 24), 3: (30, 4, 24),
                  17: (30, 4, 24), 19: (10, 4, 24), 20: (50, 4, 24)}
SLASH_ARCS = {
    5: (7, (7.600000, -3.400000, 204.200000), (-6.300000, -3.400000, 18.232000)),
    6: (11, (-7.600000, -3.400000, 204.200000), (6.300000, -3.400000, 18.232000)),
}
ARC_COLOR = (64, 64, 255)
ARC_SEGMENTS = 8
ARC_SUFFIX = "|8|0.5|1|additive|1|0"


def verify_dol(dol):
    if dol.sha256 != SOURCE_SHA256:
        raise ValueError("Normal Samurai source DOL mismatch")
    # Projectile table entry 0 and its caster-joint placement.
    a = dol.read(PROJECTILE_TYPE_A, 0x1c)
    b = dol.read(PROJECTILE_TYPE_B, 0x18)
    if (struct.unpack(">4h", a[:8]) != (0, 600, 4, 10) or
            struct.unpack(">4f", a[0x08:0x18]) != (3.0, 200.0, 15.0, 60.0) or
            struct.unpack(">f", a[0x18:0x1c])[0] != 4.0):
        raise ValueError("Normal Samurai projectile type-A operands changed")
    if (struct.unpack(">3h", b[:6]) != (3, 1, 0) or
            struct.unpack(">3f", b[4:16]) != (0.0, 50.0, 150.0)):
        raise ValueError("Normal Samurai projectile type-B operands changed")
    # Slash-arc rows 5 (right hand/joint 7) and 6 (left hand/joint 11).
    for key, (joint, first, second) in SLASH_ARCS.items():
        raw = dol.read(SLASH_TABLE + key * 0x2c, 0x2c)
        if (raw[:24] != struct.pack(">6f", *first, *second) or
                struct.unpack(">I", raw[24:28])[0] != joint or
                struct.unpack(">I", raw[28:32])[0] != 0x4040ffff or
                struct.unpack(">f", raw[32:36])[0] != 0.5 or
                struct.unpack(">h", raw[36:38])[0] != ARC_SEGMENTS or
                raw[38:44] != b"\x00\x01\x00\x01\x02\x00"):
            raise ValueError(f"Normal Samurai slash-arc row {key} changed")


def verify_programs(dol, slots):
    local = {(g, c): at for g, c, at in slots}
    for (g, c), end in EXPECTED_CLIPS.items():
        if (g, c) not in local:
            raise ValueError(f"Normal Samurai missing local clip {g}:{c}")
    def clip_of(program, descriptor):
        rows = [c for c in program["commands"] if c["kind"] == "select_descriptor"]
        if not rows:
            return None
        row = rows[descriptor]
        addr = signed_table(dol.read, signed_table(dol.read, DESCRIPTOR_ROOT, 16)[row["group"]])[row["choice"]]
        d = descriptor_lanes(dol.read, addr, 1)["lanes"][0]
        return d["group"], d["index"]
    programs = {g: signed_table(dol.read, signed_table(dol.read, PROGRAM_ROOT, 16)[g])
                for g in (2, 3, 4)}
    p20 = decode_program(dol.read, programs[2][0], max_commands=24, max_span=96)
    p21 = decode_program(dol.read, programs[2][1], max_commands=32, max_span=128)
    p22 = decode_program(dol.read, programs[2][2], max_commands=24, max_span=96)
    if (p20["status"] != "terminal_wait" or clip_of(p20, 0) != (3, 0) or
            p21["status"] != "terminal_wait" or clip_of(p21, 0) != (3, 11) or
            p22["status"] != "terminal_wait" or clip_of(p22, 0) != (3, 22)):
        raise ValueError("Normal Samurai B-shot program table changed")
    bshot_events = [op for op in p21["commands"] if op["kind"] == "class_event"]
    if [op["raw"] for op in bshot_events] != ["11000300", "11000500", "11000400"]:
        raise ValueError("Normal Samurai B-shot class events changed")
    waits = [op for op in p21["commands"] if op["kind"] == "wait"]
    if [struct.unpack(">h", bytes.fromhex(op["raw"])[2:])[0] for op in waits[:2]] != [5, 14]:
        raise ValueError("Normal Samurai B-shot release/clear wait changed")
    for i, clip in enumerate(((1, 1), (1, 2), (1, 3))):
        p = decode_program(dol.read, programs[3][i], max_commands=32, max_span=128)
        if p["status"] != "terminal_wait" or clip_of(p, 0) != clip:
            raise ValueError(f"Normal Samurai close-B program {i} changed")
        events = [op["raw"] for op in p["commands"] if op["kind"] == "class_event"]
        expected = ["11000100", "11000400"] if i < 2 else ["11000100", "11000400", "11000200", "11000400"]
        if events != expected:
            raise ValueError(f"Normal Samurai close-B visual events changed for program {i}")
        group_events = [op for op in p["commands"] if op["kind"] == "actor_event_10"]
        if not group_events:
            raise ValueError(f"Normal Samurai close-B program {i} lost contact event")
        if i == 2 and [op["raw"] for op in group_events] != ["0a037fff"]:
            raise ValueError("Normal Samurai third close-B contact selector changed")
    p40 = decode_program(dol.read, programs[4][0], max_commands=24, max_span=96)
    p41 = decode_program(dol.read, programs[4][1], max_commands=48, max_span=192)
    p42 = decode_program(dol.read, programs[4][2], max_commands=32, max_span=128)
    if (p40["status"] != "terminal_wait" or clip_of(p40, 0) != (4, 0) or
            p41["status"] != "terminal_wait" or [clip_of(p41, i) for i in (0, 1)] != [(4, 1), (4, 2)] or
            p42["status"] != "terminal_wait" or clip_of(p42, 0) != (4, 2)):
        raise ValueError("Normal Samurai X program table changed")
    groups = [op["raw"] for op in p41["commands"] if op["kind"] == "actor_event_10"]
    events = [op["raw"] for op in p41["commands"] if op["kind"] == "class_event"]
    if groups != ["0a077fff", "0a087fff"] or events != ["11000300"]:
        raise ValueError("Normal Samurai X shape or visual events changed")
    return programs


def verify_collision(dol, member):
    block, _ = member.read(2, COLLISION_BYTES)
    if len(block) != COLLISION_BYTES:
        raise ValueError("Normal Samurai collision bank extent")
    def group_ids(g):
        out = []
        for i in range(4):
            value = block[0xA20 + 4 * g + i]
            if value & 0x80:
                break
            out.append(value)
        return out
    for g, (ids, parameter, shapes) in EXPECTED_GROUPS.items():
        if group_ids(g) != ids:
            raise ValueError(f"Normal Samurai collision group {g} ids changed")
        for idx, (shape, start, end, param) in zip(ids, shapes, strict=True):
            raw = block[0xAA0 + idx * 0x50:0xAA0 + (idx + 1) * 0x50]
            got = struct.unpack(">BBHHhhH", raw[:12])
            if (got[0], got[2] & 1, got[3], got[4], got[5], got[6]) != (
                    shape, 1, param, start, end, 0):
                raise ValueError(f"Normal Samurai collision descriptor {idx} changed")
    for idx, (power, mode, pitch) in EXPECTED_POWER.items():
        raw = dol.read(REACTION_TABLE + idx * 24, 24)
        got_power, _ = struct.unpack(">2H", raw[:4])
        got_mode = struct.unpack_from(">b", raw, 0x0E)[0]
        got_pitch = struct.unpack_from(">b", raw, 0x15)[0]
        if (got_power, got_mode, got_pitch) != (power, mode, pitch):
            raise ValueError(f"Normal Samurai reaction row {idx} changed")


def source_lines(*, native_walk=DEFAULT_NATIVE_WALK, source_walk=DEFAULT_SOURCE_WALK):
    if not (1.0 < native_walk < 8.0 and 4.0 < source_walk < 30.0):
        raise ValueError("Normal Samurai walk conversion operands")
    scale = native_walk / source_walk
    drive_accel = 2.0 * scale
    drive_cap = 30.0 * scale
    def fmt(v):
        return f"{v:.9g}"
    lines = [
        "# Normal Samurai source routes: B cross-slash, close-B Nitoryu stages, X Kaiten Giri.",
        "# Clips, shapes, reaction rows, stock and slash endpoints are source operands; native",
        "# tick windows, movement conversion and repeated-hit limits are authored conversions.",
        "pose-segment=cross-slash|0|3:0|0",
        "pose-segment=cross-slash|20|3:11|0",
        "pose-segment=cross-slash|39|3:22|0",
        f"move=cross-slash|b|5|grounded|62|3:0",
        "release=cross-slash|25|shot-stock|1|cross-slash",
        "reaction-mode=cross-slash|2",
        "reaction-offset=cross-slash|0|24",
        "slash-arc=cross-slash|20|33|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "slash-arc=cross-slash|20|33|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "pose-segment=cross-slash-air|0|3:0|0",
        "pose-segment=cross-slash-air|20|3:11|0",
        "pose-segment=cross-slash-air|39|3:22|0",
        "move=cross-slash-air|b|4|airborne|62|3:0",
        "release=cross-slash-air|25|shot-stock|1|cross-slash",
        "reaction-mode=cross-slash-air|2",
        "reaction-offset=cross-slash-air|0|24",
        "slash-arc=cross-slash-air|20|33|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "slash-arc=cross-slash-air|20|33|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "stock=shot-stock|5|300",
        "stock-clock=shot-stock|add-on-debit",
        "projectile=cross-slash|shuriken|1|15|0|0|0|20|600|30|stop-on-stage",
        "projectile-speed-ramp=cross-slash|4|60",
        "guidance=cross-slash|tracking|0.013089969|600",
        "projectile-heading-record=cross-slash|3|100",
        "origin=cross-slash|1|0|50|150|fixed",
        "launch-heading=cross-slash|socket",
        "combo-next=opening-slash|nitoryu-2|19",
        "slash-arc=opening-slash|9|18|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "move=nitoryu-2|b|9|grounded|58|1:2",
        "chain-only=nitoryu-2",
        "range=nitoryu-2|150",
        "melee=nitoryu-2|17|22|185|40|60|80|30",
        "reaction-mode=nitoryu-2|4",
        "reaction-offset=nitoryu-2|0|24",
        "combo-next=nitoryu-2|nitoryu-3|27",
        "slash-arc=nitoryu-2|10|26|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "move=nitoryu-3|b|8|grounded|78|1:3",
        "chain-only=nitoryu-3",
        "range=nitoryu-3|150",
        "melee=nitoryu-3|22|30|185|40|60|80|30",
        "melee-window=nitoryu-3|38|44|185|40|60|80|30",
        "reaction-mode=nitoryu-3|4",
        "reaction-offset=nitoryu-3|0|24",
        "slash-arc=nitoryu-3|10|26|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "slash-arc=nitoryu-3|34|42|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "move=x-slash|x|20|grounded|143|4:0",
        "pose-segment=x-slash|0|4:0|0",
        "pose-segment=x-slash|60|4:1|0",
        "pose-segment=x-slash|75|4:2|0",
        "melee=x-slash|76|78|140|40|90|90|50",
        "melee-sphere=x-slash|69|112|180|0|180|10",
        "reaction-mode=x-slash|4",
        "reaction-offset=x-slash|0|24",
        f"move-drive=x-slash|60|53|30|{fmt(drive_accel)}|{fmt(drive_cap)}|0.9",
        "slash-arc=x-slash|64|142|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
        "slash-arc=x-slash|64|142|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|8|0.5|1|additive|1|0",
    ]
    return lines


def bind(dol, member, gameplay, clips, timing, *, pace=None):
    verify_dol(dol)
    verify_programs(dol, clips)
    verify_collision(dol, member)
    by_clip = {(g, c): at for g, c, at in clips}
    by_offset = {t["archive_offset"]: t for t in timing}
    for key, end in EXPECTED_CLIPS.items():
        t = by_offset.get(by_clip[key])
        if not t or t.get("authored_end_frames") != [end] or t.get("strict_metadata_refusals"):
            raise ValueError(f"Normal Samurai clip metadata changed for {key[0]}:{key[1]}")
    if pace:
        native_walk = pace.get("native_units_per_tick_x100", 0) / 100.0
        source_walk = pace.get("source_value", 0)
    else:
        native_walk, source_walk = DEFAULT_NATIVE_WALK, DEFAULT_SOURCE_WALK
    lines = source_lines(native_walk=native_walk, source_walk=source_walk)
    text = gameplay.decode("ascii") if isinstance(gameplay, (bytes, bytearray)) else str(gameplay)
    rows = text.splitlines()
    # Replace the earlier authored close-B opening row with the recovered
    # neutral program duration/shape and keep a single move declaration.
    out = []
    replaced_move = replaced_melee = False
    for row in rows:
        if row.startswith("move=opening-slash|"):
            row = "move=opening-slash|b|10|grounded|56|1:1"
            replaced_move = True
        elif row.startswith("melee=opening-slash|"):
            row = "melee=opening-slash|11|16|185|40|60|80|30"
            replaced_melee = True
        out.append(row)
    if not replaced_move or not replaced_melee:
        raise ValueError("Normal Samurai source binding needs the authored opening-slash row")
    existing = set(out)
    for line in lines:
        if line.startswith("#"):
            if line not in existing:
                out.append(line); existing.add(line)
            continue
        key = line.split("=", 1)[0]
        if key in ("reaction-mode", "reaction-offset") and line in existing:
            continue
        if line in existing:
            raise ValueError(f"duplicate Normal Samurai declaration: {line}")
        out.append(line); existing.add(line)
    return ("\n".join(out) + "\n").encode("ascii")
