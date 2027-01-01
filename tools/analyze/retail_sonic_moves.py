"""Source-verified Sonic Samurai move declarations for the portable profile.

Reads the GG4E08 DOL tables, Sonic's local motion descriptors and member
collision bank read-only. It emits portable profile rows only after the exact
programs, clips, reaction rows, projectile tables and slash-arc rows agree.
No original actor or VM is executed.
"""
from hashlib import sha256
import struct

from tools.analyze.gred_animation_controller import HELD_BLEND_HANDLERS, decode_program, signed_table
from tools.analyze.capsule_strikes import SamuraiStrikes, air_steps, driven_steps, samurai_shot
from tools.analyze.capsule_effects import placed_ring
from tools.analyze.lane_descriptors import descriptor_lanes
from tools.analyze import retail_air_dash
from tools.analyze.retail_action_selector import normal_choice
from tools.analyze.retail_camera_shots import duel_group
from tools.analyze.retail_dash import root_speeds
from tools.analyze.retail_dragon_art import EFFECT_BLOCKS, record_receipts
from tools.analyze.retail_projectile_sfx import tone_candidate
from tools.analyze.retail_swing import flight_rows, push_rows, sequence_hits, stage_body_rows, swing_rows
from tools.extract.battle_initial_target import SOURCE_SHA256

MODEL = 0x0703
PROGRAM_ROOT = 0x8034DB00
DESCRIPTOR_ROOT = 0x8034E1C0
COLLISION_BYTES = 7840
MOTION_SHA256 = "71537d93529a6ed9d8c8b8692b6e0e8224388f68ef581ca1ff0ef0099d2b7431"
COLLISION_SHA256 = "83652e07cecf4ef1c4531d3419b27756ed1b0818f6d740862001e66412228e2f"
REACTION_TABLE = 0x8034D8F0
PROJECTILE_TYPE_A = 0x8031EA50
PROJECTILE_TYPE_B = 0x8031E978
SLASH_TABLE = 0x802C81F8
PLACED_SWING = 0x803501E0
BODY_SHA256 = "2eaecc827f54ea98ea0b59e09940f4ed04cbc1a4280b1492426387b122ba272a"
SWING_SOUND = 183
WAVE_SOUND = 184
TONE_DIGESTS = {
    SWING_SOUND: "dd5e3ab68f1f1809e274737f8a08dc70a19bf0a33cb9428ffb788988a11c526e",
    WAVE_SOUND: "c3d251bc9ebabaa4f35c571970f0d4e24634cb92db61f9e98b1b187f12077fe2",
}

DEFAULT_NATIVE_WALK = 4.58
DEFAULT_SOURCE_WALK = 11.0
CHAIN_STRIKES = (
    ("0a0100ff", "0103000000000000", "0200000000000000", "0328010000000000",
     "00020009", "11000100", "00020013", "02ffffff00000000", "11000400", "0001ffff"),
    ("0a0200ff", "0103010000000000", "0200000000000000", "0328010000000000",
     "0002000a", "11000100", "0002001b", "02ffffff00000000", "11000400", "0001ffff"),
    ("0a037fff", "0103020000000000", "0200000000000000", "0328010000000000",
     "0002000a", "11000100", "0002001b", "032801000000ffff", "11000400", "00020022",
     "11000200", "0002002b", "02ffff0000000000", "030000000000ffff", "11000400", "0001ffff"),
)
AIR_STRIKE = (
    "0a0400ff", "0103030105000000", "0200000000000000", "0300010000000040",
    "00020002", "02ff010000000000", "00020008", "11000200", "00020011", "11000400",
    "00020015", "031001000000ffff", "00020016", "11000100", "00020022", "03ff00000000ffff",
    "11000400", "0000ffff", "01000e010f000000", "02ffff0000000000", "0001000f")
LANDING_STRIKE = (
    "0a0500ff", "0103040000000000", "0200000000000000", "0328010000000000",
    "00020006", "11000200", "0002000c", "030000000000ffff", "00020011",
    "03fe00000000ffff", "00020013", "11000400", "0002001d", "02ffff0000000000", "0001ffff")

