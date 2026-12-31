"""Source-verified Sonic Samurai move declarations for the portable profile.

Reads the GG4E08 DOL tables, Sonic's local motion descriptors and member
collision bank read-only. It emits portable profile rows only after the exact
programs, clips, reaction rows, projectile tables and slash-arc rows agree.
No original actor or VM is executed.
"""
from hashlib import sha256
import struct

from tools.analyze.gred_animation_controller import decode_program, signed_table
from tools.analyze.lane_descriptors import descriptor_lanes
from tools.extract.battle_initial_target import SOURCE_SHA256

MODEL = 0x0703
PROGRAM_ROOT = 0x8034DB00
DESCRIPTOR_ROOT = 0x8034E1C0
COLLISION_BYTES = 7840
COLLISION_SHA256 = "83652e07cecf4ef1c4531d3419b27756ed1b0818f6d740862001e66412228e2f"
REACTION_TABLE = 0x8034D8F0
PROJECTILE_TYPE_A = 0x8031EA50
PROJECTILE_TYPE_B = 0x8031E978
SLASH_TABLE = 0x802C81F8

DEFAULT_NATIVE_WALK = 4.58
DEFAULT_SOURCE_WALK = 11.0

EXPECTED_CLIPS = {
    (3, 0): 11.0, (3, 11): 19.0, (3, 22): 23.0,
    (1, 1): 56.0, (1, 2): 58.0, (1, 3): 78.0,
    (1, 6): 45.0, (1, 14): 48.0, (1, 18): 72.0,
    (0, 2): 40.0, (0, 24): 1.0,
    (4, 0): 9.0, (4, 1): 20.0, (4, 2): 42.0, (4, 3): 5.0, (4, 4): 20.0,
}
EXPECTED_GROUPS = {
    0: ([15, 17], 0, [(2, 0, -1, 0), (2, 0, -1, 0)]),
    1: ([1, 18, 19], 1, [(2, 11, 16, 1), (0, 11, 13, 1), (0, 11, 13, 1)]),
    2: ([2, 20, 21], 2, [(2, 17, 22, 2), (0, 17, 20, 2), (0, 17, 20, 2)]),
    3: ([3, 10, 22, 23], 3, [(2, 22, 30, 3), (2, 38, 44, 17), (0, 22, 25, 3), (0, 38, 42, 17)]),
    4: ([4, 12, 24, 25], 18, [(2, 24, 28, 18), (2, 12, 15, 8), (0, 12, 15, 8), (0, 24, 26, 18)]),
    5: ([5, 26, 27], 4, [(2, 12, 14, 4), (0, 12, 13, 4), (0, 12, 13, 4)]),
    6: ([6, 8, 9], 5, [(2, 10, -2, 5), (2, 10, -2, 5), (0, 10, -2, 5)]),
    7: ([7, 29], 19, [(0, 0, -1, 19), (0, 0, -1, 19)]),
    8: ([13, 28], 20, [(2, 1, 3, 20), (0, 1, 3, 20)]),
}
EXPECTED_POWER = {
    0: (30, 100, 2, 24, 0), 1: (30, 100, 4, 24, 0), 2: (30, 100, 4, 24, 0),
    3: (30, 100, 4, 24, 0), 4: (30, 100, 4, 32, 0), 5: (8, 100, 4, 24, 6),
    7: (30, 100, 4, 24, 0), 8: (30, 100, 4, 24, 0), 17: (30, 100, 4, 24, 0),
    18: (30, 100, 4, 24, 0), 19: (80, 700, 4, 64, 0), 20: (0, 0, 4, 24, 0),
}
SLASH_ARCS = {
    29: (7, (22.600000, 0.0, 264.200012), (-6.300000, 0.0, 24.232000),
         0xF0F0F0FF, 8, b"\x00\x01\x00\x01\x02\x00"),
    30: (11, (-22.600000, 0.0, 264.200012), (6.300000, 0.0, 24.232000),
         0xF0F0F0FF, 8, b"\x00\x01\x00\x01\x02\x00"),
    37: (7, (7.600000, -3.400000, 204.200000), (-6.300000, -3.400000, 18.232000),
         0x4040FFFF, 15, b"\x00\x02\x00\x00\x02\x00"),
    38: (11, (-7.600000, -3.400000, 204.200000), (6.300000, -3.400000, 18.232000),
         0x4040FFFF, 15, b"\x00\x02\x00\x00\x02\x00"),
}


