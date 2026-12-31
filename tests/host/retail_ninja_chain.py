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
from tools.analyze.retail_ninja_presentation import BODY, CONFIGS, PREFIX, bind_ground_pulses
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
        (0x800669D0, 0xF0, "e2dc89715dc80f06710ee845da27194ed96bbf7e85f873a44e22e33ee63ba37d"),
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


def reaction_programs(image, archive):
    """Class-zero interruption, grounded programs and airborne motion through landing."""
    for at, size, pin in (
        (0x8005F114, 116, "eace7272981ee5b6fd18731b47b632c1b6fda12268471c425ec1cac45d213bf0"),
        (0x8005D258, 572, "6d96107b6116383f462de4bea0ef5ab408276d1ec339bafb81984cc066238873"),
        (0x8005D494, 1348, "c5d1e3f07f83af0c3147de6754948fe062778cacea9e5a0e3ac1f54a5407a88d"),
        (0x80066AC0, 408, "e1866b8d8e1cbc31681a64aa7bc3c31622846596ba7a2c41d39ea553bc7f1484"),
        (0x800B2190, 256, "7bd98e5bb7a8aeacb510dee8fdb75c2aea943b7ae401aab6245315270525d624"),
        (0x800F0854, 56, "2a0c94a258c1f6d9f9934d21589373d47550a75486ed6df7236917a98aa8e3f0"),
        (0x800487EC, 320, "89ff3f5e42d9fb00cbb2b9cd09864c30a2de70f0539ca93245827a290548571d"),
        (0x8004892C, 320, "45825fe21a2b1594eafc8a1ef52ac10aa72b1d8508c346421f228bc80482c8fa"),
        (0x8004A00C, 212, "943a91557593db9ea74d25db6555ccde8ada24fa808aa1dbb944ec4522be2f3f"),
        (0x8004A0E0, 236, "abdca69d60ff65d0d80845b5ccdef9bba21a58b12a96b798be72574a08cf2d38"),
        (0x8003D6E4, 640, "3788a13d2282f6b5ae753eb0d7f29c13289f305f35665a0122ce54e8e1fca7b3"),
        (0x8005EC04, 28, "570c26f71353d45c757788e9a23cf8edbd36366c05d5df00e17e6cde866b7686"),
        (0x80055DCC, 280, "7f60ab140ba8c7261c2ad34d87e1f41962e0c870e435a5c0efc12f216e6fb4a2"),
        (0x8004D08C, 360, "ba2fb11f03cbfae5126e2f32f33bae5fe2b01840191bd77d8e7348a507ae97e7"),
        (0x8003E0A8, 844, "4310809c29ad48750521ad16c4e2f47192b2c69b1d3dc357d613870af21d1708"),
        (0x80048A6C, 372, "fff083de27b4bc65ab27c9c732d7ec24031a4cc8cdb5ee698dbe2098ce9af0c2"),
        (0x8004A1CC, 288, "44e34c56b420814460ee60b3d67465a09817091e295a8697c74d6e6caa9fde25"),
        (0x8004B94C, 456, "eb174f015991c8786bb609ba168c208ad41e6213bb209a9eb37e4d35512e19b3"),
        (0x8004A830, 156, "57a704c321dfa38911e005c1bf0a9783635acd4916ea0e5071805984083770e7"),
        (0x8004A8CC, 532, "2da4f533bb5e7cb3ee7f530dae5f56ab60027846174ddd4824c05e5cb6077321"),
        (0x8004ADC8, 2468, "0b627d0c62a70e2379b50f4042806420a25bb3b199a48ad701719140d12fa319"),
        (0x8004ACDC, 236, "0051dcdd293da9bac65fb7946b5264033ab06d53e83b23cf3bef352e7b1d8ed2"),
        (0x8006A474, 128, "254ebfce2f18acfac6e7f3ba7fc926366c46d18bb2a1552513a0be08218b95ac"),
        (0x80049E58, 184, "373e73e020a9bdcb8900885a993e6efdf782aa8f79cb9b3a3a3bb02406f25b76"),
        (0x8004B76C, 392, "b1add0ae0c57f064da9c8f145855c05634c964bc248cb4a38e236da629ef83d2"),
        (0x8002CDA4, 160, "2dcecd916811217d411f21faca6a1ca97774fa3c65c5f3756bf92d230096a693"),
        (0x8004CD24, 720, "0d8fdecb40f550e2003f0a28a40d4399178851ca4f1901ba73d9039701267c80"),
        (0x800670DC, 564, "6c6a07dc509880f833baaa6e15c2115ba88791863783bf67d314910f4a856c22"),
        (0x800677B0, 544, "09ab80886742547a9862056d729a3b23984007549f8cd636ea2d5cf3e63bf246"),
        (0x80067310, 328, "cc123f004b6498c9df6beec59bfa70edc543dc2aa6981074c40be0f27f713a54"),
        (0x80059068, 208, "ea22383e1d48094534b9c882b22400b794423bdea5657be04bcfab050da3716c"),
        (0x8005C080, 220, "d2799370b60714d4fc372e37753264a0652bc9b0e3320faefa4b9aaa30ecc888"),
        (0x8005C15C, 308, "7b0a3baa7eba6c596c2d88fe9043c3e62650d71c861d90f78e655a69f9ade00d"),
        (0x8006F8D4, 124, "4ccbac4e8d12ed5170170d2a22cf769c48ea987bf07f061dadb8034f43804bfa"),
        (0x8005C810, 332, "965e1209bec88416c3313cc8428ccfd58643d20e56508dd8d4b02bef1a1efcaa"),
        (0x8005C95C, 292, "da8d6c18103747e0f81cba574a426802ebeff7fee238400ae734e7201f4715b7"),
        (0x8005EC20, 144, "85318a6f662f076bc842912396cc6ed796a6a31f940648bc41e4bb8c8e6de494"),
        (0x8005ECB0, 136, "9c9944e37b74a371f4013f9446a8e6f035c5d0b07fc018465309d7b5f77cc8f7"),
        (0x8005EE0C, 252, "3449676c957c2d10d802180e1c2c469d2d38e31a4be2c65a6d8c920df5cad00b"),
        (0x8005EF08, 188, "7ba5c91a57742770e4d4d5ddc2d55444156c3b25dbf6ae077ba626bbeeb65d7c"),
        (0x8005CC00, 532, "2cf6dea5aa479d100ed1212b66c59a900f3c93d71414090f759ed8caa7d906b6"),
        (0x8005ED38, 212, "ad266c2e36ef530ec801b109743f6c35590f9b296329d11652c0b22ba0c8e2e6"),
        (0x8005F188, 176, "0fa0f943d79b1f73907e11433758f4a41ca32b78348508dbc7f2372fd2e29fb3"),
        (0x80046510, 120, "8865986ff37bf5feb3a60b9a6efae47aa77b9118317a2966db083b4b3d3e4e06"),
        (0x8004BEB8, 360, "af8c9bb8f3fa6387ee864411f266f0757d936550f2ac0cfa50bfc3b2e35390a2"),
        (0x8004C298, 396, "42c560d248bf6cdff40bb3e0f93a73b6ce65af55eaef0fd4874a521daa6a2188"),
        (0x8004C424, 100, "be8ac95c75902d94a0afcbb214ac797ca8f501e0676336d015a424da509cc839"),
        (0x8004C488, 84, "f0408efcd1b500c334e09862a1a4f0209c4aab0205b2184750565a043cbe6eb3"),
        (0x8004D1F4, 80, "9e0f6e4ba064be40990771590bfc7bd13f3fa71b4299825c03df53932bf73bd2"),
        (0x8004D244, 772, "f2464189801b361f9fdadecff1325e0f69c9cb2c4b1c2101f64fabc1fc1e5128"),
        (0x8004871C, 208, "ed37e8d151614f6a73f92005849ef40d58ee6dd328e75914c862c4c6c9db29e4"),
        (0x8004A754, 220, "6029f652ed9d3b61961394341db00103e356b05aba56ad30d86c31f014e02fec"),
        (0x8004D548, 244, "f6d1ded4ca75a50c1df6bb8129391153a259d31bf80816e9c43a97306df249a0"),
        (0x8004AAE0, 508, "aae5c7bf30e44d0ec4f5da1da40c91f33dee3ee9094e47c2b43b0aaa155bdab5"),
        (0x8005A378, 520, "b6a3dfe9d8bf1b34fb4d470444385f1bbdafe4ba0596786d67699ca9e92ecd2f"),
        (0x80066EC0, 24, "f18a8b1390efd1596223654e9ccacfc7a8ccdfe04035ada3af8f9491e25f9c15"),
        (0x80066F1C, 212, "810d9d92c47f065f87635b21d1e83d5e6c9d4189c795bdee46265535999fe38d"),
    ):
        assert sha256(image.read(at, size, "text")).hexdigest() == pin
    assert image.read(0x802D3AD4 + 16, 4) == struct.pack(">I", 0x8006F8D4)
    assert image.read(0x802D35FC, 10) == struct.pack(">5h", 0, -16384, 0, 16384, 0)
    assert image.read(0x804375F8, 4) == bytes.fromhex("2edbe6fe")
    assert image.read(0x802D35CC, 8) == struct.pack(">II", 0x8005D258, 0x8005D494)
    assert image.read(0x80437460, 12) == struct.pack(">3f", .5, -1, .95)
    assert image.read(0x8031B834, 4) == struct.pack(">I", 16)
    assert image.read(0x802DA770, 1) == b"\0"
    for at, value in ((0x8043744C, -.4), (0x80437104, .5), (0x80437134, .7),
                      (0x804374CC, -.1), (0x80437470, -1.2), (0x8043712C, .05), (0x804373DC, .03),
                      (0x80437490, 20), (0x804374E4, 2), (0x804374B0, 5), (0x80437464, -1)):
        assert image.read(at, 4) == struct.pack(">f", value)
    ground, launch = image.read(0x802DD8A0, 64), image.read(0x802D3664, 64)
    assert ground == struct.pack(">16f", *range(0, 106, 7))
    assert launch == struct.pack(">16f", *range(8, 129, 8))
    config = CONFIGS[0]
    scales = image.read(config + 0x58, 20)
    dimensions = image.read(config + 0x44, 20)
    clear = image.read(config + 0xB0, 8)
    assert clear == bytes([12, 2, 7, 11, 255, 255, 255, 255])
    for base in CONFIGS:
        assert image.read(base + 1, 2) == b"\0\3" and image.read(base + 0xBE, 2) == b"\0\1"
        assert image.read(base + 0x58, 20) == scales and image.read(base + 0xB0, 8) == clear
        assert image.read(base + 0x44, 20) == dimensions
        assert [image.read(base + i, 1)[0] for i in (15, 34, 42, 50, 58)] == [12, 16, 19, 255, 255]
        assert image.read(base + 0xAC, 4) == struct.pack(">hh", 0x2800, 0x1800)
    common = archive.shared_assets()[0]["shared-common.motions"]
    assert sha256(common).hexdigest() == "b2e47e65efdea04e4aa0e1074bb53c4ef70ccc59b0906aeb52ac1b19aea1e71b"
    clips = {(g, i) for g, i, _ in bank_clips(common)}
    linker = ActionLinker(image, {}, ())
    rows = []
    tails = []
    idle = image.read(linker.table_choice(POSE_BANKS[2], 0, 0), 20)
    loops = []
    for i in (17, 18):
        descriptor = image.read(linker.table_choice(POSE_BANKS[3], 1, i), 20)
        assert descriptor[4:8] == descriptor[12:16] == bytes((129, i-8, 4, 0))
        assert (1, i-8) in clips
        loops.append(descriptor)
    assert image.read(0x802D3FF8, 2) == bytes([1, 1])
    for group, choices in enumerate(((0, 3, 1, 2, 4, 5, 8, 6, 7), (0, 2, 1, 2, 4, 5, 7, 6, 7))):
        for i, expected in enumerate(choices):
            start = linker.table_choice(POSE_BANKS[1], group, i)
            prefix = image.read(start, 28)
            assert prefix[0:2] == bytes([1, 128 + group]) and prefix[5] == (41 if group else 21)
            assert prefix[24:] == bytes.fromhex("0000ffff" if group else "0002ffec")
            descriptor = image.read(linker.table_choice(POSE_BANKS[3], group, prefix[2]), 20)
            assert descriptor[4:7] == descriptor[12:15] == bytes([128 + group, expected,
                                                                  2 if group and i in (1, 6) else 1])
            assert (group, expected) in clips
            rows.append(prefix + descriptor)
            tail = image.read(start + 28, 12)
            if group:
                assert tail == struct.pack(">6BhBBh", 1, 129, 18 if i in (0, 5) else 17, 0, 0, 31, 0, 0, 0, -1)
            else:
                assert tail == struct.pack(">6BhBBh", 1, 0, 0, 3, 20, 21, 0, 0, 1, 20)
            tails.append(tail)
    landing = []
    for i in range(6):
        address = linker.table_choice(POSE_BANKS[1], 2, i)
        assert linker.table_choice(POSE_BANKS[1], 2, i+1)-address == (28 if i<4 else 40)
        program = image.read(address, 28 if i<4 else 40)
        assert program[:3] == bytes((1, 130, i))
        descriptor = image.read(linker.table_choice(POSE_BANKS[3], 2, i), 20)
        assert descriptor[4:6] == descriptor[12:14] == bytes((130, i)) and (2, i) in clips
        landing.append(program + descriptor)
    return ground + launch + scales + clear + b"".join(rows + tails + loops) + idle + dimensions + b"".join(landing), common


