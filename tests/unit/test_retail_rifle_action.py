"""Exercise the normal rifle conversion without distributing retail inputs."""
from copy import deepcopy
from hashlib import sha256
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest

from tools.analyze import retail_live_b_p076 as live, retail_rifle_action as rifle
from tools.extract.retail_borg_roster import convert


def fixture(index=1):
    inlet = live.INLETS[index]
    pilot = json.loads((live.s.MAPS / rifle.LIVE).read_bytes())["pilots"][index]
    calls = [{"site": f"{pc:08X}", "key": key} for pc, key in inlet.calls]
    actor = bytearray(432)
    struct.pack_into(">h", actor, 0xAE, 3072)
    struct.pack_into(">f", actor, 0x140, 1200)
    proof = dict(member=inlet.member, member_sha256=inlet.member_sha, spec_sha256=sha256(actor).hexdigest(),
                 ordered_requests=pilot["ordered_requests"], press_visit=12, paid_visit=28,
                 aim_budget=30, rearm=8, repeat_budget=20, repeat_blend=4, blend=5, terminal_wait=20,
                 active_timer=300, speed_gain=.5, retail_behavior_verified=False)
    receipt = dict(source_stock_mode=0, retail_behavior_verified=False, source_debit_site="800C9F78",
                   source_normal_factory_key=calls[0]["key"], source_release_site=calls[0]["site"],
                   projectile_continuation_test=dict(move="basic-shot", native_policy="continue-once-per-actor"),
                   native_timing=dict(release_tick=3, move_ticks=6, refill_ticks=180))
    names = ("shot", "shot-second")[:len(calls)]
    lines = ["GFBORG-GAMEPLAY 1", "# fixture", "variant=normal", "body-record=0", "stock=shot-stock|5|180"]
    for i, name in enumerate(names):
        lines.append(f"projectile={name}|bullet|1|32|0|0|0|12|70|8|ignore-floor")
        lines.append(f"origin={name}|7|-249.399994|-9|{94 if len(calls)==2 and i==0 else 64}|target-height")
    lines.extend(["move=basic-shot|b|10|grounded|6|3:11", "entry-stock=basic-shot|shot-stock|1",
                  "release=basic-shot|3|shot-stock|1|shot"])
    if len(calls) == 2:
        lines.append("release-followup=basic-shot|3|shot-second")
        receipt["ordered_factory_calls"] = calls
    lines.extend(f"actor-contact={name}|continue-once-per-actor" for name in names)
    timing = [dict(archive_offset=offset, authored_end_frames=[end], animated_joint_count=32,
                   strict_metadata_refusals=[], aobj_flags=[0]) for offset, end in ((221248, 11.), (257024, 5.))]
    return dict(model=inlet.model, member_index=inlet.member, digest=inlet.member_sha, actor=actor,
                gameplay=("\n".join(lines)+"\n").encode("ascii"), receipt=receipt,
                clips=[(3, 0, 221248), (3, 11, 257024)], timing=timing, source={inlet.model: proof})


