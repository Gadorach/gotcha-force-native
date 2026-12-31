"""Portable operands for the normal, two-seat neutral response experiment."""
from hashlib import sha256
import struct

from tools.analyze import contact_impact_visuals, contact_sound, retail_remote_area_damage as amounts
from tools.analyze.retail_action_links import ActionLinker
from tools.analyze.retail_ninja_bomb_test import POSE_BANKS
from tools.analyze.retail_ninja_presentation import CONFIGS, BODY
from tools.extract.battle_initial_target import SOURCE_SHA256
from tools.extract.native_bundle import fnv32


def programs(image):
    """Keep common keys and their complete returns, including local idle."""
    linker = ActionLinker(image, {}, ())

    def choice(root, group, index, size):
        return image.read(linker.table_choice(POSE_BANKS[root], group, index), size)

    rows, tails = [], []
    for group in (0, 1):
        for i in range(9):
            stream = choice(1, group, i, 40)
            if stream[:2] != bytes((1, 128+group)):
                raise ValueError("unexpected common reaction request")
            rows.append(stream[:28]+choice(3, group, stream[2], 20))
            tails.append(stream[28:])
    loops = [choice(3, 1, i, 20) for i in (17, 18)]
    landing = [choice(1, 2, i, 28 if i < 4 else 40)+choice(3, 2, i, 20) for i in range(6)]
    config = CONFIGS[0]
    return (image.read(0x802DD8A0, 64)+image.read(0x802D3664, 64)+image.read(config+0x58, 20)+
            image.read(config+0xb0, 8)+b"".join(rows+tails+loops)+choice(2, 0, 0, 20)+
            image.read(config+0x44, 20)+b"".join(landing))


def neutral_sound(image, rules, audio, files, receipt):
    """Both hands and both projected children use the same ordinary pair."""
    report, tones, samples, _ = audio
    configs = contact_sound.configuration_samples(report, image, [f"{c:08X}" for c in CONFIGS])
    rows = image.read(0x802D4160, 120)
    codes = {rows[i*24+10] for i in (2,3,4)}
    if (not configs or any(s["size"]!=1 for s in configs) or codes!={0x80} or
            rules.splitlines().count(b"contact-sound-band=0")!=1 or b"\nneutral-sound=" in rules):
        raise ValueError("neutral sound requires size-one normal receivers and ordinary impact codes")
    lane, base = contact_sound.normal_pairs(report, codes.pop())[0]
    paths = []
    for sound in (base, base+1):
        tone = tones[sound]
        pcm = samples[tone["bank"],tone["tone"]]
        path = f"audio/contact-{sound}.pcm"
        if files.setdefault(path,pcm)!=pcm:
            raise ValueError("conflicting neutral contact PCM")
        paths.append(path)
    receipt["neutral_sound"] = dict(lane=lane, sound_ids=[base,base+1], receiver_band=0,
                                    scope="ordinary neutral response duel; shared native mixer")
    return f"neutral-sound={lane}|{'|'.join(paths)}\n".encode("ascii")