EXPECTED_CLIPS = {
    (3, 0): 11.0, (3, 11): 19.0, (3, 22): 23.0,
    (1, 1): 56.0, (1, 2): 58.0, (1, 3): 78.0,
    (1, 6): 45.0, (1, 14): 48.0, (1, 18): 72.0,
    (0, 2): 40.0, (0, 3): 40.0, (0, 4): 40.0, (0, 5): 40.0,
    (0, 9): 24.0, (0, 24): 1.0,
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


def rush_camera(dol):
    """The selected X rows install both lanes. Both rest exits clear those bits."""
    if (dol.read(0x80164F40, 4, "text") != bytes.fromhex("3880000d") or
            dol.read(0x8034D8E0, 4) != struct.pack(">I", 0x8034D878) or
            dol.read(0x8034D878, 24) != bytes.fromhex("2c0302002c0302022d0302032c0302012d0302042c030200") or
            sha256(dol.read(0x8006A104, 0x2CC, "text")).hexdigest() !=
            "476ca1cbad57dc6ad22dbe4c919646740f7d517f813bcc9f7da70ccb7474253f" or
            any(dol.read(a, 12, "text") != bytes.fromhex("801f05e05400003a901f05e0")
                for a in (0x80165110, 0x80165150))):
        raise ValueError("Sonic Samurai camera request changed")
    camera = duel_group(dol, 13)
    if (camera["choices"] != [26, 26, 27, 27] or
            [(s["pitch"], s["start"]) for s in camera["shots"]] != [(-2048, 12288), (-2048, -12288)]):
        raise ValueError("Sonic Samurai camera angles changed")
    return camera


def bind_rush_camera(dol, gameplay):
    camera = rush_camera(dol)
    rows = gameplay.splitlines()
    if any(r.startswith(b"rush-hit-camera=") for r in rows):
        raise ValueError("duplicate Sonic Samurai camera binding")
    if not all(sum(r.startswith(prefix) for r in rows) == 1 for prefix in
               (b"camera-body=", b"target-anchor=", b"camera-follow=")):
        return gameplay, camera
    shots = {s["index"]: s for s in camera["shots"]}
    angles = [shots[index]["start"] for index in camera["choices"]]
    fields = (camera["default_ticks"], camera["reach_factor"], shots[26]["pitch"], *angles)
    for move in ("x-musou", "x-musou-air"):
        if sum(r.startswith(f"rush-aim={move}|".encode("ascii")) for r in rows) != 1:
            raise ValueError("missing or ambiguous Sonic Samurai camera owner")
        rows.append((f"rush-hit-camera={move}|"+"|".join(map(str, fields))).encode("ascii"))
    camera["native_camera_bound"] = True
    return b"\n".join(rows)+b"\n", camera


def battle_pool_layout(dol):
    """8002850C selects row zero. Capacity is shared across the scene."""
    row = struct.unpack(">8b8H", dol.read(0x802DA670, 24))
    widths = struct.unpack(">8H", dol.read(0x802DA660, 16))
    if (dol.read(0x80028500, 4, "text") != bytes.fromhex("38a00000") or
            row[3:5] != (3, 4) or widths[3:5] != (0x2e4, 0x1c0) or row[11:13] != (512, 384)):
        raise ValueError("Sonic Samurai battle pool layout changed")
    return {"carrier_cells": row[11], "carrier_bytes": widths[3],
            "shape_cells": row[12], "shape_bytes": widths[4]}


def verify_dol(dol):
    if dol.sha256 != SOURCE_SHA256:
        raise ValueError("Sonic Samurai source DOL mismatch")
    # Push role: 0/0, 0/2, reversed 2/0 and 2/2. The high bit of
    # +1DD is published only for a successful pair with +CC's owner.
    if (dol.read(0x80056450, 16, "text") != bytes.fromhex("809f04acc0040098d01f0208d01f0204") or
            dol.read(0x802CFEFC, 19) != bytes.fromhex("000102030409ffff81ff05ffffffffff828506") or
            dol.read(0x802CFED4, 28) != struct.pack(">7I", 0x80032F3C, 0x80032FF8, 0x80033494, 0x80033624,
                                                    0x80033C9C, 0x8003412C, 0x80034C44) or
            dol.read(0x802CFF98, 12) != struct.pack(">3I", 0x8003A0C8, 0x8003A0CC, 0x8003A260) or
            dol.read(0x80437004, 4) != struct.pack(">f", .1) or dol.read(0x80436FE0, 8) != struct.pack(">d", .001) or
            dol.read(0x80436FF0, 8) != struct.pack(">ff", .002, -.002) or
            dol.read(0x80436F90, 4) != struct.pack(">f", 50000)):
        raise ValueError("Sonic Samurai solid pair dispatch or weights changed")
    if (dol.read(0x80437034, 8) != struct.pack(">2f", -7500, 7500) or
            dol.read(0x80436F70, 4) != struct.pack(">f", -.5) or
            dol.read(0x80436FF8, 12) != struct.pack(">3f", 250, 500, 980)):
        raise ValueError("Sonic Samurai stage body limits changed")
    # Capsule land.toml: non-sliding entry and the two landing lanes.
    # Choice 7 dispatches before the lower program writes its new stance.
    if (dol.read(0x8034D688+8, 4) != struct.pack(">I", 4) or
            dol.read(0x8034D688+0x11, 1) != b"\0" or
            dol.read(0x8034D7A0+7*2, 2) != b"\x08\x08" or
            dol.read(0x802D3300+7*4, 4) != struct.pack(">I", 0x80059574) or
            dol.read(0x802D36A8+8*4, 4) != struct.pack(">I", 0x800601D0) or
            dol.read(0x802D37A8+8*4, 4) != struct.pack(">I", 0x80060228) or
            dol.read(0x8033ED20, 12) != struct.pack(">3I", 0x80148DC4, 0x80148EA8, 0x80148F4C)):
        raise ValueError("Sonic Samurai landing or driven strike dispatch changed")
    # 80069FE0 flat selector, group 1. These are raw source contexts;
    # the native movement controller cannot yet supply every predicate.
    if (dol.read(0x8034D688+0xb9, 1) != b"\x00" or
            dol.read(0x8034D8D8+4, 4) != struct.pack(">I", 0x8034D860) or
            list(struct.iter_unpack(">4B", dol.read(0x8034D860, 24))) !=
            [(44, 3, 1, 0), (44, 3, 1, 2), (45, 3, 1, 3),
             (44, 3, 1, 1), (45, 3, 1, 4), (44, 3, 1, 0)] or
            struct.unpack(">5I", dol.read(0x8034D544, 20)) !=
            (0x801646D8, 0x80164728, 0x80164750, 0x80164700, 0x80164700) or
            dol.read(0x8034D56C, 24) != struct.pack(">II4f", 3, 20, 150, .25, .92, .95) or
            dol.read(0x8034D584, 20) != struct.pack(">I4f", 4, 150, .05, .95, .5)):
        raise ValueError("Sonic Samurai close-B contexts or seeds changed")
    # The transition callbacks try attacks before another movement
    # request. Boost and ordinary air use the same three attack owners.
    # 8006B100 tests +840 for boost, +83C in air, +838 on the ground.
    if (dol.read(0x8034D538, 12) != struct.pack(">3I", 0x801487C4, 0x80164664, 0x80164B10) or
            dol.read(0x8034D5A8, 20) != struct.pack(">I", 0x80164B4C)*5 or
            dol.read(0x800563A8, 12, "text") != bytes.fromhex("807f04acc0030148d01f087c") or
            dol.read(0x80055EA0, 24, "text") != bytes.fromhex("c0030874d0030838c0030878d003083cc003087cd0030840") or
            dol.read(0x80437670, 8) != struct.pack(">2f", 1, .25) or
            dol.read(0x8034D688+0xB8, 3) != bytes((1, 0, 0)) or
            dol.read(0x802D3300+5*4, 16) != struct.pack(">4I", 0x8005940C, 0x800594A8, 0x80059574, 0x800595E4) or
            dol.read(0x802D3300+15*4, 12) != struct.pack(">3I", 0x8005970C, 0x8005974C, 0x800597BC) or
            dol.read(0x8034D7A0+15*2, 6) != bytes((16, 16, 17, 17, 18, 18)) or
            dol.read(0x802D37A8+16*4, 12) != struct.pack(">3I", 0x80061338, 0x80061560, 0x800617E4)):
        raise ValueError("Sonic Samurai boost attack dispatch changed")
    # The four US handlers differ from the generic plan in drive and timer order.
    if (sha256(dol.read(0x801647A0, 0x370, "text")).hexdigest() !=
            "aca34e2b3a25f87bf32b7e74866ad60cc1098c3c4c2703daa04efae87f088aa9" or
            dol.read(0x8034D598, 16) != struct.pack(">4I", 0x801647A0, 0x80164878, 0x80164968, 0x80164A14) or
            dol.read(0x8043A988, 32) != struct.pack(">8f", 60, -1, 0, 20, 500, 40, .15, .98)):
        raise ValueError("Sonic Samurai step strike dispatch or operands changed")
    if (dol.read(0x8033ED2C, 16) != struct.pack(">4I", 0x801491C8, 0x80149318, 0x80149484, 0x801495BC) or
            dol.read(0x802D0D84+4, 4) != struct.pack(">I", 0x8004A00C) or
            any(dol.read(0x802D0DA0+4*op, 4) != struct.pack(">I", handler) for op, handler in
                ((1, 0x8004C298), (2, 0x8004C424), (3, 0x8004C488), (10, 0x8004C6B4), (17, 0x8004CCCC))) or
            dol.read(0x8005639C, 12, "text") != bytes.fromhex("807f04acc0030144d01f0878") or
            dol.read(0x80055E48, 12, "text") != bytes.fromhex("808304acc004007cd0030680") or
            dol.read(0x80055DEC, 20, "text") != bytes.fromhex("808304b0c02300b4c004004cec000072d0030668") or
            dol.read(0x8034D688+0x4C, 4) != struct.pack(">f", 175) or
            dol.read(0x8034D688+0x10, 1) != b"\x03" or
            dol.read(0x8043A374, 20) != struct.pack(">5f", 0, 1, -1, 3, 60) or
            dol.read(0x804376D8, 4) != struct.pack(">f", .9) or
            dol.read(0x8034D518+4, 16) != struct.pack(">4I", 0x801644C8, 0x801644F4, 0x80164520, 0x80164564)):
        raise ValueError("Sonic Samurai air strike dispatch, pitch or timing changed")
    if (struct.unpack(">4b3fh2b", dol.read(PLACED_SWING, 20)) != (1, 7, 10, 1, 0, 0, 0, SWING_SOUND, 1, 0)
            or struct.unpack(">4I", dol.read(0x80350280, 16)) != (0x8016C97C, 0x8016CA94, 0x8016CBDC, 0x8016CC04)
            or dol.read(0x8034D518+6*4, 4) != struct.pack(">I", 0x801645BC)
            or dol.read(0x801645C4, 8, "text") != bytes.fromhex("3880000038a00000")
            or dol.read(0x802D0074, 4) != struct.pack(">I", 0x8002E56C)
            or dol.read(0x800294A0, 4, "text") != bytes.fromhex("38600008")
            or dol.read(0x8043AC38, 4) != bytes(4)):
        raise ValueError("Sonic Samurai placed swing dispatch changed")
    # 80088D98 clears the class-3 cell, including +89. Bucket 8 plus
    # the owner slot selects a non-body tag. 8008AC80 therefore binds
    # the shape to the child matrix at +114. 80047F60 flags 0x50 select
    # joint zero's axes, the child's origin, and the copied scale.
    battle_pool_layout(dol)
    if (dol.read(0x802DA708, 8) != b"\x10"*8 or
            dol.read(0x802DA740, 4) != struct.pack(">I", 0x8003A5E4) or
            dol.read(0x8016C988, 4, "text") != bytes.fromhex("3c808004") or
            dol.read(0x8016C9B4, 4, "text") != bytes.fromhex("38047f60") or
            dol.read(0x8016C9D8, 12, "text") != bytes.fromhex("386000503c004330987e0084")):
        raise ValueError("Sonic Samurai placed swing matrix binding changed")
    if (dol.read(0x8034D558, 20) != struct.pack(">I4f", 0, 150, .05, .92, .8)
            or dol.read(0x8034D688+0x54, 4) != struct.pack(">f", 50)
            or dol.read(0x8043A390, 4) != struct.pack(">f", 1/16)
            or dol.read(0x8043A978, 4) != struct.pack(">f", .9)
            or dol.read(0x8043A994, 4) != struct.pack(">f", 20)
            or dol.read(0x8043A9A8, 28) != struct.pack(">4fdf", .95, 100, 1, 30, .5, 3)):
        raise ValueError("Sonic Samurai strike or rush operands changed")
    # The X handler uses the ordinary horizontal aim gate (+880), then
    # C0/record 1 pitch for the twenty following visits. The entry request
    # overrides both clip descriptors with a six-tick held blend.
    if (dol.read(0x8034D5BC, 24) != struct.pack(">6I", 0x80164B9C, 0x80164CE0, 0x80164DAC,
                                               0x80164E8C, 0x80164F98, 0x801650A8) or
            dol.read(0x800563B4, 12, "text") != bytes.fromhex("807f04acc003014cd01f0880") or
            dol.read(0x8043A9C4, 4) != struct.pack(">f", 4)):
        raise ValueError("Sonic Samurai rush table, range source or recovery changed")
    # The thrust mark requests a kind-0 ground pulse, clears the travel
    # timer and requests channel 1, curve 17. 80006284 reads RGB only.
    if (dol.read(0x80164E40, 4, "text") != bytes.fromhex("38800000") or
            dol.read(0x80164E6C, 8, "text") != bytes.fromhex("38800011d01f080c") or
            dol.read(0x80436A20, 4) != bytes(4) or
            dol.read(0x802C3770+17*4, 4) != struct.pack(">I", 0x802C3680) or
            dol.read(0x802C3680, 24) != struct.pack(">fIIfII", 0, 0xffffffff, 0, 30, 0, 0xf0000000)):
        raise ValueError("Sonic Samurai thrust presentation changed")
    if (dol.read(0x80164E54, 12, "text") != bytes.fromhex("a81f027260000004b01f0272") or
            dol.read(0x80165054, 12, "text") != bytes.fromhex("a81f0272540007b8b01f0272")):
        raise ValueError("Sonic Samurai rush solid-role mask changed")
    for at, size, digest in (
            (0x80055568, 0x124, "4ef4d2db70068dec76e280773b3d58c546452599966914bffd4f8cbaf56472c7"),
            (0x8005685C, 0xA4, "9ad43b6e8ed1d405fa3c2e0fc0803871f93353c6ebf6f7ae7585d07211bf41a6"),
            (0x80059068, 0xD0, "ea22383e1d48094534b9c882b22400b794423bdea5657be04bcfab050da3716c"),
            (0x80059574, 0x70, "374994791cd3709a3021d2ac83a5bdc71914553c5d126dfe7406a9db1fc5d035"),
            (0x8005940C, 0x9C, "db575ee39441d3596dc70d3be2fc9833b0b186ef76ed0b94843a1f0df68aa285"),
            (0x800594A8, 0xCC, "ecdc678ffc7d7079142f43d1153591fc0f548d21835ec8ad170fae0b36cf2963"),
            (0x800595E4, 0xAC, "161691e5a8be77022b7c4b1660ad9444cc657a1e40b723b005c69853bf62a395"),
            (0x8005970C, 0x40, "3fc622e42daef4a8aed65e620cfcc83d80d3d63074e7ce7f9f42b9248d20ef48"),
            (0x8005974C, 0x70, "d5ab1f6d216b1e3770f45183021a8d2c624ad739f2a21c5867e66dabe76a865a"),
            (0x800597BC, 0x70, "28a987c30f154e0d722dd5fa8e4e0bf52e40be1b9b6478530b06ea8a064a9cf6"),
            (0x80069A88, 0x88, "c7859e78b66a2dc8fae3d67fa0fe35809f941b7da353bb344b4d60173beb8c0d"),
            (0x80069B10, 0x88, "d314cddf30ff9cec52d98556ec16a0051b206c441c685e0e3db0eace3e1e113f"),
            (0x80069B98, 0x58, "b1b819b1e9ff72f8e8154ac586bd3b362690f2fd099e3eb2ae73f0cc40e025cc"),
            (0x80069DD0, 0xD4, "d47e5fab253284676c8062bab436402e6ba6e75cfcc3e3df2c8b86b1ead76830"),
            (0x8005F3A0, 0x1B4, "48380c2802c9f622c2eb320f13c6e3f519a408292889382f4ec1bf9bd550cc7d"),
            (0x8005F578, 0xAC, "522d3b0e1f73f9ac6e1d2dc72847de1a000a0cff62a57a12564768365066846f"),
            (0x800677B0, 0x220, "09ab80886742547a9862056d729a3b23984007549f8cd636ea2d5cf3e63bf246"),
            (0x80069EA4, 0x13C, "8b0efdb5a565ee7ef2266109d0ee51d37118bcebb03821f06b9418cadaeac9d7"),
            (0x800B22F4, 0x128, "92839d39a3dc0dbb8c3adfd4de5404009199c1766339d20a45020060f767eba7"),
            (0x800B2924, 0xC4, "aede23fb138ba52df9b93ed195ec51725997a37f04f26090ab8fc949ba238d60"),
            (0x800601D0, 0x58, "deb4a3653c8119e72e493466b78d0b45508bbc003d4ab30c5982ed29e729fe5c"),
            (0x80065E64, 0x4C, "639d986cce7856b16e4cc71c6a88e2b20df50b7561a816f3e90805d96f37281f"),
            (0x800699D8, 0xB0, "c809fe8851e308079759e95d7cb982414ac6399dae30d964ee36ee00f0ba07fd"),
            (0x8006A474, 0x80, "254ebfce2f18acfac6e7f3ba7fc926366c46d18bb2a1552513a0be08218b95ac"),
            (0x800670DC, 0x234, "6c6a07dc509880f833baaa6e15c2115ba88791863783bf67d314910f4a856c22"),
            (0x8005FAF0, 0x314, "c0b779ce414959e90194cd49da7613628ad1ccc06db304cbd2d8a181b53a7afa"),
            (0x8005FECC, 0x304, "32a4f703f32fac7eae3625b95009e0d9cabddbc9241e68c7d8eee1eb174220ff"),
            (0x80060228, 0x154, "6aea155fb310e59309a9ded7745296119e2933376552ba2331cdcd0973b289cf"),
            (0x80060C48, 0x27C, "0187c6be5f95916daca098167b7860ace74faf6e5da9aea78fb30909e8b45d5f"),
            (0x80060EC4, 0x474, "ce020c97ce52169fb0e89f3d96b6b79de210e5e8b66f4e36407283225bf3fc16"),
            (0x80069FE0, 0x124, "f8d9d9dfd94953141d97db2e49ced5c0525a95ef5154c2f2d2fb3771d61e9b26"),
            (0x8006AE60, 0x5F0, "6b725b93ac0755d146b4a67fe61ec81127d98afccc77ca5c3fcd990fa199b50a"),
            (0x80164664, 0xEC, "41645629319cdb9e37efaa49bfad0af5b2bd4db009ce1256c5ff3851494fe97d"),
            (0x80164750, 0x3C0, "5b9734dfd3d4a43d96728c621a1a5a4a5568058f89149097e37a9cb18382b495"),
            # Mode zero clears the lane blend byte tested by the shared
            # ground/landing aligner. Its timer starts after clip selection.
            (0x8004871C, 0xD0, "ed37e8d151614f6a73f92005849ef40d58ee6dd328e75914c862c4c6c9db29e4"),
            (0x80148D74, 0x404, "30bde295c70f5e57d6f4212787dda4fa8a5967d955e6ec6358971bdd511b47a7"),
            (0x80149178, 0x590, "9573463c88f8897bbd506949bc65336d9cea74af00ea91371cbcc3c76cf4557b"),
            (0x8006E514, 0x1B0, "043a6671f55c6816839f31bd536d3d3f7b4990db52b31cf49c3c349db9d5b468"),
            (0x800668CC, 0x8C, "8cb407e3925383ed315b08b33eb97609685e1090cd7e1ec530a99e281bb8c613"),
            (0x80067310, 0x148, "cc123f004b6498c9df6beec59bfa70edc543dc2aa6981074c40be0f27f713a54"),
            (0x80068030, 0xA4, "62727691b8e6edb70b8260d660b2d3587900c5309c58a924ab411265b1b797e6"),
            (0x8006660C, 0xBC, "0805ebaf566c682fe0604a684e4de825f78cdc1cbafc9ceea69d1de44bbb9004"),
            (0x800061A8, 0x90, "f1a0941aa2ce27962b30db6375917ea93462b874ba38df979c2d67d4cbbce865"),
            (0x80006284, 0x250, "0a500f1d0852bb5e754b1f1f742e1e4db3fba8d7162831e4c45d11882b52d429"),
            (0x801487C4, 0x5B0, "19539b8d03a8d0ccade359dc0ed2b06e5a3e02931c6c8a154c82b6c68b4999e3"),
            *HELD_BLEND_HANDLERS,
            (0x8004C050, 0x248, "1161d002aab162ea3506cd8a088d941fb362861f51cfae3f35ac6b57547d3ab0"),
            (0x8004C424, 0x64, "be8ac95c75902d94a0afcbb214ac797ca8f501e0676336d015a424da509cc839"),
            (0x8004C488, 0x54, "f0408efcd1b500c334e09862a1a4f0209c4aab0205b2184750565a043cbe6eb3"),
            (0x8004C6B4, 0xA8, "1d5f88373d984b7b7afb6a80147ec28f2e39ae3061fce32f4b0a47cd47f5a4a3"),
            (0x8004CCCC, 0x58, "6ed967fd7d7449d37ebbd4ea457d5f99b9e4237ddd6be4dd5014d2d201f5f1b8"),
            (0x8006D144, 0x64, "9192553250e34d5b4747df230f7eea747fbdeaa373bdf5436c086e45021c8707"),
            (0x800669D0, 0x60, "69f451585b1f653484e6dc9b7daa50eac754d1b0af9c07fb7bbd3e46cb3d63f1"),
            (0x80066A30, 0x90, "04067a35ffbcd87ad1127ca2d980b63d26e9c05ffb80941604d1a31ddb44a68f"),
            (0x80164B10, 0x8C, "5c9129ba52d61613b01747a7d674f21cd6d62396177009aed0b79cbfe489081d"),
            (0x80164B9C, 0x5E8, "18e426149df4970979d39ae40e98cf3f76f519a77439ed9d44c84b0cf13bef49"),
            (0x80066838, 0x94, "c78ea72055e3f72c69bc19d9db2f1268122b947bb384c1aac9d4c803428716fe"),
            (0x8016C7EC, 0x438, "97c4ee1e2e18297d8fe96708a2dd0b0a5ba7893d649b39e24b2417a7bc0f14bf"),
            (0x8002E53C, 0xDC, "e4f8cb4a559f5ded5c9a513ec65ef60ed33ecf15540d0cc231946fce1ee58409"),
            (0x8002D35C, 0x230, "00140178bfbc1b8045e667ea10990ca28bee61ff1f64a27caac64fd0960242c0"),
            (0x8002CDA4, 0xA0, "2dcecd916811217d411f21faca6a1ca97774fa3c65c5f3756bf92d230096a693"),
            (0x80030348, 0x68, "f62cba36d6df88ce783e1e82fd2628e345b770b4ac2d5920804dc90ee53eecb1"),
            (0x80030420, 0x70, "0b3b1b648904f004144f6b2033d7c2dcdf31cea5eb79c457d76d70caf500ad31"),
            (0x80032F3C, 0xBC, "c913c79d4c4abb19b72ccfbc43c9764e6dbb6bb9da81e5c07ad9897ed03b6673"),
            (0x80033494, 0x190, "b374712e1f2adb59750285a01e1271b8e24acac458f573e5fe4c0a313d8acd9b"),
            (0x80034C44, 0x98, "8c7964f84cbe3e02271b5022bc98091a70d17442ffd021859a2396ea713e4a57"),
            (0x800358F4, 0x248, "1a6fad5cf55f604a4765a0567567890a16618df3a82dc5e6895829cb6ebc112a"),
            (0x80035CA4, 0x1B4, "eb751ef6a9fc320545b707c87bef69b1e814c6a581ee69033bd92e8b66815461"),
            (0x80038C00, 0x964, "d6806504398834dff05cb8b2febd87579743762e1deb808220dd548fb918c0ed"),
            (0x80039F6C, 0xF0, "ea15e86d0428a669821b13e9d6131da6e5c4947d84970604cea6527186912e23"),
            (0x8003A05C, 0x6C, "556c958bf405c202365a70c5b23b0b6cd24f833ec35514703b8db5bc55ee3a69"),
            (0x8003A260, 0x58, "6f8cf252f6237e52b78b40e508797ccfc2ff65215783cbdf8b67f59154eb0ef0"),
            (0x8003B304, 0xA84, "06a06236e9e610b581fa099742287697a9b2dbae47168ef0a3f5ac1e13f44edc"),
            (0x8002BDA8, 0x130, "bdf309d034f94e72077d789cf3e389939007aecc3a761998e44012e6b03a3fbd"),
            (0x8002CE44, 0x4C, "18b249a49dc819bc3e9d29548241e69cba1aa2a3eced9dc011c807dac7a325bd"),
            (0x8002CE90, 0xF0, "59dfbede2aa96fbce042cfd535cc233fb16df309ad4c7d5f30f8ac50afcb567e"),
            (0x8002CF80, 0x218, "e983f60ae94672202ce930e0db112632eb3ed9b4f6e6a1624e61191e4f760668"),
            (0x8002E1C8, 0xE0, "470b12b4ca9eb8185cec3058d100094f89086e056a23748770ba2a97923e829b"),
            (0x80035E58, 0xF1C, "3b12c61c320b7803115905ddcf9f965e0b0c8e571f59aa31ddbc5af7bb9d4678"),
            (0x80039AEC, 0x134, "34a98991b5f94e53f4d2db6d97ac25b4da1cf082066462ffda3a14ba4e9f1607"),
            (0x80039DA4, 0x1C8, "49211bdef98464db15d88feb784a88e40f3511b5e5c00e8444c3bb299898f66c"),
            (0x8003D6E4, 0x280, "3788a13d2282f6b5ae753eb0d7f29c13289f305f35665a0122ce54e8e1fca7b3"),
            (0x8003ED44, 0x300, "211cfa1a38e24afad3393a624d66655b96ea1a587a0c3d8c86d0ff7351ce6103"),
            (0x8003F320, 0x368, "559b34375add13a9156ac4437abc9633cb1f52dcb53817a21c5b95ca3ee4cb1a"),
            (0x8003FA68, 0x98, "a8447bcc787bb143584b40bf66dde650f1d635c841eb1948b95fb421f8a57c8a"),
            (0x8003FB00, 0x58, "333885e9781b90d779a3a3056c414854cac154f64352ef15cf25aa8fec76b908"),
            (0x8008AB30, 0x150, "9af045cf898354aadd281a64834e3cdde963848553ea25260df7d4f3de9b439b"),
            (0x8008AA40, 0xF0, "48b0c49de83b28a396e02f233ec8298596003ab69f3746744c69ab3acb14d682"),
            (0x80084000, 0xB8, "bd6cd7c06f97c3beecc085fc63a52bb16cd991f35c49f0cca34b562a382a5138"),
            (0x8008997C, 0x118, "3d628d2b7b32b3cd2c7e0816370547898bb863673bd68351246c797720e57eab"),
            (0x80088398, 0x1A4, "d2c90c0a1a2d870ba45ec8f68a55443114dc51e5414310c5f00c7523a253b213"),
            (0x8008853C, 0x400, "4299ed1dd983f3b317f1f39f0ab279489a427a3f3c4d2321e82f37af2a8fc468"),
            (0x80089814, 0x84, "1bb689f99364d17b27d89cf9d15ceb89ffde7be29dc90d4bba30b495975710dd"),
            (0x80088AA0, 0x1A0, "800882bf558ba7e7f9e955e1884be71e0c9aad8870807bf7dc0876f56baaeab6"),
            (0x80088D98, 0xB8, "a134e40d302eb33d6ebc1c3dd371228809562bdc533d833bebf095b19180ab44"),
            (0x80089100, 0x238, "aa8525094a1010f6a9580f8d8d8413754b0204b809fb9f18536f97a640d650e5"),
            (0x80089554, 0x104, "14d54d2183c44456974e44418019670cfd857a373e5baced583924c4c74280df"),
            (0x80047F60, 0x194, "63e188d73b8483af4752211b7c57980e7088179f4a5a410dec7c1ab981f73873"),
            (0x8008AC80, 0x190, "88d16df3bda187ed3cb011269a356a7d0646ca1c946dcd194664a5abf4a317d0"),
            (0x8003A5E4, 0x318, "c061830cbfaee70e83dbbb502a66c10e4d12c4ba053f28695885896a2df7c0c3"),
            (0x80089A94, 0x58, "dcb8bf7edce7313e0e258ee526af82153e5e35eac0987938a42cccc6a270dde4"),
            (0x80089AEC, 0x114, "03e4a562cd8742937f8f85f602f0f3a3a682457f8f5887accc0b15cbf24f4802"),
            (0x8008A2BC, 0x314, "2c811080af75624f6664c00f6e11b229fdb83bea44b41482b53b2ed14d2f0528"),
            (0x8008A65C, 0x3E4, "92fa6953e7aea5fe06460450ea539bf738406dc0632251b89ccba4c973b3adf4"),
            (0x8008AFF0, 0x20, "8ea8cac06c446278fad05cfae1dbe3ee6b3a321f4bfd1168269ce88283bef951"),
            (0x80083244, 0x80, "0d12380007430d1784fc3a5d0183bdd2c9b40b58252868175125d47bbd3e48c4"),
            (0x80083874, 0x260, "c23840ec87ffac5a9781bf853f48d6d127c56575e5556a3a140a72e20ca5b47e"),
            (0x80083AD4, 0xD0, "15edc0cf80125dea119cd052c77b612f22bbd0f8371d90c86159d023a7da5b23"),
            (0x8006C440, 0x58, "3536755d13e7dad05c4305b47c4e69e018fd32ba433fd70452e48518be9d203e"),
            (0x8006C1C8, 0x16C, "bf69f1a5b623461d2dfbe73d170ecfb084db4a11c2a0d8a72443bff2372c1b93"),
            (0x800833A4, 0x48, "85f28ca7cb862de86bb86951ef8894919c7b38b6cb22c7daa1e41fe9330a7cca"),
            (0x8006D228, 0x2F8, "8f327445889bf98aeea156e4537c74762dcbb654690ed62b1bb2d19eb1b87130"),
            (0x80089898, 0xE4, "126a25b8262b9ec16da7e6121fd72318cce3c39faab481f718d2a559307c1299"),
            (0x800101C8, 0x34C, "6b31792975c21d8c783a12814e0e68f17b796ca18686af875e75841a61248c82"),
            (0x800452A0, 0x44, "cda6ef97281052cb1f03422007ce4b07056ec9232342bd6e0c2fd6c07fdd38b8"),
            (0x80088E50, 0x148, "c747b919f60eaad0d8b255db2b1fdc9ecb0bd22cea33c4930d1085dcdf34d3f4"),
            (0x80089D28, 0x18C, "e54aa8c702fe6c4f5d979f078766e3dc158bfe2009b24b036df7c39fb963e45e"),
            (0x8008A010, 0x98, "9e3c48b217073c790b5df5740d4fcd7b829c922cdc1bdd15dbfd406b171a34f1"),
            (0x800FBC64, 0x564, "51a07a3e7f57240b75e2cab2456a5913b7a06067ec5311f693c8e13b47a43696"),
            (0x800FC1C8, 0x40, "2213638b5d56b61c12ca1fd6cf846166d5dd7437f786786e4030ada78b90acbd"),
            (0x800F036C, 0x54, "ef81b5c3d2e79825e2191621107327329cabc6651c9828613801b9f25230712f"),
            (0x8006E1D0, 0x1CC, "1055acf4fe6ad9da444e3457fd877cb32f91bf4cacaf07f5ba28f39664a796ae"),
            (0x8006ED8C, 0x50, "20e4768ce6e7575769348491cb39b43c99f49cf015f958a4e5c8a3ace170bbe3")):
        if sha256(dol.read(at, size, "text")).hexdigest() != digest:
            raise ValueError(f"Sonic Samurai battle handler changed at {at:08X}")
    # Mode 1 accepts incoming travel within 30 degrees. Tiny movement
    # falls back to velocity before the same angle test.
    if dol.read(0x804376B4, 12) != bytes.fromhex("2edbe6fe3fe0c15240000000"):
        raise ValueError("Sonic Samurai projectile warning gate changed")
    # Projectile type-0x36 key 2: speed 20 -> cap 80, ramp 4, lifetime 600.
    # 800FBDC0 dispatches once per visit. Phase 2 only advances to 3;
    # phase 3 returns the carrier. 80083244 tests the incoming root.
    if (dol.read(0x8031EB4C, 20) != struct.pack(">5I", 0x800FBE58, 0x800FC00C, 0x800FC19C, 0x800FC1A8, 0) or
            dol.read(0x80437AEC, 8) != struct.pack(">2f", 750, -1000)):
        raise ValueError("Sonic Samurai wave retirement or stage margins changed")
    if (dol.read(0x801645A0, 4, "text") != struct.pack(">I", 0x38800002) or
            dol.read(0x800FBFF0, 4, "text") != struct.pack(">I", 0x38800000 | WAVE_SOUND) or
            dol.read(0x8006B0D8, 12, "text") != bytes.fromhex("5463103ac01e075838030814") or
            dol.read(0x8006B0F4, 12, "text") != bytes.fromhex("881e07d260000004981e07d2")):
        raise ValueError("Sonic Samurai projectile key or opponent lock gate changed")
    # 801487C4 damps the joint-1 extra X angle before state dispatch.
    # 8006E1AC selects the quarter-turn clamp and 0xC1 selects turn row 1.
    # Group zero is directional. All sectors agree on +581 (standing,
    # moving, stepping, airborne, boost and the final standing alias).
    if (dol.read(0x8034D688+0xB8, 1) != b"\x01" or dol.read(0x8034D8D8, 4) != struct.pack(">I", 0x8034D800) or
            dol.read(0x8034D800, 96) != b"".join(bytes((45 if mode in (3, 4) else 44, 3, 0, mode))*4
                                                 for mode in (0, 1, 2, 3, 4, 0)) or
            dol.read(0x8034D7A0+44*2, 4) != b"\x3d\x00"*2):
        raise ValueError("Sonic Samurai shot movement contexts changed")
    if (dol.read(0x8034D538, 4) != struct.pack(">I", 0x801487C4) or
            dol.read(0x8033ECF8, 20) != struct.pack(">I", 0x80148838)*5 or
            dol.read(0x8033ED0C, 20) != struct.pack(">5I", 0x80148874, 0x80148968, 0x80148AB0,
                                                   0x80148BA0, 0x80148CB0) or
            dol.read(0x8043A370, 32) != struct.pack(">8f", 20, 0, 1, -1, 3, 60, 8, .95) or
            dol.read(0x801487DC, 4, "text") != bytes.fromhex("c002b940") or
            dol.read(0x8043A360, 4) != struct.pack(">f", .9) or
            dol.read(0x804376D8, 4) != struct.pack(">f", .9) or
            dol.read(0x8006E1B4, 4, "text") != bytes.fromhex("38c04000") or
            any(dol.read(site, 8, "text") != bytes.fromhex("388000c138a00001")
                for site in (0x801488F8, 0x801489A0))):
        raise ValueError("Sonic Samurai shot pitch wrapper or aim selector changed")
    # 800FBE58 passes the signed owner team (+88) to 8000726C. Its first
    # material clip is requested by 800086B8 at the selected time.
    if (dol.read(0x800FBF98, 20, "text") != bytes.fromhex("88dc008880630600809c00e07cc60774a8bb0000") or
            sha256(dol.read(0x8000726C, 0xCC, "text")).hexdigest() !=
            "2cd2179ba4d407b0f5e11d39542df2aad38ebee11cbf6f381a459c3c208f3b9f" or
            sha256(dol.read(0x800086B8, 0x8C, "text")).hexdigest() !=
            "73bbbd92c9fb08a6508e0240ad5419c354152291a624d283a0f1c5b120d42c64"):
        raise ValueError("Sonic Samurai projectile material selector changed")
    for site, target in ((0x80164590, 0x8006DBE0), (0x801645A4, 0x800FBC64),
                         (0x800FBFF4, 0x800F036C), (0x8016CB60, 0x800F036C),
                         (0x800294A4, 0x80089A94), (0x800294F0, 0x80089AEC), (0x800294F4, 0x8002BB14),
                         (0x800294C8, 0x80089554), (0x8016C850, 0x80088AA0), (0x80088AF0, 0x80088D98),
                         (0x8002850C, 0x80088398), (0x8008851C, 0x8008853C), (0x80088F78, 0x80089814),
                         (0x8016C9D4, 0x80089100), (0x8016CA38, 0x8008AC80), (0x8003A634, 0x8020B7A8),
                         (0x8002BD9C, 0x8002D35C), (0x8002D510, 0x80030420),
                         (0x8002BBE4, 0x8002CDA4), (0x8002D4C8, 0x80039F6C), (0x8002D4EC, 0x80030348),
                         (0x80149550, 0x800668CC), (0x801649D0, 0x80066838), (0x80164C14, 0x80066838),
                         (0x8002BD98, 0x8002CF80), (0x8002BDA8, 0x8002E1C8), (0x8002C4C0, 0x8002CE44),
                         (0x8002BE14, 0x8003D6E4),
                         (0x8002E278, 0x80035E58), (0x80035EC8, 0x8003FB00), (0x80036C5C, 0x8003ED44),
                         (0x8016CBF0, 0x8008AFF0), (0x8016CC10, 0x80088E50),
                         (0x80058E44, 0x8005685C), (0x80164C74, 0x8020BA78), (0x80164C84, 0x8020BA9C),
                         (0x80164C94, 0x8020BA54), (0x80164C9C, 0x800677B0),
                         (0x80164E60, 0x800B2190), (0x80164E74, 0x800061A8),
                         (0x80164F78, 0x800107A0),
                         (0x80164F80, 0x800B22F4), (0x80165090, 0x800B22F4), (0x8005418C, 0x80006284),
                         (0x8016CA74, 0x8016CA94), (0x8016CAFC, 0x80083244),
                         (0x800FBFAC, 0x8000726C),
                         (0x801488C8, 0x80067310), (0x801488D0, 0x800677B0),
                         (0x801488F0, 0x8006D144), (0x80148900, 0x8006E1AC),
                         (0x80148984, 0x80067310), (0x80148AD0, 0x80067310),
                         (0x80148BF4, 0x80067310), (0x80148A98, 0x800B22F4),
                         (0x80148B84, 0x800B22F4), (0x80148C98, 0x800B22F4),
                         (0x801489A8, 0x8006E1AC), (0x801489B4, 0x8006D144),
                         (0x8006E1BC, 0x8006E1D0), (0x8006E298, 0x800452A0),
                         (0x800FC0E4, 0x80083874), (0x800FC0F8, 0x80083AD4),
                         (0x800FC050, 0x80083244), (0x800FC140, 0x80084170),
                         (0x800FC188, 0x8008AFF0), (0x800FC1B4, 0x80088E50),
                         (0x80083B50, 0x8006C440), (0x8006C454, 0x8006C1C8),
                         (0x80083B58, 0x800833A4), (0x800833D8, 0x8006D228),
                         (0x8006D328, 0x8023C480), (0x8006D3E8, 0x800452A0), (0x8006D410, 0x800452A0),
                         (0x8002945C, 0x8006AE60), (0x80029530, 0x8000BDA4)):
        if dol.read(site, 4, "text") != struct.pack(">I", 0x48000001 | ((target-site) & 0x03fffffc)):
            raise ValueError("Sonic Samurai emission or guided flight call changed")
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
                for g in (0, 2, 3, 4)}

    # Lower-lane writes used by 80069FE0. Check these independently of
    # whether a native landing or dash can actually supply the context.
    for choice, descriptor, clip in ((2, 2, 6), (8, 5, 9), (27, 28, 2), (28, 29, 4),
                                     (29, 30, 3), (30, 31, 5)):
        p = decode_program(dol.read, programs[0][choice], max_commands=12, max_span=80)
        expected = [f"0100{descriptor:02x}0000000000", "02ff000000000000"]
        if choice < 27:
            expected.append("0300000000000200" if choice == 8 else "0300000000000000")
        else:
            expected.extend(("0300000000000020", "0002000e", "0301000000000020",
                             "0002001e", "0303000000000020"))
        expected.append("0001ffff")
        address = signed_table(dol.read, signed_table(dol.read, DESCRIPTOR_ROOT, 16)[0])[descriptor]
        lanes = descriptor_lanes(dol.read, address, 3)["lanes"]
        if (p["status"] != "terminal_wait" or [op["raw"] for op in p["commands"]] != expected or
                any((r["group"], r["index"], r["flags"]) != (0, clip, 1) for r in lanes)):
            raise ValueError(f"Sonic Samurai lower movement program {choice} changed")

    # B-shot: grounded choices 0..2 and airborne duplicates 3..5.
    for choice, clip in enumerate(((3, 0), (3, 11), (3, 22), (3, 0), (3, 11), (3, 22))):
        p = decode_program(dol.read, programs[2][choice], max_commands=24, max_span=96)
        if p["status"] != "terminal_wait" or _clip_of(dol, None, p) != clip:
            raise ValueError(f"Sonic Samurai B-shot program {choice} changed")
        expected = (
            ["0102000105000000", "0201000000000000", "0300000000000040", "08000001", "0001ffff"],
            ["0102010000000000", "0201000000000000", "0300000000000040", "11000300", "08000001",
             "00020005", "11000500", "0002000e", "11000400", "0001ffff"],
            ["0102020000000000", "0201000000000000", "030000000000ffff", "08000001", "0001ffff"],
        )[choice % 3]
        if [op["raw"] for op in p["commands"]] != expected:
            raise ValueError("Sonic Samurai shot blend, waits or events changed")

    # Only 3:0..2 are linked from the grounded opening.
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
        if i < 3:
            table = signed_table(dol.read, DESCRIPTOR_ROOT, 16)[3]
            lane = bytes((1, i+1, 1, 0))
            pair = b"\xff\0\0\0"+lane+bytes(((19, 7, 8)[i], 255, 255, 0))+lane+b"\xff\0\x05\x01"
            if (tuple(c["raw"] for c in p["commands"]) != CHAIN_STRIKES[i] or
                    dol.read(signed_table(dol.read, table)[i], 20) != pair):
                raise ValueError("Sonic Samurai grounded strike sequence or lanes changed")
        if i == 3:
            if tuple(op["raw"] for op in p["commands"]) != AIR_STRIKE:
                raise ValueError("Sonic Samurai air strike blend, marks or terminal wait changed")
            for group, choice, raw in ((3, 3, "ff000000010601000affff0001060100ff000500"),
                                       (0, 14, "ff00000000180100ffffff0000180100ff030500")):
                table = signed_table(dol.read, DESCRIPTOR_ROOT, 16)[group]
                if dol.read(signed_table(dol.read, table)[choice], 20) != bytes.fromhex(raw):
                    raise ValueError("Sonic Samurai air strike descriptor lanes changed")
        if i == 4 and tuple(op["raw"] for op in p["commands"]) != LANDING_STRIKE:
            raise ValueError("Sonic Samurai landing strike drive or marks changed")
        if i == 4:
            table = signed_table(dol.read, DESCRIPTOR_ROOT, 16)[3]
            if dol.read(signed_table(dol.read, table)[4], 20) != bytes.fromhex("ff000000010e01000cffff00010e0100ff000501"):
                raise ValueError("Sonic Samurai landing strike lanes changed")
        got_descriptors = tuple(_clip_of(dol, None, p, j)
                               for j in range(sum(c["kind"] == "select_descriptor" for c in p["commands"])))
        if got_descriptors != tuple(descriptors):
            raise ValueError(f"Sonic Samurai close-B descriptor chain changed for program {i}")

    # The looping step and its two aliased exits share a clip. Keep the
    # branch bounded and separate from the finite grounded chain.
    if len(programs[3]) != 9 or programs[3][7] != programs[3][8]:
        raise ValueError("Sonic Samurai step exit aliases changed")
    loop = decode_program(dol.read, programs[3][6], max_commands=16, max_span=80)
    exit_step = decode_program(dol.read, programs[3][7], max_commands=16, max_span=80)
    ops = loop["commands"]
    descriptors = signed_table(dol.read, signed_table(dol.read, DESCRIPTOR_ROOT, 16)[3])
    if (loop["status"] != "yielding_loop" or exit_step["status"] != "terminal_wait" or
            dol.read(descriptors[5], 20) != bytes.fromhex("ff000000011201000dffff0001120100ff010500") or
            [op["raw"] for op in ops] != [
                "0a0600ff", "0103050204000000", "0200000000000000", "030001000000ffff", "00020008",
                "02ff010000000000", "11000300", "00020013", "010305000000000a", "0600000e"] or
            [op["raw"] for op in exit_step["commands"]] != [
                "0103050000000014", "02ff000000000000", "030000000000ffff", "11000400",
                "00020018", "02ffff0000000000", "03ff00000000ffff", "0001ffff"] or
            ops[-1]["target"] != ops[-3]["address"] or ops[-3]["raw"] != "00020013" or
            ops[-2]["start_frame"] != 10 or exit_step["commands"][0]["start_frame"] != 20 or
            any(_clip_of(dol, None, program, index) != (1, 18)
                for program, index in ((loop, 0), (loop, 1), (exit_step, 0)))):
        raise ValueError("Sonic Samurai step loop or exit changed")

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
        if event_rows:
            ops = [c["raw"] for c in p["commands"]]
            at = ops.index("11000700")
            if ops[at-1:at+4] != ["00020004", *event_rows, "00020006", "02ff010000000000"]:
                raise ValueError("Sonic Samurai X signal/mark timing changed")
        if i in (2, 5):
            ops = [c["raw"] for c in p["commands"]]
            if (ops[0] != f"0104{i:02x}0202000000" or
                    ops[3:] != ["00020016", "02ffff0000000000", "0001ffff"]):
                raise ValueError("Sonic Samurai X rest blend, landing mark or end changed")
    return programs


