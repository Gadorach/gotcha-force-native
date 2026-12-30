"""Normal grounded rifle volley: qualify operands before replacing the test scheduler."""
from hashlib import sha256
from pathlib import Path
import struct

from tools.analyze import retail_projectile_continuation as continuation
from tools.analyze import retail_projectile_speed_ramp as ramp
from tools.analyze.gred_animation_controller import decode_program
from tools.analyze.retail_action_links import ActionLinker
from tools.extract.battle_initial_target import SOURCE_SHA256


LIVE = "gg4e08-live-b-p076.json"
LIVE_SHA = "3e0e6789913f22efef6b25d704d34f26bd7e2c1ed7d7c4d9b82983cfd0455d47"
TRANSACTIONS = "gg4e08-attack-transactions.json"
TRANSACTIONS_SHA = "f513df27552538a90f02e995c95af60d27021e574109cf334b0376e34f5bad16"
ROOTS = (0x80308CA0, 0x802BCC64, 0x803095A0, 0x802BB698)
TEXT = (
    (0x8006660C, 188, "0805ebaf566c682fe0604a684e4de825f78cdc1cbafc9ceea69d1de44bbb9004"),
    (0x8006BDA8, 472, "175c8cf36b7dc4bb7bc5c76ce86651b067ff08ff5cfdc0eb0c394411acb28dc9"),
    (0x8006BF80, 224, "432aca9f94f98bab03797d9f00b39f292e53389c557ba4f596654c2650eb51b3"),
    (0x8006EC84, 96, "f62ba3d65cb055f0eb53a751ef398031862ca1e7d71524424c0b37fed1b9b4a0"),
    (0x800C3BE0, 252, "45c8eb1aded088fcec8e2fef373ffa6d22c8f91dddcad4814e96d8c15f2e80c8"),
    (0x80083E64, 248, "3fa593e5bd62dd8a7b104c6a814744aebe215a20efd1da59ec1c1141161680d2"),
    (0x800C4540, 452, "1ea83420b1d490197d766ac2e7dcb4a1abbeb3d5800642938c8d3243ceb15e8c"),
    (0x8004BEB8, 408, "7048d291e190ea34880d211028e188e69d7e69aac09089f85def12eaa0e47fb9"),
    (0x8004C050, 584, "1161d002aab162ea3506cd8a088d941fb362861f51cfae3f35ac6b57547d3ab0"),
    (0x8004C7FC, 356, "0fd53f136ce221ab05f20872403829bdde9ffd460db636108ba3323f44301d1e"),
    (0x800562B8, 1444, "f2cd0805aa1b4be0c29b96adf31b92c0f289b243496d863c0262909316ad7e95"),
    (0x80055DCC, 280, "7f60ab140ba8c7261c2ad34d87e1f41962e0c870e435a5c0efc12f216e6fb4a2"),
    (0x8006AE60, 1520, "6b725b93ac0755d146b4a67fe61ec81127d98afccc77ca5c3fcd990fa199b50a"),
    (0x80069B10, 136, "d314cddf30ff9cec52d98556ec16a0051b206c441c685e0e3db0eace3e1e113f"),
    (0x80069A88, 136, "c7859e78b66a2dc8fae3d67fa0fe35809f941b7da353bb344b4d60173beb8c0d"),
    (0x8006A104, 716, "476ca1cbad57dc6ad22dbe4c919646740f7d517f813bcc9f7da70ccb7474253f"),
    (0x800C95D8, 232, "532c7b6e42ce8813f7a91e025993744026807c42251fdc89fb9b8cba4765fd14"),
    (0x800C96C0, 252, "d35ce73636d3ca2c9561684e856ee5fea01bc2c53785c59ed862193789bb0d92"),
    (0x800C97BC, 448, "b82ea453068a2d72634d4e30710d24d29b5757ab1bb1293dcb9130d030ba535b"),
    (0x8006D0DC, 104, "7c3977a1fcfdece6267237efcfa5d40ea35f883b71030ae8ea2756ceff4b6129"),
    (0x800669D0, 96, "69f451585b1f653484e6dc9b7daa50eac754d1b0af9c07fb7bbd3e46cb3d63f1"),
    (0x80066A30, 144, "04067a35ffbcd87ad1127ca2d980b63d26e9c05ffb80941604d1a31ddb44a68f"),
)