def check_model(image, archive, model, native, roster, effects, recovery):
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
    assert actor[0x74:0x80] == struct.pack(">3f", 100, 100, -35)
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
                       struct.pack(">H", model) + reactions + b"".join(children), damage, *effects, *recovery))
        gameplay = read_bounded(folder.parent / "gameplay.txt", 16 << 10)
        if b"neutral-motion-sounds=" in gameplay:
            line, = [r for r in gameplay.splitlines() if r.startswith(b"neutral-motion-sounds=")]
            assert line.startswith(b"neutral-motion-sounds=ninja-bomb|22|23|45|")
            bank=bytes.fromhex(line.split(b"|")[-1].decode("ascii"))
            assert struct.unpack_from(">4sHHI",bank)==(b"GFSE",1,6,len(bank))
            assert int.from_bytes(bank[16:18],"big")==model
            table=int.from_bytes(image.read(0x802D3AD4+52,4),"big")
            at=36
            for script in (11,12,13,14,22,23):
                n=2 if script==23 else 1
                assert bank[at:at+4]==bytes((script,n,0,0))
                assert bank[at+4:at+4+8*n]==image.read(table+8*script,8*n)
                at+=4+8*n
            assert at==len(bank)
            expected={
                "motion-9":"5fdfca7a594515af37a31d5073c8d89e864a51e521ef3a04ecc1ed5da20e97ad",
                "motion-10":"d006e8ce2556c04875241dce8bca28359a13c772a6827c4b5ddb6a0cfa713bee",
                "motion-15":"4c612718f46e256fda7fbc0360a8ada8553c415d71228e28145de87245411cdb",
                "motion-103":"937db38c89534a25b012c6a1fee22749f0c3d77a9037ab136d510560c66410cf",
                "explosion":"960775662460101d690d16cbb5e44ded7c1dbc36534151e12c20f0405fe3df7c",
            }
            if b"neutral-landing-sound=" in gameplay:
                assert b"neutral-landing-sound=16|audio/landing-impact.pcm\n" in gameplay
                expected["landing-impact"]="10c6d9fd8f2c2ca0cd2ce5d3334b643badddac5081ab15d7d6334cf368bfb9ff"
            for name,digest in expected.items():
                sample=read_bounded(folder.parent/f"audio/{name}.pcm",48000*4*(4 if name=="explosion" else 3))
                assert sha256(sample).hexdigest()==digest
        if b"neutral-contacts-preview=" in gameplay:
            packed, = [bytes.fromhex(line.split(b"=", 1)[1].decode("ascii")) for line in gameplay.splitlines()
                       if line.startswith(b"neutral-contacts-preview=")]
            assert packed[16:136] == reactions
            restored = bytearray(7840)
            for offset, value in struct.iter_unpack(">HB", packed[136:]):
                assert value and not restored[offset]
                restored[offset] = value
            assert restored == hit
        if b"target-anchor=" in gameplay:
            row, proof = retail_target_hud.preferred_anchor(hit, [{"index": i} for i in range(20)])
            assert proof["descriptor"] == 7 and row == b"target-anchor=7|3|0|1|0\n" and gameplay.count(row) == 1
        if b"ground-pulse=" in gameplay:
            base = b"".join(line for line in gameplay.splitlines(True) if not line.startswith(b"ground-pulse"))
            files = {"gameplay.txt": base, "visual/impact.hsd": effects[0], "visual/impact-split.hsd": effects[1]}
            bind_ground_pulses(image, files, {}, trail=b"ground-pulse-trail=" in gameplay)
            rows = files["gameplay.txt"][len(base):]
            assert gameplay.count(rows) == 1 and gameplay.replace(rows, b"") == base
            inputs.append(gameplay)
        if b"neutral-response=" in gameplay:
            data = read_bounded(folder/"response.gfnr", 1 << 20)
            assert data[1364:2992] == recovery[0] and data[2996:] == recovery[1]
            assert data[52:316]+data[844:1108] == damage[:528]
            assert data[1108:1364] == damage[532:788]
            if b"neutral-sparks=" in gameplay:
                keys = ("visual/impact.hsd","visual/impact-split.hsd")
                impact, _ = contact_impact_visuals.neutral_rows(image,dict(zip(keys,effects,strict=True)))
                assert gameplay.count(impact)==1
            if b"neutral-sound=" in gameplay:
                assert gameplay.count(b"neutral-sound=0|audio/contact-48.pcm|audio/contact-49.pcm\n")==1
                assert gameplay.count(b"contact-sound-band=0\n")==1
                # These two tone identities select the same dry source sample.
                for tone in (48,49):
                    pcm = read_bounded(folder.parent/f"audio/contact-{tone}.pcm", 48000*4*3)
                    assert sha256(pcm).hexdigest()=="9204c2d70b61df9352e82b9d21ae11afae202fba77fd7e2c271c34884f1d1f01"
            inputs.append(data)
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
        recovery = reaction_programs(image, archive)
        for model in PILOTS:
            check_model(image, archive, model, args.native, args.roster, effects, recovery)
        assert archive_stamp(stream) == before


if __name__ == "__main__":
    main()