class RifleActionTest(unittest.TestCase):
    def refuse(self, args):
        before = deepcopy(args)
        with self.assertRaises(ValueError):
            rifle.bind(**args)
        self.assertEqual(args, before)

    def test_one_paid_release_and_independent_clocks_for_all_four(self):
        for index, inlet in enumerate(live.INLETS):
            args = fixture(index)
            data = rifle.bind(**args)
            receipt = args["receipt"]
            self.assertEqual(receipt["native_timing"], dict(release_tick=16, move_ticks=41, refill_ticks=300))
            self.assertTrue(receipt["rifle_action_test"]["stand_ins"])
            self.assertFalse(receipt["rifle_action_test"]["retail_behavior_verified"])
            self.assertNotIn(b"entry-stock=", data)
            self.assertIn(b"turning-volley=basic-shot|1200|3072|30|8|20|3:0|5|11|5|20|4\n", data)
            self.assertEqual(data.count(b"release=basic-shot|16|shot-stock|1|shot\n"), 1)
            self.assertEqual(data.count(b"release-followup=basic-shot|16|shot-second\n"), len(inlet.calls)-1)
            speed, cap = (80, 160) if len(inlet.calls) == 1 else (50, 120)
            self.assertEqual(data.count(f"|bullet|1|{speed}|0|0|0|12|300|8|ignore-floor".encode()), len(inlet.calls))
            self.assertEqual(data.count(f"|0.5|{cap}\n".encode()), len(inlet.calls))
            self.refuse(args)

    def test_member_spec_and_operands_are_independent_checks(self):
        for key, value in (("model", 0x600), ("digest", "0"*64), ("member_index", 575), ("actor", bytes(432))):
            self.refuse({**fixture(), key: value})
        for offset in (0x140, 0xAE):
            args = fixture()
            args["actor"][offset] ^= 1
            args["source"][args["model"]]["spec_sha256"] = sha256(args["actor"]).hexdigest()
            self.refuse(args)

    def test_mismatched_order_timing_and_clips_leave_no_partial_receipt(self):
        for field, value in (("source_normal_factory_key", 52), ("source_stock_mode", 1),
                             ("projectile_continuation_test", {}), ("native_timing", {})):
            args = fixture()
            args["receipt"][field] = value
            self.refuse(args)
        for field, value in (("repeat_blend", 0), ("press_visit", 13), ("speed_gain", .4), ("active_timer", 70)):
            args = fixture()
            args["source"][args["model"]][field] = value
            self.refuse(args)
        for mutate in (lambda a: a["source"][a["model"]]["ordered_requests"].reverse(),
                       lambda a: a["receipt"]["ordered_factory_calls"].reverse(),
                       lambda a: a["clips"].pop(), lambda a: a["clips"].append(a["clips"][0]),
                       lambda a: a["timing"].append(a["timing"][0]),
                       lambda a: a["timing"][0].update(authored_end_frames=[12.]),
                       lambda a: a["timing"][1].update(aobj_flags=[1]),
                       lambda a: a["timing"][0].update(strict_metadata_refusals=["bad"])):
            args = fixture()
            mutate(args)
            self.refuse(args)

    def test_mutated_declarations_refuse(self):
        for old, new in ((b"variant=normal", b"variant=edited"), (b"|5|180", b"|4|180"),
                         (b"|grounded|6", b"|any|6"), (b"entry-stock=", b"#"),
                         (b"release-followup=", b"#"), (b"|3|shot-stock|1", b"|3|shot-stock|2"),
                         (b"actor-contact=", b"#"), (b"|32|", b"|33|"), (b"|94|", b"|64|")):
            args = fixture()
            self.assertIn(old, args["gameplay"])
            args["gameplay"] = args["gameplay"].replace(old, new)
            self.refuse(args)
        for extra in (b"projectile-speed-ramp=shot|0.2|64\n", b"release-aim-gate=basic-shot|3|0.5|30\n"):
            args = fixture()
            args["gameplay"] += extra
            self.refuse(args)

    def test_source_identity_and_pinned_receipts(self):
        class Image:
            sha256 = "0"*64
        with self.assertRaisesRegex(ValueError, "exact normal source"):
            rifle.qualify(Image())
        Image.sha256 = rifle.SOURCE_SHA256
        with TemporaryDirectory() as directory:
            maps = Path(directory)
            for name, digest in ((rifle.LIVE, rifle.LIVE_SHA), (rifle.TRANSACTIONS, rifle.TRANSACTIONS_SHA)):
                raw = (live.s.MAPS / name).read_bytes()
                self.assertEqual(sha256(raw).hexdigest(), digest)
                (maps / name).write_bytes(raw+b" ")
                with self.assertRaisesRegex(ValueError, "identity mismatch"):
                    rifle.qualify(Image(), maps=maps)
                (maps / name).write_bytes(raw)

    def test_flag_dependencies_and_no_overwrite(self):
        with TemporaryDirectory() as tmp:
            dest = Path(tmp) / "out"
            with self.assertRaisesRegex(ValueError, "requires --basic-shot-test"):
                convert(None, None, None, dest, rifle_action_test=True)
            with self.assertRaisesRegex(ValueError, "cannot combine"):
                convert(None, None, None, dest, rifle_action_test=True, projectile_speed_ramp_test=True,
                        basic_shot=True, role_clips=True, source_pace=True, action_clips=True)
            self.assertFalse(dest.exists())
            dest.write_bytes(b"keep")
            with self.assertRaises(FileExistsError):
                convert(None, None, None, dest, rifle_action_test=True)
            self.assertEqual(dest.read_bytes(), b"keep")