def step_swing(dol, block):
    # Group 6 belongs to near_6. A repeat of that clip is still the
    # same sequence, whereas the transition to near_7 ends the group.
    hits = sequence_hits(block, 6, 5, dol.read(REACTION_TABLE + 5 * 24, 24))
    if ([(h["kind"], h["joint"]) for h in hits] != [("capsule", 7), ("capsule", 11), ("sphere", 1)]
            or any(h["starts_at"] != 10 or h["repeat_ticks"] != 6 for h in hits)):
        raise ValueError("Sonic Samurai step swing timing or joints changed")
    return hits


def verify_collision(dol, member):
    block, _ = member.read(2, COLLISION_BYTES)
    if len(block) != COLLISION_BYTES or sha256(block).hexdigest() != COLLISION_SHA256:
        raise ValueError("Sonic Samurai collision bank extent or digest changed")
    # The ordinary solid descriptors retain their receiver bit with
    # +272 & 4 set. The independent child uses a separate attack bank.
    solids = []
    for index in block[:32]:
        if index & 0x80:
            break
        if index >= 32:
            raise ValueError("invalid Sonic Samurai body index")
        flags, = struct.unpack_from(">H", block, 32+80*index+2)
        if flags & 4:
            solids.append((index, flags))
    if solids != [(4, 0x406), (5, 0x406), (6, 0x406), (7, 0x606), (9, 6)]:
        raise ValueError("Sonic Samurai solid body roles changed")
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
    step_swing(dol, block)
    return block