def bind(image, model, actor, files, receipt, common, audio=None):
    body = files["visual/body.hsd"]
    rules = files["gameplay.txt"]
    if (image.sha256 != SOURCE_SHA256 or model not in BODY or sha256(body).hexdigest() != BODY[model] or
            sha256(common).hexdigest() != "b2e47e65efdea04e4aa0e1074bb53c4ef70ccc59b0906aeb52ac1b19aea1e71b" or
            len(actor) != 432 or actor[:4] != struct.pack(">HH", 500, 100) or actor[156:159] != b"\1\1\0" or
            actor[0x74:0x80] != struct.pack(">3f", 100, 100, -35) or
            b"\nvariant=normal\n" not in rules or b"\nneutral-contacts-preview=" not in rules or
            b"\nneutral-response=" in rules or "visual/response.gfnr" in files):
        raise ValueError("neutral response requires the exact normal contact and motion banks")
    for at, size, digest in (
        (0x80055AF8, 0xf0, "5eca6d71ae6260456e838656707ce1df89b2aee6d7e496b1322c7c6065120105"),
        (0x8003D3E8, 0x5c, "029c02b480e2afb11381d7ff2f595f03c46dabff6c4a410a249d2b4eb53ef1af"),
        (0x8002BBA4, 0x28, "dec824087ec4777b3d7da078ad9a844e1e18f415538d5fc4e9c647faed53f48f"),
        (0x8002BBE4, 0x94, "3b857cb95e7f54fbc929ac88d519950525cc5d885d4442badc715bd0600e82d4"),
    ):
        if sha256(image.read(at, size, "text")).hexdigest() != digest:
            raise ValueError("reaction counter owner changed")
    for base in CONFIGS:
        if (image.read(base+3, 2) != bytes(2) or image.read(base+0x44, 40) != image.read(CONFIGS[0]+0x44, 40) or
                image.read(base+0xb0, 8) != bytes((12, 2, 7, 11, 255, 255, 255, 255)) or
                [image.read(base+i, 1)[0] for i in (15, 34, 42, 50, 58)] != [12, 16, 19, 255, 255]):
            raise ValueError("unqualified reaction joint map")
    pair = image.read(0x802D3FF8+2*46, 2)
    cost = image.read(int.from_bytes(image.read(0x802DD3B4, 4), "big")+12*model, 2)
    sound = int.from_bytes(image.read(0x8031B834, 4), "big")
    if pair != bytes((0, 62)) or cost != b"\0\x96" or sound != 16:
        raise ValueError("unexpected interruption, cost or landing cue")
    peer, = set(BODY)-{model}
    # Declared lab settings: physical bank by side, rank 0 and setting 7.
    # Both credit and defense use real ladders, selected again at each visit.
    factors = bytearray()
    for side in (0, 1):
        row = amounts.Actor(side, side, f"{model:04X}", side, 0, 7, 0, 0, 0, 0, 0, 0, 0,
                            tuple(actor[156:159]), amounts.ONE, 0)
        outgoing = amounts.probe_bank(image, row, "credit_difficulty", "attacker_rank", "attacker_hp_row",
                                      0, "team_force_row", 0)
        cls, hp, force = row.selectors
        incoming = amounts.probe_bank(image, row, "defender_class_row", "receiver_rank", "defender_hp_row_157",
                                      hp, "defender_force_row_158", force, cls)
        factors.extend(bytes.fromhex("".join(outgoing[4:]+incoming[4:])))
    motion = programs(image)
    if sha256(motion).hexdigest() != "e536b9b71ab7c355f77f2bdcd8097df0fc79b56875a0127749e3ca4bcbf76dae":
        raise ValueError("neutral response motion or descriptor mismatch")
    data = (struct.pack(">4sIIIHH", b"GFNR", 1, fnv32(body), fnv32(common), model, peer)+actor[:4]+
            struct.pack(">H4B", sound, 12, 16, 19, 46)+pair+actor[0x74:0x80]+
            struct.pack(">ff", *(amounts.model.matchup_cell(image, model, other) for other in (model, peer)))+
            factors+image.read(0x802C7CA0, 256)+motion)
    if len(data) != 2992:
        raise ValueError("reaction data extent")
    payload = data+struct.pack(">I", fnv32(data))+common
    if b"\nko-force-cost=" not in rules:
        rules += b"ko-force-cost=150\n"
    effects, records = contact_impact_visuals.neutral_rows(image, files)
    if any(key in rules for key in (b"\nneutral-sparks=", b"\nneutral-wave=", b"\nneutral-flash-key=")):
        raise ValueError("duplicate neutral impact declaration")
    rules += b"neutral-response=visual/response.gfnr\n"+effects
    if audio is not None:
        rules += neutral_sound(image, rules, audio, files, receipt)
    if len(rules)>16 << 10 or b"\nko-force-cost=150\n" not in rules:
        raise ValueError("reaction profile budget or KO cost")
    files["visual/response.gfnr"] = payload
    files["gameplay.txt"] = rules
    receipt["neutral_response"] = dict(sha256=sha256(payload).hexdigest(), setting=7, rank=0, impact_records=records,
        banks=[0, 1], scope="unlinked opposing duel only; standalone KO; native body acceptance",
        retail_behavior_verified=False)
