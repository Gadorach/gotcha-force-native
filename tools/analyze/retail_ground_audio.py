"""Ordinary lower-body sound requests on qualified animated normal rigs."""
from hashlib import sha256
import struct

from tools.analyze.retail_motion_roles import HANDLERS, alternate_dash_source_matches, ordinary_dash_source_matches
from tools.analyze.retail_movement_operands import ACTOR_BYTES
from tools.analyze.retail_projectile_sfx import tone_candidate


def source_tones(image, banks):
    # Initial setup and model replacement both copy config[1] to actor+661.
    for at in (0x800562F0, 0x8006A91C):
        if image.read(at, 12) != bytes.fromhex("807f04b088030001981f0661"):
            raise ValueError("ground sound movement type producer")
    if not ordinary_dash_source_matches(image) or not alternate_dash_source_matches(image):
        raise ValueError("ground sound dash entry handlers")
    for at, size, digest in (
            (0x8005F978, 0x118, "5a03af8ca6b2fd72aaa488dcb7f031c19860dd6de3522db7d9d7bacc4e610f6c"),
            (0x8006A750, 0x64, "0512ba29e89a10d5dc9786ce20496633ed39f7b752b7c0313fa5afa0673e7233"),
            (0x8005FAF0, 0x314, "c0b779ce414959e90194cd49da7613628ad1ccc06db304cbd2d8a181b53a7afa"),
            (0x80061F50, 0x334, "a0303164f9ff36232171cdf0142b752dcc55379c058bbad7c1363d8065853083"),
            (0x8005FECC, 0x304, "32a4f703f32fac7eae3625b95009e0d9cabddbc9241e68c7d8eee1eb174220ff"),
            (0x800677B0, 0x220, "09ab80886742547a9862056d729a3b23984007549f8cd636ea2d5cf3e63bf246"),
            (0x80065E64, 0x4c, "639d986cce7856b16e4cc71c6a88e2b20df50b7561a816f3e90805d96f37281f"),
            (0x80060228, 0x154, "6aea155fb310e59309a9ded7745296119e2933376552ba2331cdcd0973b289cf"),
            (0x800F07E8, 0x6c, "695043a7a8d86bbc1e51ea0fb4fa701ff7503c74adde7dc20413471b1ceef271"),
            (0x800F061C, 0xd4, "2fe767cfa30b31735d2836466da0a707d7e32800d4d44324263ed5190518b754"),
            (0x800F04B4, 0x78, "839c4c6e4469de152b62eef05230add8b4fcb5e3eab918ac7c61dca5632cca3e"),
            (0x800F036C, 0x54, "ef81b5c3d2e79825e2191621107327329cabc6651c9828613801b9f25230712f")):
        if sha256(image.read(at, size)).hexdigest() != digest:
            raise ValueError(f"ground sound handler at {at:08X}")
    if (image.read(0x80434410, 6) != struct.pack(">hhh", 15, 18, 22) or
            image.read(0x80439050, 4) != struct.pack(">f", .2)):
        raise ValueError("ordinary landing tone table or position factor")
    keys = {}
    for cue, digest in (
            (15, "e69249208f16738b564bb5ec2d5ba07f8780a5c9acd4fb4853c67822e2acf84a"),
            (18, "465594e1f29c59ab56a633b3c83ad9c415152677a1fe170c9b6bbeb573576086"),
            (22, "447c7961fd708b1f5deb5131a205d25a2c99e087fc44501111dc3f85c967f750"),
            (30, "716969ce10fc92db0a2386b1bd45e5acf1efccb2cbbef985a0abe30bb37b6617")):
        tone = tone_candidate(cue, banks)
        if tone.get("bank") != "snd_com01" or tone.get("tone_record_sha256") != digest:
            raise ValueError("ground sound tone mismatch")
        keys[cue] = tone["bank"], tone["tone"]
    return keys


def route(image, profile, selector, accepted):
    rows = [row for row in profile["roles"] if row["selector"] == selector]
    if len(rows) != 1:
        return None
    row = rows[0]
    state = row["states"][1]
    if state not in accepted or row["states"] != [state, state]:
        return None
    pair = accepted[state]
    table = int(profile["selector_table"], 16)
    if (row["handler_addresses"] != [f"{addr:08X}" for addr in pair] or
            image.read(table + 2*selector, 2) != bytes((state, state)) or
            any(image.read(base + 4*state, 4) != struct.pack(">I", addr)
                for base, addr in zip(HANDLERS, pair, strict=True))):
        raise ValueError("ground sound handler mismatch")
    return state