def trail_rows(name, signals):
    trails = {1: "11|-22.6|0|264.2|6.3|0|24.232", 2: "7|22.6|0|264.2|-6.3|0|24.232"}
    for (first, key), (stop, clear) in zip(signals[::2], signals[1::2], strict=True):
        if clear != 4 or key not in trails or not 0 < first < stop:
            raise ValueError("Sonic Samurai trail signals changed")
        yield f"slash-arc={name}|{first}|{stop-1}|{trails[key]}|240|240|240|8|0.5|1|additive|1|0"


def chain_rows(strikes):
    names = ("opening-slash", "nitoryu-2", "nitoryu-3")
    rows = []
    for i, (name, program) in enumerate(zip(names, CHAIN_STRIKES, strict=True)):
        successor = names[i+1] if i+1 < len(names) else None
        stage, signals = strikes.chain_strike(name, i, program, successor)
        rows.extend(stage)
        rows.extend(trail_rows(name, signals))
    return rows


def air_windows(clock):
    # Group 4 tests the current sample. A shorter sphere shares its
    # reaction's start, but keeps its own end in swing_rows().
    windows = {}
    for _, start, end, reaction in EXPECTED_GROUPS[4][2]:
        first, last = clock.blend + start, clock.blend + end
        previous, longest = windows.get(reaction, (first, last))
        if previous != first or not clock.hold < first <= last < clock.tail:
            raise ValueError("Sonic Samurai airborne swing crosses a held pose")
        windows[reaction] = first, max(last, longest)
    return windows


