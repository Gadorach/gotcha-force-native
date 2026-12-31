"""Qualify GG4E08 two-body camera records and the ordinary viewer path."""
from hashlib import sha256
import struct

from tools.extract.battle_initial_target import SOURCE_SHA256


SHOTS = 0x802DD8E0
GROUPS = 0x802DDE90  # after the two weapon-dependent groups at 802DDE80
STRIDE = 0x20
COUNT = (GROUPS - 16 - SHOTS) // STRIDE


def bind_body(dol, configs, gameplay):
    """Only bind dimensions shared by every verified configuration of this body."""
    if dol.sha256 != SOURCE_SHA256 or sha256(dol.read(0x80055DCC, 0x118, "text")).hexdigest() != (
            "7f60ab140ba8c7261c2ad34d87e1f41962e0c870e435a5c0efc12f216e6fb4a2"):
        raise ValueError("camera dimension source changed")
    rows = gameplay.splitlines()
    if any(r.startswith(b"camera-body=") for r in rows):
        raise ValueError("duplicate camera body")
    if (not configs or sum(r.startswith(b"target-anchor=") for r in rows) != 1 or
            any(r.startswith(b"damage-kind=") and r != b"damage-kind=0" for r in rows)):
        return gameplay
    dimensions = {dol.read(config+0x4c, 8) for config in configs}
    if len(dimensions) != 1:
        return gameplay
    height, width = struct.unpack(">ff", dimensions.pop())
    if not (1 <= height <= 4000 and 1 <= width <= 4000):
        return gameplay
    return gameplay.rstrip(b"\n")+f"\ncamera-body={height:.9g}|{width:.9g}\n".encode("ascii")


def duel_shot(raw):
    """Only stationary, distance-gated shots showing both participants."""
    if len(raw) != STRIDE:
        raise ValueError("camera shot extent")
    prefix, pitch, reserved, start, turn, scale, drift, tail = struct.unpack(">8s4h2f8s", raw)
    # +2 = 0 uses the default timer, +3 = 0 frames both, +4 = 0
    # tests range, +5/+6 leave persistence and input steering clear.
    if (prefix != bytes(8) or reserved or turn or scale != 1.0 or drift != 0 or
            tail != bytes(8) or not -16384 < pitch < 16384 or start == -32768):
        raise ValueError("unsupported duel camera shot")
    return {"pitch": pitch, "start": start, "turn": turn, "distance_scale": scale,
            "drift_percent": drift, "frame": "both", "waits_for_touch": False,
            "outlasts": False, "steers": False}


