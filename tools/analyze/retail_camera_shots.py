"""Read one GG4E08 fixed camera group. No RNG draws or camera ownership."""
from hashlib import sha256
import struct

from tools.extract.battle_initial_target import SOURCE_SHA256


SHOTS = 0x802DD8E0
GROUPS = 0x802DDE90  # after the two weapon-dependent groups at 802DDE80
STRIDE = 0x20
COUNT = (GROUPS - 16 - SHOTS) // STRIDE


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
            (0x800107A0, 0x6C, "f1753bcfeea01d5cad730a584977a76f9cd8dcdc22c8b8718df2199af6f099fa"),
            (0x80010514, 0xA0, "0064cd5dc8e78221bbe059631e699e5d62ce30994743b870fbf0f4ade60803da"),
            (0x8000D7D0, 0x1C0, "dd0b9d553698e7a2f7dac755e9a8dea346e85a307c747f9f09588514673adb2d"),
            (0x8000D990, 0x360, "7c168c5606aeb336f30878965ee594e2cc1d104377a34eec7938cad19fcd9fe4"),
            (0x8000DF28, 0x364, "3a1f53956ee7034cbffad28772ba1c906cfeb7e2be4d1c68ccbec29dc5085d1c")):
        if sha256(dol.read(at, size, "text")).hexdigest() != digest:
            raise ValueError(f"camera handler changed at {at:08X}")
    # Preserve duplicate entries: the first byte draw indexes all four
    # positions. A second draw can negate the selected start and turn.
    choices = list(dol.read(GROUPS + 4*(group-1), 4))
    if len(choices) != 4 or max(choices) >= COUNT:
        raise ValueError("camera shot outside the fixed table")
    shots = [{"index": i, **duel_shot(dol.read(SHOTS + STRIDE*i, STRIDE))} for i in dict.fromkeys(choices)]
    if (dol.read(0x80436B14, 4) != struct.pack(">f", 600) or
            dol.read(0x80436ADC, 4) != struct.pack(">f", 10) or
            dol.read(0x80436B1C, 16) != struct.pack(">4f", 1.5, .8693, 100, .7)):
        raise ValueError("duel camera framing operands changed")
    return {"group": group, "choices": choices, "shots": shots, "angle_units_per_turn": 65536,
            "mirror_mask": 0x10, "default_ticks": 600, "reach_factor": 10,
            "native_camera_bound": False}
