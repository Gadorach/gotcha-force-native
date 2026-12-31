"""Check Ninja equipment cues, neutral B, hand contacts and projected children offline."""
from argparse import ArgumentParser
from dataclasses import replace
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import struct
import subprocess

from tools.analyze import reaction_emit, reaction_installer_tables, reaction_melee, retail_capsule_pair
from tools.analyze import retail_dragon_art as art, retail_target_hud
from tools.analyze import contact_impact_visuals, contact_sound, retail_remote_area_damage as amounts
from tools.analyze.gred_animation_controller import decode_program
from tools.analyze.retail_action_input import archive_stamp, request_tables, verify_archive
from tools.analyze.retail_action_links import ActionLinker
from tools.analyze.retail_action_tables import action_candidates
from tools.analyze.retail_code_atlas import CLOSE_SUBTABLES, read_bounded
from tools.analyze.retail_ninja_bomb_test import MOTION_SHA256, PILOTS, POSE_BANKS
from tools.analyze.retail_ninja_presentation import BODY, CONFIGS, PREFIX
from tools.extract.battle_initial_target import SOURCE_SHA256
from tools.extract.pzz import PzzArchive
from tools.extract.retail_borg_placeholders import open_regular
from tools.extract.retail_borg_roster import BLOCK_LIMIT, MEMBER_LIMIT, RangeFile, RetailArchive, bank_clips, clip_timing, levels
from tools.extract.source_image import DolImage


def check_banks(archive):
    assert archive.names[art.EFFECT_MEMBER] == art.EFFECT_NAME
    data = archive.payload(art.EFFECT_MEMBER, MEMBER_LIMIT)
    assert sha256(data).hexdigest() == art.EFFECT_SHA
    effects = PzzArchive(RangeFile(BytesIO(data), 0, len(data)))
    banks = []
    for slot in (1, 2):
        size, digest, _ = art.EFFECT_BLOCKS[slot]
        banks.append(effects.read(slot, size)[0])
        receipt = art.record_receipts(banks[-1], (15, 16))
        assert receipt["archive_sha256"] == digest
        for record in receipt["records"].values():
            assert record["material_table_offset"] is not None
            assert record["joint_table_offset"] is None and record["shape_table_offset"] is None
    return banks