def qualify(image, *, maps=None):
    # Imported here because the original fixture also uses the roster archive reader.
    from tools.analyze import retail_live_b_p076 as live
    if image.sha256 != SOURCE_SHA256:
        raise ValueError("rifle action needs the exact normal source")
    maps = Path(maps) if maps is not None else live.s.MAPS
    observed = live.s.read_metadata(maps / LIVE, LIVE_SHA)
    attempt = live.s.read_metadata(maps / TRANSACTIONS, TRANSACTIONS_SHA)["machine_red"]
    prior = {name: live.s.read_metadata(maps / name, digest) for name, digest in live.PRIOR.items()}
    carriers = live.verify_source(image, prior)
    ramp.qualify(image, maps / Path(ramp.EVIDENCE).name)
    live.s.verify_text(image, TEXT)
    repeat_duration, mode = struct.unpack(">2I", image.read(0x800C98BC, 8, "text"))
    aim, start_frame, zero = struct.unpack(">3f", image.read(0x8043889C, 12, "data"))
    repeat_budget, _, rearm = struct.unpack(">3f", image.read(0x804388B0, 12, "data"))
    if (struct.unpack(">3I", image.read(0x8030A578, 12, "data")) != (0x800C95D8, 0x800C96C0, 0x800C97BC)
            or struct.unpack(">4I", image.read(0x803051E4, 16, "data")) != live.rifle.PHASES
            or image.read(0x80437AE4, 4, "data") != bytes(4)
            or (repeat_duration, mode) != (0x38E00004, 0x39000001)
            or (aim, start_frame, zero, repeat_budget, rearm) != (30., -1., 0., 20., 8.)
            or attempt["normal_channel_0"] != {"initial": 5, "limit": 5, "mode": 0, "preset": 300}
            or attempt["cue"] != "8030906A" or observed["source_dol_sha256"] != SOURCE_SHA256):
        raise ValueError("rifle action phase, aim clock or stock changed")
    linker = ActionLinker(image, {}, ())
    start, repeat = (linker.table_choice(ROOTS[0], 2, index) for index in (0, 1))
    if ((start, repeat) != (0x8030903E, 0x80309062)
            or sha256(image.read(start, 72, "data")).hexdigest() !=
            "e7f526b936db5f9985d969b389abd7742c818c3598985a6d0889418367cac413"):
        raise ValueError("rifle upper program or repeat prefix changed")
    program = decode_program(linker.data, start)
    rows, status = linker.descriptors(ROOTS, 7, 2, 0)
    centre = [lanes[0] for _, choice, _, _, lanes in rows if choice in (0, 6)]
    if status != "terminal_wait" or centre != [(0, 3, 0), (0, 3, 11)]:
        raise ValueError("rifle centre descriptors changed")
    commands = program["commands"]
    blend, tail = commands[0]["duration"], commands[-1]["threshold"]
    if (commands[6]["address"], commands[6]["duration"], commands[7]["address"],
            commands[7]["raw"][4:6], blend, tail) != (repeat, 0, 0x8030906A, "01", 5, 20):
        raise ValueError("rifle directional repeat or upper cue changed")
    out = {}
    for inlet, pilot in zip(live.INLETS, observed["pilots"], strict=True):
        calls = [(r["site"], r["key"]) for r in pilot["ordered_requests"]]
        for request in pilot["ordered_requests"]:
            row = carriers[request["key"]]
            if ((row["initial_speed"], row["speed_cap"], row["bearing_control"], row["source_joint_selector"]) !=
                    (request["initial_speed"], request["speed_cap"], 255, 7)
                    or image.read(int(row["row"], 16)+16, 12, "data") != bytes(12)):
                raise ValueError("rifle speed, bearing or aim offset changed")
        close, *ranged = pilot["cases"]
        if (pilot["borg"] != inlet.borg
                or calls != [(f"{pc:08X}", key) for pc, key in inlet.calls]
                or close["paid_visit"] is not None or close["admitted_keys"]
                or [r["paid_visit"] for r in ranged] != [28]*3
                or [r["admitted_keys"] for r in ranged] != [[k for _, k in calls[:i]] for i in range(3)]):
            raise ValueError("rifle close control or ordered paid requests changed")
        out[inlet.model] = {
            "member": inlet.member, "member_sha256": inlet.member_sha, "spec_sha256": inlet.spec_sha,
            "ordered_requests": pilot["ordered_requests"], "blend": blend, "terminal_wait": tail,
            "repeat_blend": repeat_duration & 0xffff, "aim_budget": int(aim), "rearm": int(rearm),
            "repeat_budget": int(repeat_budget),
            "press_visit": observed["press_visit"], "paid_visit": ranged[0]["paid_visit"],
            "speed_gain": carriers[calls[0][1]]["speed_add_per_active_visit"], "active_timer": 300,
            "source_evidence": {LIVE: LIVE_SHA, TRANSACTIONS: TRANSACTIONS_SHA,
                                Path(ramp.EVIDENCE).name: ramp.EVIDENCE_SHA256},
            "retail_behavior_verified": False,
        }
    return out