def air_rows(strikes, clock):
    first, second = sorted(air_windows(clock).values())
    return [
        f"move=nitoryu-air|b|17|airborne|{clock.duration}|1:6",
        "range=nitoryu-air|1000",
        f"pose-segment=nitoryu-air|0|1:6|0|hold|{clock.blend}",
        f"pose-segment=nitoryu-air|{clock.tail}|0:24|0|hold|{clock.tail_blend}",
        strikes.air_strike("nitoryu-air", clock, joint=3, gravity=.8, limit=40, height=175),
        f"melee=nitoryu-air|{first[0]}|{first[1]}|185|40|60|80|30",
        f"melee-window=nitoryu-air|{second[0]}|{second[1]}|185|40|60|80|30",
        "reaction-mode=nitoryu-air|4",
        "reaction-offset=nitoryu-air|0|24",
        *trail_rows("nitoryu-air", clock.signals),
    ]


def special_rows(strikes, *, airborne):
    name, priority, stance, clip = (("x-musou-air", 29, "airborne", 3) if airborne else
                                    ("x-musou", 30, "grounded", 0))
    # US 4:2 and 4:5 share the advancing two-tick blend and clip 4:2.
    # The previous-frame wait adds a visit after the repeated sample.
    end = int(EXPECTED_CLIPS[4, 2])
    blend, release, rest, rush, tail = strikes.special_drive(
        name, airborne=airborne, mark_wait=6, land_mark=22, rest_end=end, gravity=.8, lift=3)
    signal = release + 4 + 1
    return [
        f"move={name}|x|{priority}|{stance}|{rest+end+2}|4:{clip}",
        f"pose-segment={name}|0|4:{clip}|0|hold|{blend}",
        f"pose-segment={name}|{release}|4:{clip+1}|0",
        f"pose-segment={name}|{rest}|4:2|0|advance|2",
        f"melee-sphere={name}|{signal}|{signal+10}|100|40|100|80",
        f"attached-swing={name}|10|none",
        f"reaction-mode={name}|4",
        f"reaction-offset={name}|0|64",
        rush,
        f"rush-aim={name}|1|1000|momentum",
        tail,
        f"rush-flash={name}|30|255|255|255",
        f"rush-pass-bodies={name}",
        f"slash-arc={name}|{signal}|{signal+14}|11|-7.6|-3.4|204.2|6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0",
        f"slash-arc={name}|{signal}|{signal+14}|7|7.6|-3.4|204.2|-6.3|-3.4|18.232|64|64|255|15|0.5|2|additive|0|0",
    ]