def verify_dol(dol):
    if dol.sha256 != SOURCE_SHA256:
        raise ValueError("Sonic Samurai source DOL mismatch")
    # Projectile type-0x36 key 2: speed 20 -> cap 80, ramp 4, lifetime 600.
    a = dol.read(PROJECTILE_TYPE_A + 2 * 0x1c, 0x1c)
    b = dol.read(PROJECTILE_TYPE_B + 2 * 0x18, 0x18)
    if (struct.unpack(">4h", a[:8]) != (0, 600, 4, 10) or
            struct.unpack(">4f", a[0x08:0x18]) != (3.0, 200.0, 20.0, 80.0) or
            struct.unpack(">f", a[0x18:0x1c])[0] != 4.0):
        raise ValueError("Sonic Samurai projectile type-A operands changed")
    if (struct.unpack(">3h", b[:6]) != (3, 1, 0) or
            struct.unpack(">3f", b[4:16]) != (0.0, 50.0, 150.0)):
        raise ValueError("Sonic Samurai projectile type-B operands changed")
    for key, (joint, first, second, color, segments, tail) in SLASH_ARCS.items():
        raw = dol.read(SLASH_TABLE + key * 0x2c, 0x2c)
        if (any(abs(a - b) >= 1e-5 for a, b in zip(struct.unpack(">6f", raw[:24]), (*first, *second))) or
                struct.unpack(">I", raw[24:28])[0] != joint or
                struct.unpack(">I", raw[28:32])[0] != color or
                struct.unpack(">f", raw[32:36])[0] != 0.5 or
                struct.unpack(">h", raw[36:38])[0] != segments or
                raw[38:44] != tail):
            raise ValueError(f"Sonic Samurai slash-arc row {key} changed")


def _clip_of(dol, descriptors, program, descriptor_index=0):
    rows = [c for c in program["commands"] if c["kind"] == "select_descriptor"]
    if len(rows) <= descriptor_index:
        return None
    row = rows[descriptor_index]
    addr = signed_table(dol.read, signed_table(dol.read, DESCRIPTOR_ROOT, 16)[row["group"]])[row["choice"]]
    d = descriptor_lanes(dol.read, addr, 1)["lanes"][0]
    return d["group"], d["index"]