def check_quad_pairs(image):
    retail_capsule_pair.verify_source(image)  # pair loop, scratch and swapped dispatch
    for at, size, pin in (
        (0x8002BB14, 0xE80, "9aa80c3f876242ebee4cbf8afd5ede6938e90b767f8da7f4f8d9ab6d4fad1911"),
        (0x8003D3E8, 0x5C, "029c02b480e2afb11381d7ff2f595f03c46dabff6c4a410a249d2b4eb53ef1af"),
        (0x8003D444, 0x5C, "38e165f8b714575694c3f29ce4efea45dd1b1f16c3b10e3900e39fe2fb2b8902"),
        (0x800562B8, 0x5A4, "f2cd0805aa1b4be0c29b96adf31b92c0f289b243496d863c0262909316ad7e95"),
        (0x8005C290, 0x214, "7483434c1849ecd1a10b99e10c8b58f71daa7568f273ebf8f29f0be4dc2a8bc6"),
        (0x8005C4A4, 0x24, "6206ef3fc7d97b099f2254eba91399eec79cb381d1fc4aaf9b7db0bd07e052a7"),
        (0x8005F00C, 0x108, "619f4f7f6f1100f60d23698aa9e81befea58a22a9622131a99cf6afb9a08bec2"),
        (0x8005EFC4, 0x48, "ac52dba33e0853b0f66113fbe7b79af39495cb15ba707004ac296cf9a58a002a"),
        (0x8005C694, 0x15C, "9bf7fda439176e6b1264d4f63736c71ea95b7478df8f00be3b08b77491a53814"),
        (0x8006A6FC, 0x54, "4efe53e520303e6ad0cf238f8a53d503a8f6ad394e161cc93649b7484b847b0c"),
        (0x8006A750, 0x64, "0512ba29e89a10d5dc9786ce20496633ed39f7b752b7c0313fa5afa0673e7233"),
        (0x8006F4F8, 0x114, "9bedc00559917b9e5fa76d02977c59be604bed473605fc394e3df7af750ee800"),
        (0x8002E2A8, 0x1628, "3f79bf55474f2fdc4d39b4436d481b713312b1477289db13deb902ffa26c0f1e"),
        (0x8002F8DC, 0x33C, "a43da7a452462e71cf27cdfe9965001b9dfb306fdc5c693d6df8f4d2df14bb00"),
        (0x8018214C, 220, "e0996eb254bae537b09699eb277bae355de21bc2c2035d93c6dc9f0cae561a1c"),
        (0x800055FC, 52, "74fb9a01b91b2d60cd400a8a96d2781782ea688ddd992f4e5eb472d4b9426438"),
        (0x800DB250, 0x128, "093657bd03d7325ead28f19fce94eb88daec1ff4e2e0b6770ff9501cd3901f00"),
        (0x8002FC18, 0x164, "76dee0c8c25e606d371e2a7931a29771a501b4a5efc45f88bfd89e1e1e8b42b4"),
        (0x800300BC, 0x28C, "2c64eae85e2f68d6781125747ab25ab24d96f9c16c1e93df52b92b38fe2380a5"),
        (0x800452A0, 0x44, "cda6ef97281052cb1f03422007ce4b07056ec9232342bd6e0c2fd6c07fdd38b8"),
        (0x8003CD5C, 0x68C, "1fd4f5caf696aa9186854337a027168749f4b834fbeab71e80852cfbffab54f2"),
        (0x800061A8, 0x90, "f1a0941aa2ce27962b30db6375917ea93462b874ba38df979c2d67d4cbbce865"),
        (0x80099E94, 0x248, "ed6f2154d9aa01d067535f5c88b22bb4e8c6bcd744a9fee81020375a4e4ce721"),
        (0x8008AC80, 0xA0, "f85afb8421b5ea6a3f0dd5d948b3f6d915d7725f531ed1784be281e1e7334db0"),
        (0x80030500, 0xD8, "7ac306d984c3e0161de2c58373ddafab7c4603b0cd4a0da50d522f84cf285169"),
        (0x80031E50, 0xE0, "b9787b69550f502fe5cda0e433a80ee1b1eb949399575b921287b52d40a72d7b"),
        (0x80039564, 0x3D4, "c77a18994e99531e710aa5c899aac958e7a0757ea5fc6a3da9e42eb393b984da"),
        (0x8003BD88, 0x2F8, "f260f01f90ab8fd0abd7b1b97114127871f734b533662e7b85c2609683a62ea5"),
        (0x8003C080, 0x358, "0de03a444497ee67bd93a045c37c2da13b58ec4f987649333e153ac0e4df6434"),
        (0x8003A260, 0x58, "6f8cf252f6237e52b78b40e508797ccfc2ff65215783cbdf8b67f59154eb0ef0"),
        (0x8003A2B8, 0x144, "61560472027aad3eeda3f2003b9af2313f5a794f55c1bbc9c6470fccbad434e5"),
        (0x80030C30, 0x3B0, "687553d7bc8a9a86b777d71d85d2a38084bd5fb5ae6cb1014549e7424e598281"),
        (0x80031F30, 0x33C, "85c9e06b83bddb1892bf6890599200fcf6742cefd7dba0b38edf70398e0715ca"),
        (0x80038B34, 0xA30, "c5cab6d2116684b5b0092d8c18df08ed76a0f384188155b6788ad345a2580a66"),
        (0x80039AEC, 0x134, "34a98991b5f94e53f4d2db6d97ac25b4da1cf082066462ffda3a14ba4e9f1607"),
        (0x80039DA4, 0x1C8, "49211bdef98464db15d88feb784a88e40f3511b5e5c00e8444c3bb299898f66c"),
    ):
        assert sha256(image.read(at, size, "text")).hexdigest() == pin
    assert image.read(0x80436FC0, 4) == struct.pack(">f", .01)
    assert image.read(0x80436FAC, 4) == struct.pack(">f", 60)
    assert image.read(0x8031227C, 8) == struct.pack(">II", 2, 0x80312210)
    assert image.read(0x80436F78, 8) == struct.pack(">ff", 1, .5)
    assert image.read(0x80437444, 8) == struct.pack(">ff", 0, 60)
    assert image.read(0x802D3580, 4) == struct.pack(">I", 0x8005C4A4)
    assert image.read(0x802D35A8, 8*4) == struct.pack(">8I", 0x8005C810, 0x8005C95C, 0x8005CA80, 0x8005CA80,
                                                    0x8005CC00, 0x8005CC00, 0x8005CE14, 0x8005D0A8)
    assert image.read(0x8003A0C8, 4, "text") == bytes.fromhex("4e800020")
    assert image.read(0x802CFF98, 16) == struct.pack(">4I", 0x8003A0C8, 0x8003A0CC, 0x8003A260, 0x8003A2B8)
    for attack, body, code, handler in (
        (0, 0, 0, 0x80030500), (0, 2, 2, 0x80030A3C),
        (2, 0, 0x82, 0x80030A3C), (2, 2, 7, 0x80031E50),
        (3, 0, 0x83, 0x80030C30), (3, 2, 0x88, 0x80031F30),
    ):
        assert image.read(0x802CFF68 + ((attack << 3) | body), 1) == bytes([code])
        assert image.read(0x802CFF2C + 4*(code & 127), 4) == struct.pack(">I", handler)
    assert image.read(0x802DA708, 7) == b"\x10" * 7  # class 3, ordinary carrier groups
    assert image.read(0x802D0074, 4) == struct.pack(">I", 0x8002E56C)
    assert image.read(0x802D012C, 44) == struct.pack(
        ">11I", *(0x800397D4 if i in (1, 2) else 0x800397B4 if i in (4, 8) else 0x800397F4
                  for i in range(11)))
    assert image.read(0x80433688, 5) == bytes([0, 1, 3, 2, 0])
    assert image.read(0x802D00F8, 52) == struct.pack(
        ">13I", 0x800391F4, 0x800394EC, 0x800394EC, 0x800393E0, 0x80039264, 0x800394EC,
        0x800393E0, 0x800394EC, 0x8003943C, 0x80039370, 0x80039494, 0x80039318, 0x800392BC)
    assert image.read(0x80436F78, 8) == struct.pack(">2f", 1, .5)
    assert image.read(0x80436F9C, 4) == struct.pack(">f", 2)
    assert image.read(0x80436FC0, 8) == struct.pack(">2f", .01, .001)
    assert image.read(0x80436FC8, 4) == struct.pack(">f", 80000)