def source_lines(*, native_walk=DEFAULT_NATIVE_WALK, source_walk=DEFAULT_SOURCE_WALK, air_clock=None):
    if not (1.0 < native_walk < 8.0 and 4.0 < source_walk < 30.0):
        raise ValueError("Sonic Samurai walk conversion operands")
    strikes = SamuraiStrikes.sonic(turn=2560)
    controls, signals = driven_steps(LANDING_STRIKE)
    (trail_start, start_key), (trail_stop, stop_key) = signals
    if (start_key, stop_key) != (2, 4):
        raise ValueError("Sonic Samurai landing trail callbacks changed")
    lines = [
        "# Sonic Samurai source routes: B Shinkuu Giri, close-B Onsoku Nitoryu chain, X Onsoku Musou Ken.",
        "# Native movement handoff and receiver capsule are stand-ins.",
        "# With swing volumes, melee extents are AI hints. Speeds use world units.",
        # 80148968: 5 held visits + clip end 11 + the previous-sample
        # check. Failed turns can hold that sample. Frame waits 5/14
        # signal on visits 6/15 of the release clip.
        "pose-segment=shinkuu-giri|0|3:0|0|hold|5",
        "pose-segment=shinkuu-giri|17|3:11|0",
        "pose-segment=shinkuu-giri|37|3:22|0",
        "move=shinkuu-giri|b|5|grounded|61|3:0",
        *samurai_shot("shinkuu-giri", airborne=False, joint=1, turn=3072, ends=(11, 19, 23),
                      gravity=.8, limit=40, height=175),
        "release=shinkuu-giri|23|shot-stock|1|shinkuu-giri",
        "reaction-mode=shinkuu-giri|2",
        "reaction-offset=shinkuu-giri|0|24",
        "slash-arc=shinkuu-giri|17|31|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "slash-arc=shinkuu-giri|17|31|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "pose-segment=shinkuu-giri-air|0|3:0|0|hold|5",
        "pose-segment=shinkuu-giri-air|17|3:11|0",
        "pose-segment=shinkuu-giri-air|37|3:22|0",
        "move=shinkuu-giri-air|b|4|airborne|61|3:0",
        *samurai_shot("shinkuu-giri-air", airborne=True, joint=1, turn=3072, ends=(11, 19, 23),
                      gravity=.8, limit=40, height=175),
        "release=shinkuu-giri-air|23|shot-stock|1|shinkuu-giri",
        "reaction-mode=shinkuu-giri-air|2",
        "reaction-offset=shinkuu-giri-air|0|24",
        "slash-arc=shinkuu-giri-air|17|31|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "slash-arc=shinkuu-giri-air|17|31|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "stock=shot-stock|5|300",
        "stock-clock=shot-stock|add-on-debit",
        "projectile=shinkuu-giri|shuriken|1|20|0|0|0|20|600|30|stop-on-stage",
        "projectile-speed-ramp=shinkuu-giri|4|80",
        "socket-guidance=shinkuu-giri|3|4|200|5500|warn",
        "socket-retirement=shinkuu-giri|2",
        "projectile-heading-record=shinkuu-giri|3|100",
        "projectile-team-material=shinkuu-giri|0|1",
        "origin=shinkuu-giri|1|0|50|150|fixed",
        "launch-heading=shinkuu-giri|socket",
        *chain_rows(strikes),
        "move=nitoryu-2|b|19|grounded|59|1:2",
        "chain-only=nitoryu-2",
        "range=nitoryu-2|1000",
        "melee=nitoryu-2|17|22|185|40|60|80|30",
        "reaction-mode=nitoryu-2|4",
        "reaction-offset=nitoryu-2|0|24",
        "move=nitoryu-3|b|18|grounded|79|1:3",
        "chain-only=nitoryu-3",
        "range=nitoryu-3|1000",
        "melee=nitoryu-3|22|30|185|40|60|80|30",
        "melee-window=nitoryu-3|38|44|185|40|60|80|30",
        "reaction-mode=nitoryu-3|4",
        "reaction-offset=nitoryu-3|0|24",
        *air_rows(strikes, air_clock or air_steps(AIR_STRIKE, EXPECTED_CLIPS[1, 6])),
        # Capsule near_landing -> near_4. SequenceState checks the previous
        # clip frame for steps; SwingClock uses the resulting frame.
        "landing-clip=0:9",
        "landing-sequence=24",
        "move=nitoryu-land|b|21|grounded|49|1:14",
        "range=nitoryu-land|1000",
        strikes.landing_strike("nitoryu-land", controls),
        "melee=nitoryu-land|12|14|185|40|60|80|30",
        "reaction-mode=nitoryu-land|4",
        "reaction-offset=nitoryu-land|0|32",
        f"slash-arc=nitoryu-land|{trail_start}|{trail_stop-1}|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        # 3:6 repeats clip frames 10..19. Mode 2 repeats one sample;
        # old-frame waits at 8 and 24 publish the mark and brake at 10 and 26.
        "move=nitoryu-step|b|22|grounded|74|1:18",
        "range=nitoryu-step|1000",
        "pose-segment=nitoryu-step|0|1:18|0|advance|4",
        "pose-segment=nitoryu-step|21|1:18|20",
        strikes.step_strike("nitoryu-step", mark=10, restart=11, brake=26),
        "melee=nitoryu-step|11|20|220|30|0|90|8",
        "reaction-mode=nitoryu-step|4",
        "reaction-offset=nitoryu-step|0|24",
        "slash-arc=nitoryu-step|10|20|11|-22.6|0|264.2|6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        "slash-arc=nitoryu-step|10|20|7|22.6|0|264.2|-6.3|0|24.232|240|240|240|8|0.5|1|additive|1|0",
        # X: the direct contact volume rows are attached by bind() below.
        # Entry is visit zero. Program 4:1 starts on visit 20; the old
        # frame tests at 4 and 6 publish the signal at 25 and mark at 27.
        # 4:2 advances through a mode-2 blend and repeats one sample.
        *special_rows(strikes, airborne=False),
        *special_rows(strikes, airborne=True),
    ]
    lines.extend("full-body-action="+name for name in (
        "opening-slash", "nitoryu-2", "nitoryu-3", "nitoryu-air", "nitoryu-land", "x-musou", "x-musou-air",
        "shinkuu-giri", "shinkuu-giri-air", "nitoryu-step"))
    return lines


