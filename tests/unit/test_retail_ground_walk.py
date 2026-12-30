"""Synthetic signed tables, actor records and lane descriptors."""
from copy import deepcopy
from hashlib import sha256
from struct import pack, pack_into
from unittest import TestCase
from unittest.mock import patch

from tools.analyze import retail_ground_walk as walk
from tools.extract.retail_borg_roster import bind_battle_idle


class GroundWalkTest(TestCase):
    def setUp(self):
        self.data = bytearray(1024)
        for root in (64, 256):
            pack_into(">2h", self.data, root, 8, -1)
            pack_into(">3h", self.data, root+8, 24, 24, -1)
        self.data[96:128] = bytes.fromhex("010001020a000000 02ff000000000000 0300000000000010 0000ffff 0001ffff")
        self.data[288:308] = bytes.fromhex("ff000000 0001050cff000000 0001050c00000000")
        self.record = bytearray(432)
        pack_into(">7f", self.record, 24, 10, 9.5, 9, 8.5, 8, 12, .04)
        self.timing = [dict(archive_offset=200, aobj_timing="indexed", aobj_flags=[0],
                            animated_joint_count=2, authored_end_frames=[25.])]
        self.profiles = []
        for config in (512, 768):
            pack_into(">5H", self.data, config+192, 11, 13, 15, 17, 19)
            roles = [dict(selector=i, states=[i+1]*2, handler_addresses=list(pair))
                     for i, pair in enumerate(walk.HANDLERS, 1)]
            roles[1]["program_candidates"] = [
                dict(site=site, lanes=mask, program_group=0, program_choice=1, source_selector=1,
                     request_scope="carried-from-ground-turn") for site, mask in (("8005F380", 13), ("8005F4FC", 2))]
            self.profiles.append(dict(config=f"{config:X}", movement_type=0, roles=roles,
                                      program_and_descriptor_roots=["40", "0", "100", "0"]))
        self.rules = b"movement=grounded-v1|5|13|15\nwalk=0:1\n"
        self.clips = [(0, 1, 200), (0, 0, 400)]
        self.constants = bytes.fromhex("3f75c28f 3d23d710 3f800000")
        self.row = "ground-walk=10|9.5|9|8.5|8|12|0.0399999991|11|19|clear"

    def read(self, at, size, section=None):
        if at == 0x804374F0:
            return pack(">f", 32768.)
        if at == 0x80437508:
            return self.constants
        if at == 0x804374E8:
            return pack(">ff", -1., 0.)
        return bytes(self.data[at:at+size])

    def extract(self):
        with patch.object(walk, "WALK_TEXT", [(0, 4, sha256(bytes(4)).hexdigest())]):
            return walk.walk_rows(self, self.record, self.clips, self.timing,
                                  {"profiles": self.profiles}, self.rules)

    def test_main_stick_radius_and_octants(self):
        tables = {0x80433928: bytes([2, 10, 8, 9, 1, 5, 4, 6]),
                  0x802DA770: bytes([0, 3, 7, 255, 5, 4, 6, 255, 1, 2, 8, 255, 255, 255, 255, 255]),
                  0x8010D71C: pack(">I", 0x38A0001E)}
        with patch.object(walk, "STICK_TEXT", ()), patch.object(self, "read", lambda at, n, *args: tables[at][:n]):
            self.assertEqual(walk.walk_stick_row(self), "walk-stick=30")
            for address in tables:
                with patch.dict(tables, {address: bytes(len(tables[address]))}):
                    with self.assertRaises(ValueError):
                        walk.walk_stick_row(self)

    def setup_brake(self, separate):
        self.data.extend(bytes(64))
        pack_into(">33h", self.data, 72, 72, *([104]*30), 952, -1)
        pack_into(">38h", self.data, 264, 88, *([120]*35), 152, -1)
        self.data[144:176] = bytes.fromhex("010000020a000000 02ff000000010000 0300000000000000 0000ffff 0001ffff")
        self.data[352:377] = bytes.fromhex("ff000000 00000500ffffff00 00000500ff030500 00000500ff")
        if separate:
            self.data[176:208] = bytes.fromhex("010001020a000000 02ff000000010000 0300000000000010 0000ffff 0001ffff")
            self.data[1024:1064] = bytes.fromhex(
                "010024020a000000 02ff000000010000 0300000000000010 0000ffff 010000020a000000 0001003c")
            self.data[384:409] = bytes.fromhex("ff000000 00010519ffffff00 00010519ff030500 00010519ff")
            self.data[416:441] = bytes.fromhex("ff000000 00150100ffffff00 00150100ff030500 00150100ff")
            slots = [(0, 640, 127), (1, 9600, 65), (21, 145504, 25)]
            self.rules += b"idle=0:21\n"
        else:
            self.data[176:232] = bytes.fromhex(
                "010001020a000000 02ff000000010000 0300000000000010 00020063 "
                "0100010000000000 02ff000000010000 0300000000000010 0600001e")
            self.data[1024:1052] = bytes.fromhex("010001020a000064 02ff000000010000 0300000000000010 0001ffff")
            self.data[384:409] = bytes.fromhex("ff000000 00010100ffffff00 00010100ff030500 00010100ff")
            slots = [(0, 672, 65), (1, 8192, 140)]
            self.rules += b"idle=0:1\n"
        self.clips = [(0, c, at) for c, at, _ in slots]
        self.timing = [dict(self.timing[0], archive_offset=at, authored_end_frames=[end],
                            animated_joint_count=28 if separate else 27, public_joint_count=28,
                            authored_loop_joint_count=0) for _, at, end in slots]
        for p in self.profiles:
            p.update(configured_lanes=7, movement_type=2)
            pack_into(">I", self.data, int(p["config"], 16)+8, 13)
            p["roles"].append(dict(selector=0, states=[1, 1], handler_addresses=["8005F23C", "8005F2A4"]))
            for i, choice, sites in (
                    (-1, 0, (("8005F284", 13), ("8005F2F8", 2))),
                    (0, 1, (("8005F380", 13), ("8005F4FC", 2))),
                    (2, 31, (("8005F680", 13), ("8005F6A0", 13), ("8005F784", 2),
                             ("8005F7B4", 2), ("8005F7E4", 2)))):
                p["roles"][i]["program_candidates"] = [
                    dict(site=site, lanes=mask, program_group=0, program_choice=choice) for site, mask in sites]

    def test_tail_requires_matching_idle_and_all_stop_requests(self):
        self.setup_brake(False)
        self.assertEqual(self.extract(), [self.row.replace("clear", "damp"), "walk-reselect=99|140",
                         "walk-brake=100|10|0.959999979", "walk-stop=10|65", "idle-wrap=end-exclusive"])
        fallback = [self.row.replace("clear", "native"), "walk-reselect=99|140"]
        for at in (148, 358, 369, 374, 1031, 1049, 779):
            self.data[at] ^= 2
            self.assertEqual(self.extract(), fallback, at)
            self.data[at] ^= 2
        self.constants = bytes(12)
        with self.assertRaisesRegex(ValueError, "braking constants"):
            self.extract()
        self.profiles[0]["roles"][2]["program_candidates"].pop()
        self.profiles[1]["roles"][-1]["program_candidates"].pop()
        self.assertEqual(self.extract(), fallback)

    def test_separate_clip_checks_both_waits_and_each_lane(self):
        self.setup_brake(True)
        self.assertEqual(self.extract(), [self.row.replace("clear", "damp"), "walk-cycle=25|65",
                         "walk-brake-clip=0:21|25|10|60|0.959999979", "walk-stop=10|127", "idle-wrap=end-exclusive"])
        fallback = [self.row.replace("clear", "native"), "walk-cycle=25|65"]
        for at in (375, 405, 421, 430, 438, 1049, 1056, 1063):
            self.data[at] ^= 2
            self.assertEqual(self.extract(), fallback, at)
            self.data[at] ^= 2
        self.timing[-1]["authored_end_frames"] = [26.]
        self.assertEqual(self.extract(), fallback)

    def test_preview_replacement_removes_only_the_obsolete_offset(self):
        rules = self.rules+b"variant=normal\nbody-record=0\nidle=0:1\npose-ground-offset=50\n"
        brake = b"walk-brake=100|10|0.959999979\n"
        receipt = {"pose_ground_offset": {"units": 50, "retail_behaviour_verified": False}}
        self.assertEqual(bind_battle_idle(rules, b"", receipt), rules)
        for invalid in (rules+b"idle=0:1\n", rules.replace(b"50", b"51"), rules.replace(b"idle=0:1", b"idle=0:2")):
            with self.assertRaises(ValueError):
                bind_battle_idle(invalid, brake, receipt)
        self.assertEqual(bind_battle_idle(rules, brake, receipt), self.rules+b"variant=normal\nbody-record=0\nidle=0:0\n")
        self.assertNotIn("pose_ground_offset", receipt)

    def test_stop_requires_idle_alias_and_both_unmirrored_lanes(self):
        self.rules += b"idle=0:0\n"
        self.timing.append(dict(self.timing[0], archive_offset=400, authored_end_frames=[120.]))
        self.data[160:192] = self.data[96:128]
        self.data[192:224] = bytes.fromhex("010000020a000000 02ff000000000000 0300000000000000 0000ffff 0001ffff")
        pack_into(">33h", self.data, 72, 120, *([88]*30), 120, -1)
        pack_into(">h", self.data, 264, 56)
        self.data[320:340] = bytes.fromhex("ff000000 00000500ffffff00 00000500ff000500")
        for profile in self.profiles:
            profile["roles"].append(dict(selector=0, states=[1, 1], handler_addresses=["8005F23C", "8005F2A4"]))
            profile["roles"][2]["program_candidates"] = [
                dict(site=site, lanes=mask, program_group=0, program_choice=31)
                for site, mask in (("8005F680", 13), ("8005F6A0", 13), ("8005F784", 2),
                                   ("8005F7B4", 2), ("8005F7E4", 2))]
        self.assertEqual(self.extract(), [self.row, "walk-cycle=12|25", "walk-stop=10|120"])
        for offset, value in ((135, 88), (326, 4), (334, 4), (335, 1), (339, 1), (196, 9)):
            old = self.data[offset]
            self.data[offset] = value
            self.assertEqual(self.extract(), [self.row, "walk-cycle=12|25"])
            self.data[offset] = old
        self.profiles[-1]["roles"][2]["program_candidates"].pop()
        self.assertEqual(self.extract(), [self.row, "walk-cycle=12|25"])

    def test_independent_sector_and_nonzero_loop(self):
        self.assertEqual(self.extract(), [self.row, "walk-cycle=12|25"])
        pack_into(">f", self.record, 32, 0.)
        self.assertIn("9.5|0|8.5", self.extract()[0])

    def test_frame_wait_reselect_requires_all_lanes_and_the_exact_back_edge(self):
        for profile in self.profiles:
            profile["configured_lanes"] = 7
        self.data[96:152] = bytes.fromhex(
            "010001020a000000 02ff000000010000 0300000000000010 00020063 "
            "0100010000000000 02ff000000010000 0300000000000010 0600001e")
        self.data[288:313] = bytes.fromhex("ff000000 00010100ffffff00 00010100ff030500 00010100ff")
        self.timing[0].update(authored_end_frames=[140.], authored_loop_joint_count=0)
        for root in (255, 1):
            self.data[288] = root
            self.assertEqual(self.extract(), [self.row, "walk-reselect=99|140"])
        for at, value in ((123, 98), (127, 2), (151, 26), (294, 5), (306, 4), (309, 2), (312, 0)):
            old = self.data[at]
            self.data[at] = value
            self.assertEqual(self.extract(), [self.row], at)
            self.data[at] = old
        self.profiles[-1]["configured_lanes"] = 3
        self.assertEqual(self.extract(), [self.row])
        self.profiles[-1]["configured_lanes"] = 7
        self.timing[0]["authored_end_frames"] = [100.]
        self.assertEqual(self.extract(), [self.row])

    def test_require_every_binding(self):
        profiles = deepcopy(self.profiles)
        self.profiles[1]["roles"][2]["handler_addresses"][1] = "00000000"
        self.assertEqual(self.extract(), [])
        self.profiles = profiles
        self.data[768+0xC9] = 20
        self.assertEqual(self.extract(), [])

    def test_unsupported_animation_keeps_speed(self):
        for selector in (1, 2):
            self.data[288] = selector
            self.assertEqual(self.extract()[1], "walk-cycle=12|25")
        for offset, value in ((303, 0), (294, 4), (288, 3), (121, 2), (307, 1)):
            old = self.data[offset]
            self.data[offset] = value
            self.assertEqual(self.extract(), [self.row])
            self.data[offset] = old
        self.timing[0]["authored_end_frames"] = [12.]
        self.assertEqual(self.extract(), [self.row])

    def test_stop_and_code_guard(self):
        for p in self.profiles:
            p["movement_type"] = 4
        self.assertTrue(self.extract()[0].endswith("|native"))
        self.data[0] = 1
        with self.assertRaisesRegex(ValueError, "handler"):
            self.extract()