def verify_programs(dol, clips):
    local = {(g, c): at for g, c, at in clips}
    for g, c in EXPECTED_CLIPS:
        if (g, c) not in local:
            raise ValueError(f"Sonic Samurai missing local clip {g}:{c}")
    programs = {g: signed_table(dol.read, signed_table(dol.read, PROGRAM_ROOT, 16)[g])
                for g in (2, 3, 4)}

    # B-shot: grounded choices 0..2 and airborne duplicates 3..5.
    for choice, clip in enumerate(((3, 0), (3, 11), (3, 22), (3, 0), (3, 11), (3, 22))):
        p = decode_program(dol.read, programs[2][choice], max_commands=24, max_span=96)
        if p["status"] != "terminal_wait" or _clip_of(dol, None, p) != clip:
            raise ValueError(f"Sonic Samurai B-shot program {choice} changed")
    for choice in (1, 4):
        p = decode_program(dol.read, programs[2][choice], max_commands=32, max_span=128)
        events = [op["raw"] for op in p["commands"] if op["kind"] == "class_event"]
        if events != ["11000300", "11000500", "11000400"]:
            raise ValueError("Sonic Samurai B-shot class events changed")
        waits = [op for op in p["commands"] if op["kind"] == "wait"]
        if [struct.unpack(">h", bytes.fromhex(op["raw"])[2:])[0] for op in waits[:2]] != [5, 14]:
            raise ValueError("Sonic Samurai B-shot release/clear wait changed")

    # Close-B programs 3:0..3:5: the neutral chain ended by the source
    # state machine. Programs 3:6..3:8 are the separate context routes.
    close_expected = (
        ((1, 1), ["11000100", "11000400"], ["0a0100ff"], [(1, 1)]),
        ((1, 2), ["11000100", "11000400"], ["0a0200ff"], [(1, 2)]),
        ((1, 3), ["11000100", "11000400", "11000200", "11000400"], ["0a037fff"], [(1, 3)]),
        ((1, 6), ["11000200", "11000400", "11000100", "11000400"], ["0a0400ff"], [(1, 6), (0, 24)]),
        ((1, 14), ["11000200", "11000400"], ["0a0500ff"], [(1, 14)]),
        ((0, 2), [], [], [(0, 2)]),
    )
    for i, (clip, event_rows, group_rows, descriptors) in enumerate(close_expected):
        p = decode_program(dol.read, programs[3][i], max_commands=40, max_span=192)
        if p["status"] != "terminal_wait" or _clip_of(dol, None, p) != clip:
            raise ValueError(f"Sonic Samurai close-B program {i} changed")
        events = [op["raw"] for op in p["commands"] if op["kind"] == "class_event"]
        if events != event_rows:
            raise ValueError(f"Sonic Samurai close-B visual events changed for program {i}")
        groups = [op["raw"] for op in p["commands"] if op["kind"] == "actor_event_10"]
        if groups != group_rows:
            raise ValueError(f"Sonic Samurai close-B contact events changed for program {i}")
        got_descriptors = tuple(_clip_of(dol, None, p, j)
                               for j in range(sum(c["kind"] == "select_descriptor" for c in p["commands"])))
        if got_descriptors != tuple(descriptors):
            raise ValueError(f"Sonic Samurai close-B descriptor chain changed for program {i}")

    x_expected = (
        ((4, 0), []), ((4, 1), ["11000700", "11000600"]), ((4, 2), []),
        ((4, 3), []), ((4, 4), ["11000700", "11000600"]), ((4, 2), []),
    )
    for i, (clip, event_rows) in enumerate(x_expected):
        p = decode_program(dol.read, programs[4][i], max_commands=32, max_span=128)
        if p["status"] != "terminal_wait" or _clip_of(dol, None, p) != clip:
            raise ValueError(f"Sonic Samurai X program {i} changed")
        events = [op["raw"] for op in p["commands"] if op["kind"] == "class_event"]
        if events != event_rows:
            raise ValueError(f"Sonic Samurai X visual/object events changed for program {i}")
    return programs


def verify_collision(dol, member):
    block, _ = member.read(2, COLLISION_BYTES)
    if len(block) != COLLISION_BYTES or sha256(block).hexdigest() != COLLISION_SHA256:
        raise ValueError("Sonic Samurai collision bank extent or digest changed")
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
            raise ValueError(f"Sonic Samurai collision group {g} ids changed")
        for idx, (shape, start, end, param) in zip(ids, shapes, strict=True):
            raw = block[0xAA0 + idx * 0x50:0xAA0 + (idx + 1) * 0x50]
            got = struct.unpack(">BBHHhhH", raw[:12])
            if (got[0], got[2] & 1, got[3], got[4], got[5], got[6]) != (
                    shape, 1, param, start, end, 0):
                raise ValueError(f"Sonic Samurai collision descriptor {idx} changed")
            if g == 7:
                if struct.unpack(">3f", raw[12:24]) != ((0.0, 0.0, 0.0) if idx == 7 else (0.0, 0.0, -200.0)):
                    raise ValueError("Sonic Samurai type-0x58 local attachment changed")
    for idx, (power, sep, mode, pitch, repeat) in EXPECTED_POWER.items():
        raw = dol.read(REACTION_TABLE + idx * 24, 24)
        got_power, got_sep = struct.unpack(">2H", raw[:4])
        got_mode = struct.unpack_from(">b", raw, 0x0E)[0]
        got_pitch = struct.unpack_from(">b", raw, 0x15)[0]
        got_repeat = raw[0x16]
        if (got_power, got_sep, got_mode, got_pitch, got_repeat) != (power, sep, mode, pitch, repeat):
            raise ValueError(f"Sonic Samurai reaction row {idx} changed")