def bind_boost(dol, gameplay):
    """Qualify the ordinary timed dash, after the movement and attack passes."""
    retail_air_dash.verify(dol)
    if (dol.read(0x800615B4, 16, "text") != bytes.fromhex("3880000098bf05e6981f06564803180d") or
            sha256(dol.read(0x8008B7B0, 24, "text")).hexdigest() !=
            "bfbc6411877c886ea2053013d06ce25e2fa6f1a927a78bd216e46f4af13e4bb8" or
            dol.read(0x802DA770, 16) != bytes.fromhex("000307ff050406ff010208ffffffffff") or
            dol.read(0x80433860, 8) != bytes(range(0, 256, 32))):
        raise ValueError("Sonic Samurai boost request or headings changed")
    # 8004C488 writes +5E0 from the lower program. Check windup, drive,
    # recovery on the same motion clip, and the following fall.
    programs = signed_table(dol.read, signed_table(dol.read, PROGRAM_ROOT, 16)[0])
    choices = []
    for index, flags in ((10, 0xC0), (11, 0xC0), (12, 0x40), (13, 0x40)):
        p = decode_program(dol.read, programs[index], max_commands=4, max_span=24)
        writes = [op["raw"] for op in p["commands"] if op["kind"] == "lower_controls"]
        if p["status"] != "terminal_wait" or writes != [f"030000000000{flags:04x}"]:
            raise ValueError("Sonic Samurai boost stance changed")
        choices.append([normal_choice(mode, flags, 0, 0, False) for mode in (1, 0, 0)])
    if choices != [[4, 4, 4]]*2 + [[3, 2, 2]]*2:
        raise ValueError("Sonic Samurai boost action choices changed")
    rows = gameplay.splitlines()
    turn = [i for i, row in enumerate(rows) if row.startswith(b"air-dash-turn=")]
    near = [i for i, row in enumerate(rows) if row.startswith(b"air-strike=nitoryu-air|")]
    if (len(turn) != 1 or b"|" in rows[turn[0]] or len(near) != 1 or rows[near[0]].count(b"|") != 16 or
            any(sum(row.startswith(key) for row in rows) != 1 for key in
                (b"step-dash=", b"air-dash-windup=", b"air-dash-drive=", b"air-dash-recovery="))):
        raise ValueError("missing or duplicate Sonic Samurai boost controller")
    rows[turn[0]] += b"|push"
    rows[near[0]] += b"|boost"
    result = b"\n".join(rows)+b"\n"
    if len(result) > 16 << 10:
        raise ValueError("Sonic Samurai boost gameplay byte budget")
    return result, dict(programs=[10, 11, 12, 13], shot_near_special_choices=choices,
                        push="eight directions; native dash limit and cooldown")


def bind_air_ring(dol, gameplay, files, *, boost=False):
    """Bind the placed boost_ring when the two common banks are available."""
    if (dol.read(0x80149460, 12, "text") != bytes.fromhex("7fc3f378388000004bf49965") or
            sha256(dol.read(0x80092DCC, 0x8F4, "text")).hexdigest() !=
            "5d93a8145bff9fd6e81049631672baa67cda719cbcec7d3088624cb14bedcb3b" or
            dol.read(0x802DC5F0, 16) != struct.pack(">4I", 0x80092FD0, 0x800934D4, 0x800935CC, 0x800935E0)):
        raise ValueError("Sonic Samurai air ring dispatch changed")
    record, joint, keys = placed_ring(dol, 0x802DC560)
    if (record, joint, keys) != (38, 1, [(0, 1, 1), (10, 2.5, 1), (20, 4, 0)]):
        raise ValueError("Sonic Samurai air ring operands changed")
    rows = gameplay.splitlines()
    if (sum(r.startswith(b"air-strike=nitoryu-air|") for r in rows) != 1 or
            any(r.startswith((b"air-strike-ring-key=", b"air-dash-ring-key=")) for r in rows)):
        raise ValueError("missing strike or duplicate air ring")
    if boost and (sum(r.startswith(b"air-dash-drive=") for r in rows) != 1 or
                  dol.read(0x800615B4, 16, "text") != bytes.fromhex("3880000098bf05e6981f06564803180d")):
        raise ValueError("missing Sonic Samurai boost ring request")
    for slot, (field, path) in enumerate((("impact-record-bank", "visual/impact.hsd"),
                                          ("area-visual-split-bank", "visual/impact-split.hsd")), 1):
        bank = files.get(path)
        size, digest, _ = EFFECT_BLOCKS[slot]
        if (rows.count(f"{field}={path}".encode()) != 1 or not bank or len(bank) != size or
                sha256(bank).hexdigest() != digest):
            raise ValueError("Sonic Samurai air ring bank mismatch")
        art = record_receipts(bank, (record,))["records"][record]
        if art["empty_static"] or any(art[c+"_table_offset"] is not None for c in ("joint", "material", "shape")):
            raise ValueError("Sonic Samurai air ring requires static artwork")
    for tick, size, alpha in keys:
        key = f"{joint}|{record}|{tick}|{size:g}|{alpha:g}".encode()
        rows.append(b"air-strike-ring-key=nitoryu-air|"+key)
        if boost:
            rows.append(b"air-dash-ring-key="+key)
    result = b"\n".join(rows)+b"\n"
    if len(result) > 16 << 10:
        raise ValueError("Sonic Samurai ring gameplay byte budget")
    return result, dict(record=record, joint=joint, keys=keys, unit_rate=True, air_dash_entry=boost,
                        rng="native round cosmetic stream", retail_phase_verified=False)