def check_ground(image):
    retail_target_hud.qualify(image)  # includes the +838 producer and 6AE60
    for at, size, pin in (
        (0x800699D8, 0x1C0, "d480de32c433995e4df05f3c20cfb37f601af502d64f7ce0024a32d6cadd0ce3"),
        (0x80069DD0, 0x334, "d93fa15771472bd5da2e3a0cfb665cf08638b7c0b8afca3cd120df3af32a950d"),
        (0x8006A104, 0x36C, "ea385c2f08fe5bf517fa2051c084dead9c1a56e8e68db9ace5bf8e3ac2b53eab"),
        (0x8006BDA8, 0x1D8, "175c8cf36b7dc4bb7bc5c76ce86651b067ff08ff5cfdc0eb0c394411acb28dc9"),
        (0x8006660C, 0xBC, "0805ebaf566c682fe0604a684e4de825f78cdc1cbafc9ceea69d1de44bbb9004"),
        (0x80066838, 0x120, "7c155cd452321671020f35375b10e4def52405c25175a259b8d88d6d4c135878"),
        (0x800FED6C, 0x550, "70793d70c16cdc12ad60cb5b4e162b17fe98a6aed559a22dbab1e50eb143887a"),
        (0x800670DC, 0x234, "6c6a07dc509880f833baaa6e15c2115ba88791863783bf67d314910f4a856c22"),
        (0x8006D144, 0x64, "9192553250e34d5b4747df230f7eea747fbdeaa373bdf5436c086e45021c8707"),
        (0x8006ED8C, 0x50, "20e4768ce6e7575769348491cb39b43c99f49cf015f958a4e5c8a3ace170bbe3"),
    ):
        assert sha256(image.read(at, size, "text")).hexdigest() == pin
    assert image.read(0x80437670, 12) == struct.pack(">3f", 1, .25, 20000)
    assert image.read(0x804375EC, 4) == struct.pack(">f", .0001)
    assert all(image.read(config+0xb8, 3) == b"\1\0\1" for config in CONFIGS)
    presses = [(r["actor_request_mask"], r["request_pulses"]) for r in request_tables(image)[0]
               if r["pad_mask"] == 0x200 and r["condition"] == "fresh-all"]
    assert presses == [(0x20, 1), (0x40, 1)]