def bind(image, profiles, binding, actor, landing, files, pcm):
    rules = files["gameplay.txt"]
    lines = rules.splitlines()
    if (not profiles or binding["status"] != "one-static-slot-0-record" or
            lines.count(b"variant=normal") != 1 or
            sum(line.startswith(b"movement=grounded-v1|") for line in lines) != 1 or
            any(line.startswith((b"body-motion=", b"cruise-boost=", b"powered-flight=", b"fly-toggle="))
                for line in lines)):
        return None
    movement = profiles[0]["movement_type"]
    # Type 6 selects idle on floor contact; type 5 suppresses the landing
    # request. Neither has a qualified ordinary entry set here.
    if movement not in (0, 1, 2, 4):
        return None
    for profile in profiles:
        if profile["movement_type"] != movement or profile["configured_lanes"] & 3 != 3:
            return None
        if image.read(int(profile["config"], 16)+1, 2) != bytes((movement, profile["configured_lanes"])):
            raise ValueError("ground sound movement type mismatch")
    selected = binding["selected_record"]
    if not 0 <= selected < len(actor)//ACTOR_BYTES:
        raise ValueError("ground sound actor record")
    gate = actor[selected*ACTOR_BYTES + 0x41]
    entries = {}
    # A nonzero +41 sets +709 bit zero instead of requesting cue 30.
    # Dragon takeoff has its own held-button test before selector 5.
    if not gate and movement != 4:
        jump = {6: (0x8005FA90, 0x8005FAF0), 22: (0x80061EF0, 0x80061F50)}
        states = {route(image, p, 5, jump) for p in profiles}
        # Selector 4 completes its lower program before installing selector 5.
        # The native jump begins directly at the ascent entry.
        if None not in states and all(route(image, p, 4, {5: (0x8005F920, 0x8005F978)}) for p in profiles):
            entries["jump"] = (30, ["8005FD38" if s == 6 else "80062108" for s in sorted(states)])
        dash = {13: (0x80060BE8, 0x80060C48)}
        if movement == 0:
            dash[44] = (0x800646B0, 0x80064710)
        if (any(line.startswith(b"dash=") for line in lines) and
                not any(line.startswith(b"dash-policy=") for line in lines) and
                all(route(image, p, 12, dash) for p in profiles)):
            entries["dash"] = (30, ["80060DC0"])
    # Fall installs 80065E64 at +754. A successful contact calls it;
    # selector 7 then resets +544 for the next lower visit.
    selector = landing["source_selector"]
    tones = {0: 15, 1: 18, 0x82: 22}
    if selector in tones and all(route(image, p, 6, {7: (0x8005FE04, 0x8005FECC)}) and
                                 route(image, p, 7, {8: (0x800601D0, 0x80060228)}) for p in profiles):
        if (landing["fixed_gain_dispatch"] != bool(selector & 128) or landing["bank"] != "snd_com01" or
                landing["tone"] != tones[selector]):
            raise ValueError("ordinary landing selector mismatch")
        entries["landing"] = (landing["tone"], ["80060318"])
    if not entries:
        return None
    if any(line.startswith((b"movement-sound=landing|", b"movement-sound=takeoff|", b"ground-entry-sound="))
           for line in lines):
        raise ValueError("conflicting ground sound triggers")
    clips, requests = {}, {}
    for name, (cue, sites) in entries.items():
        path = f"audio/ground-{cue}.pcm"
        data = pcm.get(cue, b"")
        if path in files or not 0 < len(data) <= 48000*4*3 or len(data) % 4:
            raise ValueError("invalid or conflicting ground entry PCM")
        clips[path] = data
        requests[name] = dict(cue=cue, sites=sites, path=path)
        if name == "landing" and selector == 0x82:
            # Both branches keep the cue. Only the submitted source
            # position changes for a matching listener in 800F061C.
            requests[name].update(dispatch="800F061C", position_factor_bits="3e4ccccd", spatialized=False)
        rules += f"ground-entry-sound={name}|{path}\n".encode("ascii")
    if len(rules) > 16 << 10:
        raise ValueError("ground sound gameplay byte budget")
    files.update(clips)
    files["gameplay.txt"] = rules
    return dict(requests=requests, movement_type=movement, record=selected, operand_041=gate,
                scope="ordinary native entries, dry PCM", retail_behavior_verified=False)
