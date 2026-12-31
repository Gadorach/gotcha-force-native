"""Ordinary air dash: qualify the inlet separately from drive and recovery."""
from hashlib import sha256

from tools.analyze.retail_ground_audio import route
from tools.analyze.retail_projectile_sfx import tone_candidate


WINDUP = {16: (0x800612E0, 0x80061338)}
DRIVE = {17: (0x800614F0, 0x80061560)}
RECOVERY = {18: (0x8006178C, 0x800617E4)}


def verify(image):
    for at, size, digest in (
            (0x800693FC, 0xc4, "92cbdc2d4b6e5efc0927794ce9d7bf6c2aff94e90daa83d0fd05079622688eb9"),
            (0x800694C0, 0x28, "e980d963242e2be1f9873a510c776a99d7a4848dbf56f6541653328f0c7a1194"),
            (0x8006A750, 0x64, "0512ba29e89a10d5dc9786ce20496633ed39f7b752b7c0313fa5afa0673e7233"),
            (0x800612E0, 0x58, "2359dfdcfab97752bc2765a3d43d82daab49dfdc600c11f70a2c4fc1ac10568f"),
            (0x80061338, 0x1b8, "b1312388c8c5df27c09b2080217e0340511632a332c27ebb2eb565d35b599966"),
            (0x800614F0, 0x70, "ef7aeeff0a2e25d14e95417b2b05ed18707f0c3899962b047b07baea8b77caf8"),
            (0x80061560, 0x22c, "38362458c2adfd2c750e5aa411794cf0b7edc450d0d00709dd27e129fc561497"),
            (0x8006178C, 0x58, "88193c5832240a55574de7642def2d165722b1f8152c0664eeec27c0f164c5f5"),
            (0x800617E4, 0x198, "76613f48db79105acd62e29e44911524e10744cdedeb94e44a23fb111e747e08")):
        if sha256(image.read(at, size)).hexdigest() != digest:
            raise ValueError(f"ordinary air dash handler at {at:08X}")


def sound_key(banks):
    tone = tone_candidate(37, banks)
    if (tone.get("bank") != "snd_com01" or tone.get("tone_record_sha256") !=
            "f58448c78c382cd2582408db67809df569f712e082233b7d92b7d01aa2f303c6"):
        raise ValueError("air dash tone mismatch")
    return tone["bank"], tone["tone"]


def ordinary_route(image, profiles, binding, rules):
    lines = rules.splitlines()
    if (not profiles or binding["status"] != "one-static-slot-0-record" or
            lines.count(b"variant=normal") != 1 or
            sum(line.startswith(b"movement=grounded-v1|") for line in lines) != 1 or
            sum(line.startswith(b"dash=") for line in lines) != 1 or
            any(line.startswith((b"dash-policy=", b"body-motion=", b"cruise-boost=", b"powered-flight=",
                                 b"fly-toggle=", b"air-dash=none")) for line in lines)):
        return None
    movement = profiles[0]["movement_type"]
    # 800693FC explicitly refuses types 2 and 5 even when the rows exist.
    # A separate glide selector is outside the ordinary burst.
    if movement not in (0, 1):
        return None
    for p in profiles:
        if p["movement_type"] != movement or p["configured_lanes"] & 3 != 3:
            return None
        if image.read(int(p["config"], 16)+1, 2) != bytes((movement, p["configured_lanes"])):
            raise ValueError("air dash movement type mismatch")
        if not (route(image, p, 15, WINDUP) and route(image, p, 16, DRIVE) and route(image, p, 17, RECOVERY)):
            return None
    return movement


def bind_sound(image, profiles, binding, files, pcm):
    rules = files["gameplay.txt"]
    movement = ordinary_route(image, profiles, binding, rules)
    if movement is None:
        return None
    # The lower first visit requests program 0:10, then cue 37 regardless
    # of +7CD point policy. No new request at the selector-16 handoff.
    path = "audio/air-dash.pcm"
    if (path in files or b"air-dash-sound=" in rules or not 0 < len(pcm) <= 48000*4*3 or len(pcm) % 4):
        raise ValueError("conflicting or invalid air dash PCM")
    rules += f"air-dash-sound={path}\n".encode("ascii")
    if len(rules) > 16 << 10:
        raise ValueError("air dash sound gameplay byte budget")
    files.update({path: pcm, "gameplay.txt": rules})
    return dict(movement_type=movement, selector=15, site="80061460", cue=37, path=path,
                trigger="windup" if b"air-dash-windup=" in rules else "native burst entry",
                retail_behavior_verified=False)