def native_step(image, linker, commands, choice):
    # Keep GFMP3 motion-only. Carry the entry allocation and the lane-zero
    # class requests alongside it, indexed by the wait that releases them.
    allocation = bytes.fromhex(commands[0]["raw"])
    assert allocation[0] == 10 and len(allocation) == 4
    motion, events = bytearray(), bytearray()
    wait = None
    for cmd in commands[1:]:
        raw = bytes.fromhex(cmd["raw"])
        if raw[0] == 17:
            assert raw[1] == 0 and wait is not None
            events.extend(struct.pack(">H", wait) + raw[2:])
        else:
            assert raw[0] in (0, 1, 2, 3)
            if raw[0] == 0:
                wait = len(motion)
            motion.extend(raw)
    descriptor = image.read(linker.table_choice(POSE_BANKS[2], 3, choice-1), 20)
    assert motion[:3] == bytes((1, 3, choice-1))
    return descriptor + allocation[1:] + struct.pack(">BH", len(events)//4, len(motion)) + events + motion


def response_bank(image, model, actor, reactions):
    """Controlled mirrors/round settings, actual row, matrix and ladders. No live battle implied."""
    assert len(actor) == 432 and actor[156:159] == bytes([1, 1, 0])
    assert actor[:4] == struct.pack(">hh", 500, 100)
    assert all(image.read(config + 3, 2) == b"\0\0" for config in CONFIGS)
    pairs, = struct.unpack(">I", image.read(0x802D3B10, 4))
    assert pairs == 0x802D3FF8 and image.read(pairs + 2*46, 2) == bytes([0, 62])
    cost_base, = struct.unpack(">I", image.read(0x802DD3B4, 4))
    assert model in (0, 10) and levels(image, model)[0][0] == (150 if model == 0 else 180)
    assert image.read(cost_base + 12*model, 2) == struct.pack(">h", 150)
    assert all(reactions[24*i:24*i+8] == struct.pack(">HH4B", 40, 100, 100, 100, 0, 0) for i in (2, 3, 4))
    assert [reactions[24*i+9:24*i+11] for i in (2, 3, 4)] == [bytes([v, 128]) for v in (2, 4, 1)]
    visuals = contact_impact_visuals.recover(image)
    assert [visuals["descriptors"][str(i)]["variant"] for i in (2, 4, 1)] == [0, 2, 0]
    sounds = contact_sound.recover(image)
    sizes = contact_sound.configuration_samples(sounds, image, [f"{i:08X}" for i in CONFIGS])
    assert [s["size"] for s in sizes] == [1., 1.] and contact_sound.normal_pairs(sounds, 128)[0] == (0, 48)
    tiers = image.read(0x802C7CA0, 256)
    assert sha256(tiers).hexdigest() == "cc6f06a453579d06c7014a0b1e306ce28e5000ea892aef95788beacb8d7257ba"
    # Both banks use the same test HP, Force, rank and difficulty mirrors.
    credit, defense = (amounts.Actor(side, side, f"{model:04X}", side, 0, 7, 150, 150, 150, 300, 300,
                                    0, 0, tuple(actor[156:159]), amounts.ONE, 0) for side in (0, 1))
    hit = amounts.Hit(40, 0, 0, 1, 0, amounts.ONE, 2, 0, 1, 0)
    outgoing = amounts.probe_bank(image, credit, "credit_difficulty", "attacker_rank", "attacker_hp_row",
                                  hit.hp_row, "team_force_row", hit.force_row)
    cls, hp, force = defense.selectors
    incoming = amounts.probe_bank(image, defense, "defender_class_row", "receiver_rank", "defender_hp_row_157",
                                  hp, "defender_force_row_158", force, cls)
    factors = bytes.fromhex("".join(outgoing[4:] + incoming[4:]))
    expected = bytearray()
    for tier in range(64):
        receiver = replace(defense, tier=tier)
        request, _, before_min, _, _ = amounts.evaluate(image, hit, credit, receiver)
        expected.extend(struct.pack(">HI", request, int(before_min, 16)))
    return factors + struct.pack(">f", amounts.model.matchup_cell(image, model, model)) + tiers + expected


def check_model(image, archive, model, native, roster, effects):
    member, digest, *_ = PILOTS[model]
    bank, actual = archive.member(member, model)
    assert actual == digest
    motion = bank.read(3, BLOCK_LIMIT)[0]
    assert sha256(motion).hexdigest() == MOTION_SHA256
    clips = [row for row in bank_clips(motion) if row[:2] in ((1, 1), (1, 2))]
    assert clips == [(1, 1, 84480), (1, 2, 95744)]
    times = clip_timing(motion, clips)
    assert [row["authored_end_frames"] for row in times] == [[59], [46]]
    assert all(row["animated_joint_count"] == row["public_joint_count"] == 20 and
               row["aobj_flags"] == [0] and not row.get("strict_metadata_refusals") for row in times)
    hit = reaction_emit.qualified_hit_block(archive, model)
    installer, table = reaction_installer_tables.model_table(image, model)
    assert (installer, table) == (0x8006F4F8, 0x802D4160)
    assert hit[:17] == bytes(range(16)) + b"\xff"
    receiving = [(i, *struct.unpack_from(">BBHH", hit, 32 + i*80)) for i in reversed(range(16))]
    assert [r for r in receiving if r[3] & 2] == [
        (13, 2, 10, 2, 0), (12, 0, 9, 2, 0), (11, 2, 6, 2, 0), (10, 0, 5, 2, 0),
        (9, 0, 2, 2, 0), (7, 0, 3, 0x602, 0), (6, 0, 12, 0x402, 0),
        (5, 2, 18, 0x406, 0), (4, 2, 15, 0x406, 0)]
    reactions = image.read(table, 5*24)
    assert reactions[16:20] == bytes(4)
    for i, flags, mode in ((2, 1, 2), (3, 2, 4), (4, 1, 3)):
        row = reactions[24*i:24*(i+1)]
        assert (row[8], row[11], row[13], row[16:20], row[22]) == (4, flags, mode, b"\0\1\0\0", 0)
        assert (row[14], row[20], row[21]) == (0 if i == 4 else 4, 0, 40 if i == 3 else 24)
    linker = ActionLinker(image, {}, ())
    assert linker.read_word(CLOSE_SUBTABLES[model == 10]) == 0x80070670
    approach = image.read(0x802D3BFC, 24)
    assert approach == struct.pack(">IfI3f", 1, 150, 20, .95, .95, .8)
    actor = bank.read(0, BLOCK_LIMIT)[0]
    damage = response_bank(image, model, actor, reactions)
    turn = actor[0xac:0xae]
    ranges = actor[0x140:0x14c]
    assert ranges == struct.pack(">3f", 800, 800, 800)
    cap = image.read(CONFIGS[0]+0x54, 4)
    assert turn == struct.pack(">h", 2560)
    assert cap == image.read(CONFIGS[1]+0x54, 4) == struct.pack(">f", 40)
    assert image.read(0x804392B0, 12) == struct.pack(">3f", 60, 0, -1)
    assert image.read(0x804392C8, 8) == struct.pack(">2f", 3, 1/16)
    steps, children = [], []
    profiles = action_candidates(image, installer, model)["profiles"]
    configs = [p["config"] for p in profiles]
    assert sorted(configs) == [f"{addr:08X}" for addr in CONFIGS]
    for profile in profiles:
        assert profile["program_and_descriptor_roots"] == [f"{addr:08X}" for addr in POSE_BANKS]
        neutral, = [r for g in profile["groups"] if g["group"] == "B-close"
                    for r in g["rows"] if (0, 0) in map(tuple, r["contexts"])]
        assert (neutral["state"], neutral["substate"], neutral["selector"], neutral["handler_pair"]) == (1, 0, 44, [61, 0])
    for i, (site, waits, first, last, point, pitch) in enumerate((
        (0x800FEEA4, [3, 6, 13, 17, 27], 19, 21, (30, -20, -10), 24),
        (0x800FF10C, [3, 9, 11, 20], 13, 16, (40, -10, -30), 40),
    )):
        choice = i + 1
        address = linker.table_choice(POSE_BANKS[0], 3, choice)
        program = decode_program(linker.data, address, max_commands=32, max_span=128)
        commands = program["commands"]
        assert program["status"] == "terminal_wait"
        assert linker.descriptors(POSE_BANKS, 3, 3, choice)[0] == (
            (1, i, 0, 0, ((0, 1, choice), (1, 1, choice))),)
        assert bytes.fromhex(commands[1]["raw"])[3:5] == bytes((choice, 4))
        thresholds, events = [], []
        for command in commands:
            if command["kind"] == "wait" and command["raw"].startswith("0002"):
                thresholds.append(int(command["raw"][4:], 16))
            if command["kind"] == "class_event":
                events.append((thresholds[-1], command["raw"]))
        assert thresholds == waits and events == [
            (3, "11000200"), (waits[-2], f"110001{i:02x}"), (waits[-1], "11000300")]
        assert bytes.fromhex(commands[-3]["raw"])[:4] == bytes((2, 255, 255, 255 if i == 0 else 0))
        steps.append(native_step(image, linker, commands, choice))
        source = {"pose": {"request_site": f"{site:08X}", "request_mask": 15},
                  "program_addresses": [f"{address:08X}"]}
        binding, reason = reaction_melee.recover(image, hit, table, source, configs)
        assert binding and set(binding["config_masks"].values()) == {3}, reason
        contact, = binding["contacts"]
        group = 2+i
        assert contact["queue_group"] == group and contact.get("unmapped_secondary_state", 0) == 127*i
        step, = contact["steps"]
        assert (step["step"], step["index"], step["mode"], step["pitch"]) == (group, group, 4, pitch)
        assert image.read(table+24*group+16, 2) == b"\0\1" and image.read(table+24*group+22, 1) == b"\0"
        offset = reaction_emit.STEPS + step["step"]*reaction_emit.STEP_SIZE
        assert struct.unpack_from(">BBHhhh2x4f", hit, offset) == (0, 7, 1, group, first, last, *point, 60)

        # 8006F99C indexes the two event rows by model-specific column.
        key = image.read(0x80437700 + 3*i + (2 if model else 0), 1)[0]
        assert key == (41 if model else 8) + i
        row = image.read(0x802F3DD8 + 60*key, 60)
        assert struct.unpack_from(">BBhhh8fhH", row) == (
            15, 16, 0, 4, 15, 0, 100, 50, 30, -2, .25, .25, .25, -8192*i, 1)
        assert row[44:] == struct.pack(">IIIhH", 0, 0, 0, -1, 0)
        children.append(row)
        child, = reaction_emit.resolve_group(image, hit, table, 4)
        assert (child["step"], child["index"], child["mode"]) == (6, 4, 0)
        assert struct.unpack_from(">BBHhhh", hit, reaction_emit.STEPS + child["step"]*reaction_emit.STEP_SIZE) == (
            3, 0, 1, 4, 0, -1)
        assert struct.unpack_from(">16f", hit, reaction_emit.STEPS + child["step"]*reaction_emit.STEP_SIZE + 12) == (
            0, 0, 650, 5, -150, 0, -750, -50, 0, 0, 150, 0, -750, 50, 0, 0)
        reaction = image.read(table + 24*child["index"], 24)
        assert reaction[16:18] == b"\0\1" and reaction[22] == 0
        print(f"{model:04x} 3:{choice}: both lanes 1:{choice}, hand {first}..{last}, "
              f"projected key {key} after wait {waits[-2]}, separate group 4", flush=True)
    if native:
        folder = roster / f"gg4e08-{model:04x}" / "visual"
        pose = {0: "10c2a96c3c726cf2206b5b844709be93daf3065df49b3f5b8b8c9796aeeab81d",
                10: "b3013f4d1f1fc8f4bcfa68dc3fe4bbbee45e1f9ca29edca5d947679906abea8f"}
        inputs = []
        for suffix, digest in (("hsd", BODY[model]), ("prefix", PREFIX), ("pose", pose[model])):
            data = read_bounded(folder / f"body.{suffix}", 4 << 20)
            assert sha256(data).hexdigest() == digest
            inputs.append(data)
        x = linker.table_choice(POSE_BANKS[0], 4, 0)
        assert x == 0x802BE5EE
        commands = decode_program(linker.data, x, max_commands=20, max_span=128)["commands"]
        equipment = b"".join(image.read(linker.table_choice(POSE_BANKS[2], group, 0), 20)
                             for group in (4, 0)) + b"".join(bytes.fromhex(c["raw"]) for c in commands)
        inputs.extend((motion, hit, approach + turn + cap + ranges + b"".join(steps), equipment,
                       struct.pack(">H", model) + reactions + b"".join(children), damage, *effects))
        payload = b"".join(struct.pack(">I", len(data)) + data for data in inputs)
        subprocess.run([native.resolve(), "--bank"], input=payload, check=True, timeout=60)


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("dol", type=Path)
    parser.add_argument("afs", type=Path)
    parser.add_argument("--native", type=Path, help="built borg_melee_chain test")
    parser.add_argument("--roster", type=Path, help="converted Ninja package directory")
    args = parser.parse_args()
    if bool(args.native) != bool(args.roster):
        parser.error("--native and --roster must be supplied together")
    if not __debug__:
        parser.error("source assertions must be enabled")
    image = DolImage(read_bounded(args.dol, 8 << 20), SOURCE_SHA256)
    check_ground(image)
    check_quad_pairs(image)
    with open_regular(args.afs) as stream:
        before = archive_stamp(stream)
        verify_archive(stream)
        archive = RetailArchive(stream)
        effects = check_banks(archive)
        for model in PILOTS:
            check_model(image, archive, model, args.native, args.roster, effects)
        assert archive_stamp(stream) == before


if __name__ == "__main__":
    main()