def bind(model, member_index, digest, actor, gameplay, receipt, clips, timing, source):
    if model not in continuation.TEAM_CALLS or model not in source:
        raise ValueError("rifle action outside the qualified cohort")
    proof = source[model]
    requests = [{"site": f"{pc:08X}", "key": key} for pc, key in continuation.TEAM_CALLS[model]]
    speed, cap = (80., 160.) if len(requests) == 1 else (50., 120.)
    observed = [dict(request, initial_speed=speed, speed_cap=cap) for request in requests]
    contact = receipt.get("projectile_continuation_test")
    if ((member_index, digest, sha256(actor).hexdigest()) !=
            (proof["member"], proof["member_sha256"], proof["spec_sha256"])
            or len(actor) != 432 or receipt.get("source_stock_mode") != 0
            or proof["ordered_requests"] != observed or receipt.get("retail_behavior_verified") is not False
            or (proof["speed_gain"], proof["active_timer"]) != (.5, 300)
            or receipt.get("ordered_factory_calls") != (requests if len(requests) == 2 else None)
            or receipt.get("source_normal_factory_key") != requests[0]["key"]
            or receipt.get("source_release_site") != requests[0]["site"]
            or receipt.get("source_debit_site") != "800C9F78"
            or not isinstance(contact, dict) or contact.get("native_policy") != "continue-once-per-actor"
            or contact.get("move") != "basic-shot" or "rifle_action_test" in receipt
            or (proof["blend"], proof["terminal_wait"], proof["repeat_blend"], proof["aim_budget"],
                proof["rearm"], proof["repeat_budget"]) != (5, 20, 4, 30, 8, 20)
            or receipt.get("native_timing") != {"release_tick": 3, "move_ticks": 6, "refill_ticks": 180}):
        raise ValueError("rifle action needs the exact normal member, clock and continuation")
    # 562B8 -> 55DCC -> 6AE60: unit-scale grounded threshold.
    close, = struct.unpack_from(">f", actor, 0x140)
    turn, = struct.unpack_from(">h", actor, 0xAE)
    def exact_clip(index, offset):
        if [at for g, c, at in clips if (g, c) == (3, index)] != [offset]:
            raise ValueError("rifle centre clip missing, ambiguous or displaced")
        rows = [row for row in timing if row["archive_offset"] == offset]
        if len(rows) != 1:
            raise ValueError("rifle clip clock missing or ambiguous")
        return rows[0]
    lead, fire = exact_clip(0, 221248), exact_clip(11, 257024)
    if ((close, turn) != (1200, 3072)
            or any(row.get("authored_end_frames") != [end] or row.get("animated_joint_count") != 32
                   or row.get("strict_metadata_refusals") or row.get("aobj_flags") != [0]
                   for row, end in ((lead, 11), (fire, 5)))):
        raise ValueError("rifle turn, distance or local clip extent changed")
    lead_end, fire_end = (int(row["authored_end_frames"][0]) for row in (lead, fire))
    blend, tail = proof["blend"], proof["terminal_wait"]
    # Unit-step upper clock stand-in. The live delta is a cross-check only.
    marker = blend + lead_end
    completion = marker + fire_end + tail
    if marker != proof["paid_visit"] - proof["press_visit"]:
        raise ValueError("rifle upper clock no longer matches the scheduled control")
    lines = gameplay.decode("ascii").splitlines()
    changes = {
        "stock=shot-stock|5|180": "stock=shot-stock|5|300",
        "move=basic-shot|b|10|grounded|6|3:11": f"move=basic-shot|b|10|grounded|{completion}|3:11",
        "entry-stock=basic-shot|shot-stock|1":
            f"turning-volley=basic-shot|{close:g}|{turn}|{proof['aim_budget']}|{proof['rearm']}|"
            f"{proof['repeat_budget']}|3:0|{blend}|{lead_end}|{fire_end}|{tail}|{proof['repeat_blend']}",
        "release=basic-shot|3|shot-stock|1|shot": f"release=basic-shot|{marker}|shot-stock|1|shot",
    }
    if len(requests) == 2:
        changes["release-followup=basic-shot|3|shot-second"] = f"release-followup=basic-shot|{marker}|shot-second"
    names = ("shot", "shot-second")[:len(requests)]
    fields = ("stock=", "move=", "entry-stock=", "release=", "release-followup=", "turning-volley=",
              "stock-clock=", "release-aim-gate=", "hold-repeat=", "held-fire=", "aim-lock=", "entry-range=")
    if ([line for line in lines if line.startswith(fields)] != list(changes)
            or [line for line in lines if line.startswith(("variant=", "body-record="))] != ["variant=normal", "body-record=0"]
            or [line for line in lines if line.startswith(("projectile=", "projectile-speed-ramp=", "projectile-spatial-ramp="))]
               != [f"projectile={n}|bullet|1|32|0|0|0|12|70|8|ignore-floor" for n in names]
            or [line for line in lines if line.startswith("origin=")] != [
                f"origin={n}|7|-249.399994|-9|{94 if len(names)==2 and i==0 else 64}|target-height"
                for i, n in enumerate(names)]
            or [line for line in lines if line.startswith("actor-contact=")] !=
               [f"actor-contact={n}|continue-once-per-actor" for n in names]):
        raise ValueError("rifle action lost its exact single-debit declaration")
    for name, request in zip(names, proof["ordered_requests"], strict=True):
        changes[f"projectile={name}|bullet|1|32|0|0|0|12|70|8|ignore-floor"] = (
            f"projectile={name}|bullet|1|{request['initial_speed']:g}|0|0|0|12|{proof['active_timer']}|8|ignore-floor")
        lines.append(f"projectile-spatial-ramp={name}|{proof['speed_gain']:g}|{request['speed_cap']:g}")
    receipt["native_timing"] = {"release_tick": marker, "move_ticks": completion, "refill_ticks": 300}
    receipt["rifle_action_test"] = {
        **proof, "close_range": close, "turn_step": turn, "scope": "grounded normal ranged B, unit step",
        "stand_ins": ["unit-step upper VM, repeat playback and centre poses", "target points and movement", "cancel inputs and cleanup",
                      "unguided bearing, collision, stage exits and carrier retirement"],
    }
    lines.insert(2, "# Turning volley: upper VM, targets, movement, cleanup, collision and retirement are stand-ins.")
    return ("\n".join(changes.get(line, line) for line in lines)+"\n").encode("ascii")