def bind_rush_pulses(gameplay):
    """Called only after the ordinary ground art and both banks qualified."""
    rows = gameplay.splitlines()
    if (rows.count(b"ground-pulse-trail=dash|8|100|50") != 1 or
            any(r.startswith((b"rush-pulses=", b"shot-trail=")) for r in rows)):
        raise ValueError("missing or duplicate Sonic Samurai rush pulse binding")
    for move in (b"shinkuu-giri", b"shinkuu-giri-air"):
        if sum(r.startswith(b"shot-travel="+move+b"|") for r in rows) != 1:
            raise ValueError("missing or ambiguous Sonic Samurai shot travel")
        rows.append(b"shot-trail="+move+b"|3")
    for move in (b"x-musou", b"x-musou-air"):
        if sum(r.startswith(b"rush="+move+b"|") for r in rows) != 1:
            raise ValueError("missing or ambiguous Sonic Samurai rush")
        rows.append(b"rush-pulses="+move)
    return b"\n".join(rows)+b"\n"


def sound_keys(banks):
    keys = {}
    for cue, digest in TONE_DIGESTS.items():
        tone = tone_candidate(cue, banks)
        if tone.get("bank") != "snd_com02" or tone.get("tone_record_sha256") != digest:
            raise ValueError("Sonic Samurai sound bank or tone changed")
        keys[cue] = (tone["bank"], tone["tone"])
    return keys


def bind_audio(gameplay, files, banks, samples):
    """Use the existing opt-in shot decoder; never synthesize a missing tone."""
    paths = {cue: f"audio/samurai-{cue}.pcm" for cue in TONE_DIGESTS}
    rows = gameplay.splitlines()
    if any(path in files for path in paths.values()) or any(row.startswith(b"launch-sound=shinkuu-giri|") for row in rows):
        raise ValueError("duplicate Sonic Samurai sound binding")
    if sum(row.startswith(b"projectile=shinkuu-giri|") for row in rows) != 1:
        raise ValueError("missing or ambiguous Sonic Samurai wave")
    additions = {}
    for cue, key in sound_keys(banks).items():
        pcm = samples.get(key)
        if not pcm or len(pcm) % 4 or len(pcm) > 3*48000*4:
            raise ValueError("missing or invalid Sonic Samurai sound")
        additions[paths[cue]] = pcm
    for name in ("x-musou", "x-musou-air"):
        prefix = f"attached-swing={name}|10|".encode("ascii")
        if [r for r in rows if r.startswith(f"attached-swing={name}|".encode("ascii"))] != [prefix+b"none"]:
            raise ValueError("missing or ambiguous Sonic Samurai swing cue")
        rows[rows.index(prefix+b"none")] = prefix + paths[SWING_SOUND].encode("ascii")
    rows.append(f"launch-sound=shinkuu-giri|{paths[WAVE_SOUND]}".encode("ascii"))
    files.update(additions)
    return b"\n".join(rows)+b"\n"


def verify_statistics(member):
    data, _ = member.read(0, 0x200)
    if len(data) < 0x158 or struct.unpack_from(">2h", data, 0xac) != (2560, 3072):
        raise ValueError("Sonic Samurai statistics extent changed")
    if data[0x6c:0x70] != struct.pack(">f", -.8):
        raise ValueError("Sonic Samurai rush fall acceleration changed")
    if data[0x7c:0x80] != struct.pack(">f", -40):
        raise ValueError("Sonic Samurai falling speed limit changed")
    if data[0x98:0x9c] != struct.pack(">f", 110):
        raise ValueError("Sonic Samurai body weight changed")
    for offset, expected in ((0x80, 5500.0), (0x140, 1000.0), (0x144, 1000.0),
                             (0x148, 1000.0), (0x14c, 1000.0), (0x150, 1000.0),
                             (0x154, 1000.0)):
        got = struct.unpack_from(">f", data, offset)[0]
        if got != expected:
            raise ValueError(f"Sonic Samurai range statistic at {offset:#x} changed")


    return data


def dash_rows(data, motion, offsets, rows):
    if len(motion) != 209120 or sha256(motion).hexdigest() != MOTION_SHA256:
        raise ValueError("Sonic Samurai motion archive changed")
    if (struct.unpack_from(">6f", data, 0x18) != (6, 5.5, 5, 4.5, 4, 11) or
            struct.unpack_from(">17f", data, 0xf0) != (20, 0, 20, 10)*3 + (400, 2000, 8, 30, 20)):
        raise ValueError("Sonic Samurai dash statistics changed")
    if any(r.startswith(("ground-drive=", "step-dash=", "ground-dash-timing=")) for r in rows):
        raise ValueError("Sonic Samurai dash already bound")
    result = ["ground-drive=6|11|20", "step-dash=31|400|2000|30|20|0.2"]
    for choice, (direction, at) in enumerate((("forward", 14528), ("back", 21376),
                                               ("left", 28256), ("right", 35360)), 2):
        key = "dash" if choice == 2 else "dash-"+direction
        declared = [r for r in rows if r.startswith(key+"=")]
        expected = f"{key}=0:{choice}"
        if offsets[0, choice] != at or (declared and declared != [expected]):
            raise ValueError("Sonic Samurai dash clip binding changed")
        if not declared:
            result.append(expected)
        speeds = root_speeds(motion, at, 40)
        if any(speeds):
            raise ValueError("Sonic Samurai dash root travel changed")
        # wait 14 -> mark 1 on sample 15; wait 30 -> mark 3 on 31.
        result.append(f"ground-dash-timing={direction}|15|10|" + ",".join(f"{v:g}" for v in speeds[15:]))
    return result


def bind(dol, member, gameplay, clips, timing, *, body, pace=None, motion=None):
    verify_dol(dol)
    if sha256(body).hexdigest() != BODY_SHA256:
        raise ValueError("Sonic Samurai body archive changed")
    art = record_receipts(body, (3,))["records"][3]
    if (art["empty_static"] or art["material_table_offset"] is None or
            art["joint_table_offset"] is not None or art["shape_table_offset"] is not None):
        raise ValueError("Sonic Samurai wave requires a material-only model record")
    verify_programs(dol, clips)
    block = verify_collision(dol, member)
    data = verify_statistics(member)
    if motion is None:
        motion, _ = member.read(3, 209120)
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
    air_clock = air_steps(AIR_STRIKE, by_offset[by_clip[1, 6]]["authored_end_frames"][0])
    lines = source_lines(native_walk=native_walk, source_walk=source_walk, air_clock=air_clock)
    lines.extend(push_rows(block, struct.unpack_from(">f", data, 0x98)[0]))
    lines.extend(stage_body_rows(block, struct.unpack(">f", dol.read(0x80437038, 4))[0],
                                struct.unpack(">f", dol.read(0x8034D688+0x4C, 4))[0]))
    lines.extend(flight_rows(block, 0, "shinkuu-giri", 0))
    lines.extend(swing_rows(block, 1, "opening-slash", {1: (11, 16)}))
    lines.extend(swing_rows(block, 2, "nitoryu-2", {2: (17, 22)}))
    lines.extend(swing_rows(block, 3, "nitoryu-3", {3: (22, 30), 17: (38, 44)}))
    lines.extend(swing_rows(block, 4, "nitoryu-air", air_windows(air_clock), held_blend=air_clock.blend))
    lines.extend(swing_rows(block, 5, "nitoryu-land", {4: (12, 14)}))
    # The window stays open across restarts. Only 3:7 advances past 20.
    for hit in step_swing(dol, block):
        lines.append(f"swing-volume=nitoryu-step|{hit['starts_at']+1}|20|{hit['kind']}|"
                     f"{hit['joint']}|{hit['geometry']}|{hit['repeat_ticks']}")
    for move in ("x-musou", "x-musou-air"):
        lines.extend(swing_rows(block, 7, move, {19: (25, 35)}, placed=dol.read(PLACED_SWING, 20)))
    text = gameplay.decode("ascii") if isinstance(gameplay, (bytes, bytearray)) else str(gameplay)
    rows = text.splitlines()
    if any(r.startswith(("push-weight=", "push-sphere=", "push-capsule=")) for r in rows):
        raise ValueError("Sonic Samurai push volumes already bound")
    if any(r.startswith(("stage-body=", "wall-sphere=")) for r in rows):
        raise ValueError("Sonic Samurai stage body already bound")
    lines.extend(dash_rows(data, motion, by_clip, rows))
    if any(row.startswith(("landing-clip=", "landing-sequence=")) for row in rows):
        raise ValueError("Sonic Samurai landing sequence already bound")
    out = []
    replaced_move = replaced_melee = replaced_range = False
    for row in rows:
        if row.startswith("move=opening-slash|"):
            row = "move=opening-slash|b|20|grounded|57|1:1"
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