def source_lines(*, native_walk=DEFAULT_NATIVE_WALK, source_walk=DEFAULT_SOURCE_WALK):
    if not (1.0 < native_walk < 8.0 and 4.0 < source_walk < 30.0):
        raise ValueError("Sonic Samurai walk conversion operands")
    scale = native_walk / source_walk
    dash_speed = 100.0 * scale
    strike_speed = 50.0 * scale
    def fmt(v):
        return f"{v:.9g}"
    lines = [
        "# Sonic Samurai source routes: B Shinkuu Giri, close-B Onsoku Nitoryu chain, X Onsoku Musou Ken.",
        "# Clips, shapes, reaction rows, stock and slash endpoints are source operands; native",
        "# tick windows, movement conversion and repeated-hit limits are authored conversions.",
        "pose-segment=shinkuu-giri|0|3:0|0",
        "pose-segment=shinkuu-giri|20|3:11|0",
        "pose-segment=shinkuu-giri|39|3:22|0",
        "move=shinkuu-giri|b|5|grounded|62|3:0",
        "release=shinkuu-giri|25|shot-stock|1|shinkuu-giri",
        "reaction-mode=shinkuu-giri|2",
        "reaction-offset=shinkuu-giri|0|24",
        "slash-arc=shinkuu-giri|20|33|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "slash-arc=shinkuu-giri|20|33|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "pose-segment=shinkuu-giri-air|0|3:0|0",
        "pose-segment=shinkuu-giri-air|20|3:11|0",
        "pose-segment=shinkuu-giri-air|39|3:22|0",
        "move=shinkuu-giri-air|b|4|airborne|62|3:0",
        "release=shinkuu-giri-air|25|shot-stock|1|shinkuu-giri",
        "reaction-mode=shinkuu-giri-air|2",
        "reaction-offset=shinkuu-giri-air|0|24",
        "slash-arc=shinkuu-giri-air|20|33|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "slash-arc=shinkuu-giri-air|20|33|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "stock=shot-stock|5|300",
        "stock-clock=shot-stock|add-on-debit",
        "projectile=shinkuu-giri|shuriken|1|20|0|0|0|20|600|30|stop-on-stage",
        "projectile-speed-ramp=shinkuu-giri|4|80",
        "guidance=shinkuu-giri|tracking|0.013089969|600",
        "projectile-heading-record=shinkuu-giri|3|100",
        "origin=shinkuu-giri|1|0|50|150|fixed",
        "launch-heading=shinkuu-giri|socket",
        # Close-B neutral chain 3:0..3:2; the source plan listens for a
        # press after a hit to chain the next Nitoryu strike.
        "combo-next-hit=opening-slash|nitoryu-2|19",
        "move-approach=opening-slash|1|20|" + fmt(strike_speed) + "|150|14.0625",
        "slash-arc=opening-slash|9|18|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "move=nitoryu-2|b|19|grounded|58|1:2",
        "chain-only=nitoryu-2",
        "range=nitoryu-2|1000",
        "move-approach=nitoryu-2|1|20|" + fmt(strike_speed) + "|150|14.0625",
        "melee=nitoryu-2|17|22|185|40|60|80|30",
        "reaction-mode=nitoryu-2|4",
        "reaction-offset=nitoryu-2|0|24",
        "combo-next-hit=nitoryu-2|nitoryu-3|27",
        "slash-arc=nitoryu-2|10|26|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "move=nitoryu-3|b|18|grounded|78|1:3",
        "chain-only=nitoryu-3",
        "range=nitoryu-3|1000",
        "move-approach=nitoryu-3|1|20|" + fmt(strike_speed) + "|150|14.0625",
        "melee=nitoryu-3|22|30|185|40|60|80|30",
        "melee-window=nitoryu-3|38|44|185|40|60|80|30",
        "reaction-mode=nitoryu-3|4",
        "reaction-offset=nitoryu-3|0|24",
        "slash-arc=nitoryu-3|10|26|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "slash-arc=nitoryu-3|34|42|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        # Choices 3..8 feed the separate landing/air/step close-B plans;
        # the grounded near chain ends at choice 2.
        # X grounded and airborne source routes. The source plan runs
        # special_0/1/2 (or 3/4/5 airborne), fires the placed swing and
        # trail at the frame-4 signal, then thrusts at 100 for 20 ticks
        # before a 0.5 share / 0.9 damping rest. The placed swing is
        # approximated with one centered group-7 sphere window during the
        # first ten ticks and its reaction row 19.
        "move=x-musou|x|30|grounded|120|4:0",
        "pose-segment=x-musou|0|4:0|0",
        "pose-segment=x-musou|21|4:1|0",
        "pose-segment=x-musou|78|4:2|0",
        "melee-sphere=x-musou|25|34|220|40|100|80",
        "reaction-mode=x-musou|4",
        "reaction-offset=x-musou|0|64",
        f"move-drive=x-musou|28|20|30|{fmt(dash_speed)}|{fmt(dash_speed)}|0.9",
        "move-drive-decay-share=x-musou|0.5",
        "slash-arc=x-musou|25|39|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0",
        "slash-arc=x-musou|25|39|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0",
        "move=x-musou-air|x|29|airborne|120|4:3",
        "pose-segment=x-musou-air|0|4:3|0",
        "pose-segment=x-musou-air|21|4:4|0",
        "pose-segment=x-musou-air|78|4:2|0",
        "melee-sphere=x-musou-air|25|34|220|40|100|80",
        "reaction-mode=x-musou-air|4",
        "reaction-offset=x-musou-air|0|64",
        f"move-drive=x-musou-air|28|20|30|{fmt(dash_speed)}|{fmt(dash_speed)}|0.9",
        "move-drive-decay-share=x-musou-air|0.5",
        "slash-arc=x-musou-air|25|39|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0",
        "slash-arc=x-musou-air|25|39|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0",
    ]
    return lines


