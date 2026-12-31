"""Limit the authored bomb to a fresh, exact normal Workshop bind."""
from hashlib import sha256
from io import BytesIO
import os
import struct
from pathlib import Path
from tempfile import TemporaryDirectory
from types import SimpleNamespace
import unittest
from unittest.mock import patch

from tools.analyze import retail_ninja_bomb_test as bomb
from tools.analyze import retail_ninja_presentation as presentation
from tools.extract.retail_borg_roster import convert


ROOT = Path(__file__).resolve().parents[2]
MOTION = b"motion fixture, not game data"
GAMEPLAY = b"""\
GFBORG-GAMEPLAY 1
variant=normal
body-record=0
move=basic-shot|b|10|grounded|10|3:0
release=basic-shot|6|shot-stock|1|shot
"""


class RetailNinjaBombTest(unittest.TestCase):
    def fixture(self, model):
        member, digest, b_key, b_site, _, _ = bomb.PILOTS[model]
        receipt = {"body_binding": "strict record zero", "source_normal_factory_family": "type-14",
                   "source_normal_factory_key": b_key, "source_release_site": b_site, "retail_behavior_verified": False}
        return {"model": model, "member": member, "digest": digest, "gameplay": GAMEPLAY, "receipt": receipt,
                "evidence": {"retail_behavior_verified": False}, "motion": MOTION, "clips": [bomb.X_SLOT],
                "timing": [{"archive_offset": bomb.X_SLOT[2], "aobj_flags": [0], "authored_end_frames": [45.],
                            "animated_joint_count": 20}],
                "joints": [{"index": i} for i in range(12)], "level": [150, 10, 10, 0, 90, 5, 5, 0, 300]}

    def test_appends_only_scoped_x_with_separate_stock_and_area(self):
        with patch.object(bomb, "MOTION_SHA256", sha256(MOTION).hexdigest()):
            for model, key in ((0, 0), (10, 3)):
                args = self.fixture(model)
                bound = bomb.bind(**args)
                self.assertEqual(bound, GAMEPLAY + ("\n".join(bomb.gameplay_rows(model))+"\n").encode("ascii"))
                self.assertIn(b"impact-area-scaled=ninja-bomb|impact|310|0.01|0.1|1.25|16|20\n", bound)
                self.assertIn(b"impact-area-shapes=ninja-bomb|shared\n", bound)
                self.assertIn(b"release=ninja-bomb|22|bomb-stock|1|ninja-bomb\n", bound)
                self.assertIn(b"stock=bomb-stock|5|300\n", bound)
                self.assertNotIn(b"entry-stock=ninja-bomb|", bound)
                proof = args["receipt"]["ninja_bomb_test"]
                self.assertEqual((proof["source_factory_key"], proof["pose"]), (key, "4:0"))
                self.assertFalse(proof["retail_behavior_verified"])
                self.assertTrue(proof["source_timing_converted"])
                self.assertEqual(proof["continuous_completion_verified"], key == 0)
                with self.assertRaises(ValueError):
                    bomb.bind(**args)
        for model in (3, 12, 0x0600):
            args = self.fixture(0)
            args["model"] = model
            self.assertIs(bomb.bind(**args), GAMEPLAY)
            self.assertNotIn("ninja_bomb_test", args["receipt"])

    def test_requires_exact_rig_source_stock_and_no_conflicting_x(self):
        changes = ({"member": 495}, {"digest": "different"}, {"motion": MOTION+b"x"},
                   {"clips": [(4, 1, 285024)]}, {"joints": []},
                   {"level": [150, 10, 10, 0, 90, 4, 5, 0, 300]},
                   {"gameplay": GAMEPLAY+b"move=other|x|20|grounded|8|4:0\n"},
                   {"gameplay": GAMEPLAY.replace(b"variant=normal", b"variant=edited")})
        with patch.object(bomb, "MOTION_SHA256", sha256(MOTION).hexdigest()):
            for change in changes:
                with self.subTest(change=change), self.assertRaises(ValueError):
                    bomb.bind(**(self.fixture(0) | change))

    def test_receipts_pinned_and_bad_extraction_does_not_create_output(self):
        for label, digest in bomb.EVIDENCE.items():
            data = (ROOT / "docs/api-map" / f"gg4e08-bomb-{label}.json").read_bytes()
            self.assertEqual(sha256(data).hexdigest(), digest)
        with self.assertRaises(ValueError):
            bomb.qualify(SimpleNamespace(sha256="unqualified"))
        with TemporaryDirectory() as temp:
            root = Path(temp)
            (root/"gg4e08-bomb-x-cue.json").write_text("{}")
            with self.assertRaisesRegex(ValueError, "unqualified.*receipt"):
                bomb.qualify(SimpleNamespace(sha256=bomb.SOURCE_SHA256), root)
            out = root/"fresh"
            with self.assertRaisesRegex(ValueError, "--ninja-bomb-test requires --basic-shot-test"):
                convert(None, None, None, out, ninja_bomb_test=True)
            with self.assertRaisesRegex(ValueError, "--neutral-chain-preview requires"):
                convert(None, None, None, out, neutral_chain_preview=True)
            with self.assertRaisesRegex(ValueError, "--neutral-response-test requires"):
                convert(None, None, None, out, neutral_response_test=True)
            with self.assertRaisesRegex(ValueError, "--ninja-action-audio requires"):
                convert(None,None,None,out,ninja_audio_decoder=root/"decoder")
            self.assertFalse(out.exists())
            with self.assertRaises(FileExistsError):
                convert(None, None, None, root, ninja_bomb_test=True)

    @unittest.skipUnless(os.getenv("GF_RETAIL_ROOT"), "requires local GG4E08 image")
    def test_motion_script_clocks_and_child_sound(self):
        from tools.extract import retail_borg_roster as roster
        from tools.extract.source_image import DolImage
        from tools.extract.native_bundle import fnv32
        root = Path(os.environ["GF_RETAIL_ROOT"])
        image = DolImage((root/"sys/main.dol").read_bytes(), bomb.SOURCE_SHA256)
        with (root/"files/afs_data.afs").open("rb") as stream:
            shared,index = roster.RetailArchive(stream).shared_assets()
        banks = roster.normal_tone_banks(image,shared,index["audio_bank_members"])
        scripts,tones = bomb.action_sounds(image,banks)
        self.assertEqual(tones,{i:("snd_com01",i) for i in (9,10,12,15,103)})
        self.assertEqual(bomb.action_sounds(image,banks,landing=True),(scripts,tones | {16:("snd_com01",16)}))
        self.assertEqual({k:list(struct.iter_unpack(">HBBHBx",v)) for k,v in scripts.items()},{
            11:[(16,1,0,10,255)],12:[(15,1,0,15,255)],
            13:[(10,1,0,10,255)],14:[(23,1,0,103,255)],
            22:[(22,1,0,9,255)],23:[(35,1,1,103,0),(46,1,1,103,255)]})
        with self.assertRaisesRegex(ValueError,"tone mismatch"):
            bomb.action_sounds(image,[banks[0] | {"tone_bytes":bytes(2048)}])
        files={"gameplay.txt":b"pose-both=ninja-bomb|6\n","visual/body.hsd":b"fixture"}
        receipt={"neutral_chain_preview":{},"ninja_bomb_test":{}}
        pcm={i:bytes([i])*4 for i in tones}
        response=files | {"visual/response.gfnr":bytes(24)+b"\0\x10"}
        response_receipt=receipt | {"neutral_response":{}}
        with self.assertRaisesRegex(ValueError,"matching response cue"):
            bomb.bind_action_sounds(0,response,response_receipt,scripts,pcm)
        bomb.bind_action_sounds(0,response,response_receipt,scripts,pcm | {16:bytes(4)})
        self.assertIn(b"neutral-landing-sound=16|audio/landing-impact.pcm\n",response["gameplay.txt"])
        with self.assertRaisesRegex(ValueError,"invalid Ninja sound PCM"):
            bomb.bind_action_sounds(0,files,receipt,scripts,pcm | {12:b"x"})
        self.assertEqual(len(files),2)
        bomb.bind_action_sounds(0,files,receipt,scripts,pcm)
        lines=files["gameplay.txt"].splitlines()
        data=bytes.fromhex(lines[1].split(b"|")[-1].decode("ascii"))
        self.assertEqual(struct.unpack_from(">4sHHIIH",data),(b"GFSE",1,6,len(data),fnv32(b"fixture"),0))
        self.assertEqual(lines[-1],b"impact-area-sound=ninja-bomb|audio/explosion.pcm")
        self.assertEqual(files["audio/explosion.pcm"],pcm[12])
        with self.assertRaisesRegex(ValueError,"unbound chain"):
            bomb.bind_action_sounds(0,files,receipt,scripts,pcm)

    @unittest.skipUnless(os.getenv("GF_RETAIL_ROOT"), "requires local GG4E08 image")
    def test_source_pulse_curves_and_both_banks(self):
        from tools.extract import retail_borg_roster as roster
        from tools.extract.source_image import DolImage
        root = Path(os.environ["GF_RETAIL_ROOT"])
        image = DolImage((root/"sys/main.dol").read_bytes(), bomb.SOURCE_SHA256)
        art = roster.dragon_art
        with (root/"files/afs_data.afs").open("rb") as inp:
            data = roster.RetailArchive(inp).payload(art.EFFECT_MEMBER, roster.MEMBER_LIMIT)
        archive = roster.PzzArchive(roster.RangeFile(BytesIO(data), 0, len(data)))
        solo, split = (archive.read(i, art.EFFECT_BLOCKS[i][0])[0] for i in (1, 2))
        rules = (b"ground-dash-timing=fixture\n"*4 + b"area-visual-split-bank=visual/impact-split.hsd\n")
        files = {"visual/impact.hsd": solo, "visual/impact-split.hsd": split, "gameplay.txt": rules}
        for changed in ({"visual/impact.hsd": split}, {"visual/impact-split.hsd": solo},
                        {"visual/impact-split.hsd": split[:-1]}, {"gameplay.txt": rules.split(b"\n", 1)[1]}):
            bad = files | changed
            with self.assertRaises(ValueError):
                presentation.bind_ground_pulses(image, bad, {})
            self.assertEqual(bad, files | changed)

        class Changed:
            def read(self, at, size):
                return bytes(size) if at == site else image.read(at, size)

        for site in (0x80060228, 0x80060BE8, 0x80065EB0, 0x800B26CC, 0x802FC510, 0x802FC5D0,
                     0x802FC740, 0x8043838C, 0x80437620, 0x802D3EE0+76, 0x800055E0, 0x80060EC4,
                     0x800B22F4, 0x802FC588, 0x80438368, 0x80437078):
            with self.subTest(site=hex(site)), self.assertRaises(ValueError):
                presentation.bind_ground_pulses(Changed(), files, {})
            self.assertEqual(files["gameplay.txt"], rules)
        receipt = {}
        presentation.bind_ground_pulses(image, files, receipt)
        self.assertEqual(receipt["ground_pulses"]["records"], [31, 32, 5, 69])
        self.assertIn(b"ground-pulse-trail=melee|8|100|50\n", files["gameplay.txt"])
        self.assertIn(b"ground-pulse-key=trail|69|20|1.25|2.5|1.25|0\n", files["gameplay.txt"])
        self.assertIn(b"ground-pulse-key=tail|32|15|1.25|0\n", files["gameplay.txt"])
        self.assertIn(b"ground-pulse-key=landing|5|5|1.25|1\n", files["gameplay.txt"])
        with self.assertRaises(ValueError):
            presentation.bind_ground_pulses(image, files, {})

    @unittest.skipUnless(os.getenv("GF_RETAIL_ROOT"), "requires local GG4E08 image")
    def test_both_grounded_programs_and_held_bomb(self):
        from tools.extract.source_image import DolImage
        image = DolImage((Path(os.environ["GF_RETAIL_ROOT"])/"sys/main.dol").read_bytes(), bomb.SOURCE_SHA256)
        bomb.qualify(image)

        class Changed:
            def read(self, at, size, *args):
                data = image.read(at, size, *args)
                return bytes(size) if at == site else data

        for model in (0, 10):
            presentation.qualify_held_bomb(image, model, 0x802BE5EE)
            for site in (0x8004C424, 0x8004D978, 0x802BE606, 0x802D0DFC+240+12*(7 if model else 1)):
                with self.subTest(model=model, site=hex(site)), self.assertRaises(ValueError):
                    presentation.qualify_held_bomb(Changed(), model, 0x802BE5EE)

    def test_throw_checks_source_before_reading_programs(self):
        for model in (0, 10, 0x100):
            with self.assertRaisesRegex(ValueError, "neutral chain needs"):
                presentation.bind_neutral_chain(SimpleNamespace(sha256=bomb.SOURCE_SHA256), model,
                                                b"", {"visual/body.hsd": b""}, {}, [], [], b"")
        with self.assertRaisesRegex(ValueError, "unqualified Ninja"):
            presentation.qualify(SimpleNamespace(sha256="other"), 0, [], {}, [], [], None)
        image = SimpleNamespace(sha256=bomb.SOURCE_SHA256, read=lambda *args: b"\0")
        profiles = [dict(config=f"{addr:08X}", configured_lanes=3,
                         program_and_descriptor_roots=[f"{p:08X}" for p in bomb.POSE_BANKS])
                    for addr in presentation.CONFIGS]
        with self.assertRaisesRegex(ValueError, "program bank"):
            presentation.qualify(image, 0, profiles[:1], {}, [], [], None)
        with self.assertRaisesRegex(ValueError, "ownership"):
            presentation.qualify(image, 10, profiles, {}, [], [], None)

    def test_throw_requires_unclaimed_exact_normal_profile(self):
        joints = [dict(index=i, descriptor_offset=4*i) for i in range(20)]
        pose = presentation.whole_body_pose(joints)
        assets = {"visual/body.pose": pose, "visual/body.hsd": b"body",
                  "visual/body.prefix": b"prefix", "visual/body.motions": MOTION,
                  "gameplay.txt": GAMEPLAY+b"walk-cycle=0|25\n"}
        fixture = self.fixture(0)
        def bind(files):
            receipt = dict(fixture["receipt"], pose_policy="single authored lane")
            presentation.bind(None, 0, fixture["member"], fixture["digest"], files, receipt, [], {}, [], [], joints)
            return receipt
        with patch.multiple(presentation, BODY={0: sha256(b"body").hexdigest()},
                            PREFIX=sha256(b"prefix").hexdigest(), MOTION_SHA256=sha256(MOTION).hexdigest()), \
                patch.object(presentation, "qualify"):
            for key in assets:
                changed = assets | {key: assets[key]+(b"pose-start=basic-shot|2\n" if key=="gameplay.txt" else b"!")}
                before = changed.copy()
                with self.subTest(key=key), self.assertRaises(ValueError):
                    bind(changed)
                self.assertEqual(changed, before)
            files = assets.copy()
            receipt = bind(files)
            self.assertEqual(files["visual/body.pose"][8:12], bytes((3, 11, 20, 20)))
            self.assertEqual(files["visual/body.pose"][32:72], presentation.ORDER+presentation.MIRROR)
            self.assertEqual(files["visual/body.pose"][72:], pose[72:])
            self.assertEqual(files["gameplay.txt"], assets["gameplay.txt"]+presentation.throw_rows())
            self.assertFalse(receipt["ninja_throw"]["retail_behavior_verified"])
            with self.assertRaises(ValueError):
                bind(files)