def duel_group(dol, group):
    if dol.sha256 != SOURCE_SHA256 or type(group) is not int or not 1 <= group <= 28:
        raise ValueError("camera image or fixed group outside GG4E08")
    for at, size, digest in (
            (0x80029434, 0x140, "6b951fb1955f3acb931beff0831af002d9b6ff9b108a15796a3114b5020b1b6c"),
            (0x8000BEF4, 0x420, "dc9bdaf0c10968c6eadd7325b99361b7c91d5cddf2a1758edca587cd5b8b82e4"),
            (0x8000BDA4, 0x150, "4a1f60baa37fd87e9b9bd776d5fcb4eb01e684984ee553bcbf5ce87b451ff701"),
            (0x8000D46C, 0xF4, "44e64a83917e7a0af5e26d723b9f9a73a50bf958cf4688a554eb261f1f86a9fd"),
            (0x8000D560, 0xF8, "85e30ec5c60fc819305a9561410af620ebd5ed3b0b04ae23572e8c653d80c8d4"),
            (0x8000D658, 0x3C, "eb20fef3daf619e0594c2ecdf7fb080af7baf48e9bcdc1d198971ca0126709b7"),
            (0x8000D694, 0x13C, "e83881ec10b7e2547330213fe568c28ca37dd963d49fb78ce150ed2de7252801"),
            (0x8000DCF0, 0x218, "016f00d86af51a6b8f231b099769530e22eda48d8142994f757b8079330860e2"),
            (0x8000DF08, 0x20, "73123d36a207648d207e74b9acd5f02eefd791c2d791b7d62a84385a96c40971"),
            (0x800105B4, 0x88, "92e56d2357f076e25a4c53ce29ff0130b0e130cc9ae92c417fe862fd75c90c1f"),
            (0x80067D70, 0xA8, "f68f826bf51c61e2d78a6e853c4ee7e6a3caa48551163b74a4aac378900eb425"),
            (0x8008CBD4, 0x2F4, "7d053b3c7f911b495afe130104bb34decc1bca3c3ccf87335668f3d3d4a25d9f"),
            (0x8008C440, 0x1EC, "9c71cc88023ae058335772b480cb136f0261c265ed4a17a3708eedd6288fa6a2"),
            (0x800107A0, 0x6C, "f1753bcfeea01d5cad730a584977a76f9cd8dcdc22c8b8718df2199af6f099fa"),
            (0x80010514, 0xA0, "0064cd5dc8e78221bbe059631e699e5d62ce30994743b870fbf0f4ade60803da"),
            (0x8000D7D0, 0x1C0, "dd0b9d553698e7a2f7dac755e9a8dea346e85a307c747f9f09588514673adb2d"),
            (0x8000D990, 0x360, "7c168c5606aeb336f30878965ee594e2cc1d104377a34eec7938cad19fcd9fe4"),
            (0x8000DF28, 0x364, "3a1f53956ee7034cbffad28772ba1c906cfeb7e2be4d1c68ccbec29dc5085d1c")):
        if sha256(dol.read(at, size, "text")).hexdigest() != digest:
            raise ValueError(f"camera handler changed at {at:08X}")
    if (dol.read(0x804335B0, 8) != struct.pack(">2I", 0x8000D560, 0x8000D658) or
            dol.read(0x802C38DC, 8) != struct.pack(">2I", 0x8000D5A0, 0x8000D5A0) or
            dol.read(0x802C3900, 4) != struct.pack(">I", 0x8000D694) or
            dol.read(0x802C3920, 12) != struct.pack(">3I", 0x8000D7D0, 0x8000D990, 0x8000DCF0) or
            dol.read(0x802C3938, 12) != struct.pack(">3I", 0x800105AC, 0x800105AC, 0x80010570)):
        raise ValueError("duel camera dispatch changed")
    if (dol.read(0x804335A0, 8) != struct.pack(">2I", 0x802C3180, 0x802C3230) or
            any(dol.read(a, 16) != struct.pack(">4f", 41, 4/3, 10, 40000) for a in (0x802C3180, 0x802C3230)) or
            dol.read(0x802C32E0, 24) != struct.pack(">6f", 0, 0, 640, 448, 0, 1) or
            dol.read(0x80436B78, 8) != struct.pack(">2f", 640, 448)):
        raise ValueError("duel camera viewport or lens changed")
    # Preserve duplicate entries: the first byte draw indexes all four
    # positions. A second draw can negate the selected start and turn.
    choices = list(dol.read(GROUPS + 4*(group-1), 4))
    if len(choices) != 4 or max(choices) >= COUNT:
        raise ValueError("camera shot outside the fixed table")
    shots = [{"index": i, **duel_shot(dol.read(SHOTS + STRIDE*i, STRIDE))} for i in dict.fromkeys(choices)]
    if (dol.read(0x80436B14, 4) != struct.pack(">f", 600) or
            dol.read(0x80436ACC, 4) != struct.pack(">f", 4) or
            dol.read(0x80436AE8, 8) != struct.pack(">2f", 5, 1e-5) or
            dol.read(0x80436ADC, 4) != struct.pack(">f", 10) or
            dol.read(0x80436B1C, 16) != struct.pack(">4f", 1.5, .8693, 100, .7)):
        raise ValueError("duel camera framing operands changed")
    return {"group": group, "choices": choices, "shots": shots, "angle_units_per_turn": 65536,
            "mirror_mask": 0x10, "default_ticks": 600, "reach_factor": 10,
            "native_camera_bound": False}