def verify_statistics(member):
    data, _ = member.read(0, 0x200)
    if len(data) < 0x158:
        raise ValueError("Sonic Samurai statistics extent changed")
    for offset, expected in ((0x80, 5500.0), (0x140, 1000.0), (0x144, 1000.0),
                             (0x148, 1000.0), (0x14c, 1000.0), (0x150, 1000.0),
                             (0x154, 1000.0)):
        got = struct.unpack_from(">f", data, offset)[0]
        if got != expected:
            raise ValueError(f"Sonic Samurai range statistic at {offset:#x} changed")


def bind(dol, member, gameplay, clips, timing, *, pace=None):
    verify_dol(dol)
    verify_programs(dol, clips)
    verify_collision(dol, member)
    verify_statistics(member)
    by_clip = {(g, c): at for g, c, at in clips}
    by_offset = {t["archive_offset"]: t for t in timing}
    for key, end in EXPECTED_CLIPS.items():
        t = by_offset.get(by_clip[key])
        if not t or t.get("authored_end_frames") != [end] or t.get("strict_metadata_refusals"):
            raise ValueError(f"Sonic Samurai clip metadata changed for {key[0]}:{key[1]}")
    if pace:
        native_walk = pace.get("native_units_per_tick_x100", 0) / 100.0
        source_walk = pace.get("source_value", 0)
    else:
        native_walk, source_walk = DEFAULT_NATIVE_WALK, DEFAULT_SOURCE_WALK
    lines = source_lines(native_walk=native_walk, source_walk=source_walk)
    text = gameplay.decode("ascii") if isinstance(gameplay, (bytes, bytearray)) else str(gameplay)
    rows = text.splitlines()
    out = []
    replaced_move = replaced_melee = replaced_range = False
    for row in rows:
        if row.startswith("move=opening-slash|"):
            row = "move=opening-slash|b|20|grounded|56|1:1"
            replaced_move = True
        elif row.startswith("melee=opening-slash|"):
            row = "melee=opening-slash|11|16|185|40|60|80|30"
            replaced_melee = True
        elif row.startswith("range=opening-slash|"):
            row = "range=opening-slash|1000"
            replaced_range = True
        out.append(row)
    if not replaced_move or not replaced_melee:
        raise ValueError("Sonic Samurai source binding needs the authored opening-slash row")
    if not replaced_range:
        out.append("range=opening-slash|1000")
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
            raise ValueError(f"duplicate Sonic Samurai declaration: {line}")
        out.append(line); existing.add(line)
    return ("\n".join(out) + "\n").encode("ascii")
