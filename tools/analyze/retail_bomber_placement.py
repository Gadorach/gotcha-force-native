"""Emit exact normal Bomber placement profiles through the shared native rows."""
from dataclasses import dataclass
from hashlib import sha256
import struct

from tools.analyze import retail_bomber_pose_binding as binding
from tools.analyze import retail_world_b_placement as placement
from tools.analyze.retail_basic_shot_test import whole_body_pose


s = binding.s
POSE_SHA256 = "6fee44117a0728830d2a7691ee0bf95da910b755d84153ca7c47059b9faf28eb"
PARENT_SHA256 = "2934423345d6d87e948edd1336fef00869c5c3bfec5a25678381a0c858c28a28"
SEQUENCE = "gg4e08-bomber-b-sequence.json"
REMOTE_X_RECEIPT = "gg4e08-remote-x-sequence.json"
REMOTE_X_SHA256 = "2ee8ea50a5c99b99ab5fe63938053aa27192d557acdcc225b2d4e7160cda92d9"
RECEIPTS = {
    "gg4e08-bomber-pose-binding.json": POSE_SHA256,
    binding.PRIOR: binding.PRIOR_SHA256,
    "gg4e08-world-b-placement.json": binding.context.PRIOR["gg4e08-world-b-placement.json"],
    "gg4e08-type41-parent-contact.json": PARENT_SHA256,
    SEQUENCE: "bc8df7ff402a9844d95fda5fd2158750ba512dc612aa7c2565730ea79afc7b78",
}
HANDS = [(7, 1), (11, 2)]
FRESH_GATE_VISITS = 5
X_CLOSE_ROW = "placement-command=x|placement-stock|parent|first-placed-v1"
X_CLOSE_POLICY = {
    "button": "fresh grounded x", "selector": "oldest published owned parent",
    "stock_debit": 0, "shape_close_delay": 0, "stock_return_delay": 1, "carrier_return_delay": 2,
    "terminal_child": "not requested",
}


@dataclass(frozen=True)
class Launch:
    token: int
    bone: int
    x: float
    yaw: int

    def profile(self):
        return {"point_bone": self.bone, "local_xyz": [self.x, 25.874, 0], "direction_bone": 1, "signed_yaw": self.yaw}

    def row(self, field):
        return f"{field}=parent|{self.bone}|{self.x}|25.874|0|1|{self.yaw}"

    def matches(self, request, origin, key):
        return request == {"key": key, "pose": self.token} and (
            origin["owner_pose_matrix_slot"], origin["direction_basis_matrix_slot"],
            origin["yaw_operand"], origin["local_point_bits"], origin["launch_speed_scale_bits"]
        ) == (self.bone, 1, self.yaw, ["420076C9" if self.x > 0 else "C20076C9", "41CEFDF4", "00000000"], "40A00000")


@dataclass(frozen=True)
class Scope:
    name: str
    source: tuple
    level: tuple
    roles: tuple
    amount_row: int
    base: Launch
    even: Launch | None = None
    body_material: str | None = None

    @property
    def borg(self):
        return f"gg4e08:{self.source[0]:04x}"

    @property
    def test_key(self):
        return f"{self.name.lower().replace(' ', '_')}_placement_test"


# The motion roles are independently checked against each exact local
# archive; neither recipe binds a B-action animation or a source pose clock.
TIME = Scope("Time Bomber", placement.TIME, (220, 10, 10, 2, 0, 3, 3, 1, 300), (
    ("idle", "ground-stop", 0, 0, 576, 116.),
    ("walk", "ground-travel", 0, 1, 10112, 29.),
    ("air", "air-continuation", 0, 24, 102688, 1.),
    ("dash", "ground-dash-forward", 0, 2, 15872, 35.),
), 0x80336418, Launch(10, 8, 32.116, 16384))
REMOTE = Scope("Remote Bomber", placement.REMOTE, (220, 8, 8, 2, 0, 0, 0, 1, 0), (
    ("idle", "ground-stop", 0, 0, 544, 116.),
    ("walk", "ground-travel", 0, 1, 10080, 29.),
    ("air", "air-continuation", 0, 24, 107200, 1.),
    ("dash", "ground-dash-forward", 0, 2, 15840, 45.),
), 0x80336430, Launch(12, 4, -32.116, -16384), Launch(11, 8, 32.116, 16384), "immutable-highlight")
SCOPES = {scope.borg: scope for scope in (TIME, REMOTE)}
REMOTE_BATTLE_RECEIPTS = {
    REMOTE_X_RECEIPT: REMOTE_X_SHA256,
    "gg4e08-type41-parent-contact.json": "2934423345d6d87e948edd1336fef00869c5c3bfec5a25678381a0c858c28a28",
    "gg4e08-bomber-flight.json": "d366554b680d22c73f6f820ddb2bf8cd049f69a01f47d0284a998043e0b1df3b",
    "gg4e08-remote-area-policy.json": "306aec75b93b86738fb13d84988e172999cb38743e7964c5b76bdd03b05dc4af",
    "gg4e08-remote-area-cascade.json": "af460b0f739a63496f5a91a0ebbb4d78d840dd70eb14d35ad6065cf9c84c07f5",
}


def verify_remote_x_close():
    """Qualify the parent closure only; child allocation and damage are not bound."""
    report = s.read_metadata(s.MAPS / REMOTE_X_RECEIPT, REMOTE_X_SHA256)
    _, member, digest, _ = REMOTE.source
    if ((report["kind"], report["source_dol_sha256"], report["source_afs_sha256"]) !=
            ("gf-retail-remote-x-sequence", s.SOURCE_SHA256, s.AFS_SHA256)
            or (report["variant"], report["afs_member"], report["member_sha256"]) != ("normal", member, digest)
            or (report["actors_by_seat"], report["owner_seat"]) != (["gg4e08:000a", REMOTE.borg], 1)
            or report["parent"] != {"type": 41, "key": 3, "stock_channel": 0, "owner_latch_field": "6F7"}):
        raise ValueError("Remote X source or paying parent differs from the placement profile")
    cases = {c["case"]: c for c in report["cases"]}
    cap = cases["x-at-full-stock"]["visits"][0]
    writer = {"caller": "800E0E7C", "channel": 0, "seat": 1}
    if (not cap["fresh_x"] or cap["stock_before"] != 8 or cap["stock_after_world"] != 8
            or cap["owner_latch_at_actor_pass_end"] or cap["area_request"] or cap["retirement_writer"]):
        raise ValueError("Remote X full-stock refusal changed")
    for name in ("admitted", "admitted-reversed-cells", "no-area-cell-then-new-press",
                 "no-area-descriptor-pair", "no-area-shape"):
        case = cases[name]
        first, returned, released = case["visits"][:3]
        request = first["area_request"] or {}
        if (case["b_stock_after_debit"] != [7, 6] or case["b_factory_poses"] != [12, 11]
                or not first["fresh_x"] or not first["owner_latch_at_actor_pass_end"]
                or (first["stock_before"], first["stock_after_actor_pass"], first["stock_after_world"]) != (6, 6, 6)
                or first["b_counter_at_actor_pass_end_bits"] != "40800000" or first["retirement_writer"]
                or (request.get("caller"), request.get("key"), request.get("selected_parent_in_placement_order"),
                    request.get("owner_latch_at_request")) != ("800E0AAC", 20, 1, False)
                or any(v["fresh_x"] or not v["held_x"] or v["area_request"] or v["stock_after_world"] != 7
                       for v in (returned, released))
                or [v["parent_phase_by_placement_order"] for v in (first, returned, released)] != [[2, 1], [3, 1], [None, 1]]
                or returned["retirement_writer"] != writer or released["retirement_writer"]):
            raise ValueError("Remote X first-parent selection or return schedule changed")
    _, fresh, second_return, cell_release = cases["no-area-cell-then-new-press"]["visits"][3:]
    if (not fresh["fresh_x"] or (fresh["area_request"] or {}).get("selected_parent_in_placement_order") != 2
            or fresh["stock_after_world"] != 7 or second_return["stock_after_world"] != 8
            or second_return["retirement_writer"] != writer or cell_release["parent_phase_by_placement_order"] != [None, None]):
        raise ValueError("Remote X follow-up did not retain the sibling's custody")


def qualify(image, scope, *, x_close_test=False):
    if x_close_test and scope != REMOTE:
        raise ValueError("X close-only is qualified for exact normal Remote Bomber only")
    model, member, digest, _ = scope.source
    borg = scope.borg
    _, capacity, key, base_token, lifetime, record, _, site = placement.SCOPE[model]
    config, contexts = (f"{a:08X}" for a in binding.context.CONFIGS[model])
    binding.verify_source(image)
    reports = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in RECEIPTS.items()}
    if any(report["source_dol_sha256"] != s.SOURCE_SHA256 or report["source_afs_sha256"] != s.AFS_SHA256
           for report in reports.values()):
        raise ValueError(f"{scope.name} placement evidence does not share the exact source")
    posed, opened, paid, joined = (next(w for w in reports[name]["witnesses"] if w["borg"] == borg) for name in (
        "gg4e08-bomber-pose-binding.json", binding.PRIOR, "gg4e08-world-b-placement.json", SEQUENCE))
    contact = next(row for row in reports["gg4e08-type41-parent-contact.json"]["cases"]
                   if row["borg"] == borg and row["case"] == "outgoing-near")
    if (any((w["variant"], w["afs_member"], w["member_sha256"]) != ("normal", member, digest)
            for w in (posed, opened, paid, joined))
            or (opened["installed_config"], opened["context_table"], opened["ordinary_b_mode"], opened["close_b_mode"]) !=
                (config, contexts, 1, -1)
            or (paid["parent_type"], paid["factory_call_site"], paid["debit_channel"], paid["debit_cost"]) != (41, site, 0, 1)
            or (joined["installed_config"], joined["factory_call_site"], scope.base.token) != (config, site, base_token)
            or (contact["parent_radius"], contact["parent_shape_role"], contact["first_amount_row"],
                int.from_bytes(image.read(scope.amount_row, 2, "data"), "big")) != (20, 3, f"{scope.amount_row:08X}", 30)
            or [(row["source_matrix_slot"], row["package_logical_bone"]) for row in posed["bindings"]] != [(1, 1), (4, 4), (8, 8)]):
        raise ValueError(f"{scope.name} placement source gates disagree")
    for layout in opened["layouts"]:
        first = layout["cases"][0]
        if ((first["before_debit_stock"], first["after_actor_pass_stock"], first["close_callback_ran"]) !=
                (capacity, capacity-1, False) or not scope.base.matches(first["factory_request"], first["origin"], key)):
            raise ValueError(f"{scope.name} exact B origin changed")
    if scope.even:
        even = next(row for row in opened["layouts"][0]["cases"] if row["case"] == "declared-even-post-debit")
        if ((even["before_debit_stock"], even["after_actor_pass_stock"], even["close_callback_ran"]) !=
                (capacity-1, capacity-2, False) or not scope.even.matches(even["factory_request"], even["origin"], key)):
            raise ValueError(f"{scope.name} exact even-stock B origin changed")
    for trial in paid["controls"]:
        _, no_carrier, no_shape, admitted = trial["cases"]
        birth = admitted["samples"][0]
        if (no_carrier["return_writer"]["visit"] != 1 or no_shape["return_writer"]["visit"] != 2
                or (birth["owning_view_record"], birth["remaining_countdown_if_active"], birth["stock_after_world"]) !=
                    (record, lifetime, capacity-1)
                or not birth["same_parent_shape_in_both_lists"]):
            raise ValueError(f"{scope.name} paid admission/refusal scope changed")
    cases = {case["case"]: case["visits"] for case in joined["cases"]}
    for name, reopen, refund in (("blocked-then-held-past-reopen", 8, False), ("fresh-at-earliest-reopen", 6, False),
                                 ("first-no-carrier", 6, True), ("first-no-shape", 6, True)):
        rows = cases[name]
        payments = [row for row in rows if row["factory_request"]]
        second = scope.even if scope.even and not refund else scope.base
        if (any(row["incoming_secondary_rate"] != 1 for row in rows)
                or [row["visit"] for row in payments] != [1, reopen]
                or [row["stock_at_actor_boundary"] for row in payments] != [capacity-1, capacity-(1 if refund else 2)]
                or [row["factory_request"] for row in payments] != [{"key": key, "pose": pose.token} for pose in (scope.base, second)]
                or any(row["counter_after_world"] != FRESH_GATE_VISITS for row in payments)
                or rows[4]["counter_at_hook"] != 1 or rows[5]["counter_at_hook"] != 0):
            raise ValueError(f"{scope.name} unit-rate placement schedule or post-debit pose changed")
    empty = opened["layouts"][0]["cases"][3]
    if (empty["before_debit_stock"], empty["factory_request"], empty["cooldown_after_actor_pass_bits"]) != (0, None, "40A00000"):
        raise ValueError(f"{scope.name} empty-stock gate changed")
    factory = {"family": 41, "key": key, "call_site": site}
    if scope.even:
        factory["post_debit_pose_tokens"] = {"odd": scope.base.token, "even": scope.even.token}
    else:
        factory["pose_token"] = scope.base.token
    source = {
        "borg": borg, "variant": "normal", "afs_member": member, "member_sha256": digest,
        "source_receipts": dict(RECEIPTS), "installed_role_sha256": posed["installed_role_sha256"],
        "scope": "normal grounded B unit-rate input gate and placement; not retail release timing, pose, trajectory or terminal combat",
        "source_factory": factory,
        "source_stock": {"channel": 0, "capacity": capacity, "cost": 1},
        "launch": scope.base.profile(),
        "source_parent": {"hp": 1, "radius": 20, "base_countdown": lifetime, "view_record": record, "speed_scale": 5, "raw_power": 30},
        "native_policy": {"pose": "locomotion only", "release_frame": 1, "action_ticks": 4, "lifetime": lifetime,
                          "flight": "ordinary native linear shot; no stage contact", "damage": "raw power used as native proxy",
                          "visual": f"record {record} sampled by shared native renderer at 100 percent",
                          "input_cooldown_visits": FRESH_GATE_VISITS, "source_slowdown": False, "terminal_area": False, "x": False},
        "retail_behavior_verified": False,
    }
    if scope.even:
        source["launch_even"] = scope.even.profile()
    if scope.body_material:
        source["native_policy"]["body_material"] = scope.body_material
    if x_close_test:
        verify_remote_x_close()
        source["source_receipts"][REMOTE_X_RECEIPT] = REMOTE_X_SHA256
        source["scope"] = ("normal grounded B placement and X parent closure only; "
                           "not retail release timing, pose, trajectory or terminal combat")
        source["native_policy"]["x"] = True
        source["native_policy"]["x_close_only"] = dict(X_CLOSE_POLICY)
    return source


def remote_sound_pair(image, tone_banks):
    """The paid caller and the successfully bound child have different cues."""
    from tools.analyze.retail_projectile_sfx import tone_candidate
    for at, size, digest in (
            (0x80130590, 0x68, "6a94bca3b12fbc1a46f00f4b71e48cf1be9f5c198ba83beee97b6511b76436c4"),
            (0x80086084, 0x1E4, "336ef667addefcfec2d795c35aeadcde026a043547a27f977f14529362b6dcfd"),
            (0x802DA388, 36, "1165a6d063c8c1febec1150c3b217343e96dd69a3cc12751716af30275b8480f"),
            (0x800F036C, 0x54, "ef81b5c3d2e79825e2191621107327329cabc6651c9828613801b9f25230712f")):
        if sha256(image.read(at,size)).hexdigest()!=digest:
            raise ValueError("Remote placement or area sound callback mismatch")
    paid, = struct.unpack(">h",image.read(0x801305F2,2))
    blast, = struct.unpack(">i",image.read(0x802DA388+32,4))
    tones = [tone_candidate(i,tone_banks) for i in (paid,blast)]
    if ((paid,blast)!=(170,12) or [t.get("tone_record_sha256") for t in tones]!=[
            "dbed8c1bcd30d56c2a4b2df594b5dfe2d44482d1e33891e38a9020ec356fa827",
            "5102f8b4918eb3643c40ccb9eabff35bacc420a75b1288fde414c6d137b1b0d9"]):
        raise ValueError("Remote placement or area tone mismatch")
    return [(t["bank"],t["tone"]) for t in tones]


def bind_remote_battle(image, files, source, archive, audio=None):
    """Extend the exact B-only profile after the original rig and stock checks."""
    from tools.analyze.retail_ninja_presentation import explosion_rows
    if (source["borg"] != REMOTE.borg or source["source_receipts"] != RECEIPTS or
            source["native_policy"]["x"] or source["native_policy"]["terminal_area"] or "visual/impact.hsd" in files):
        raise ValueError("Remote battle needs the unextended normal B placement")
    verify_remote_x_close()
    for at, size, digest in (
            (0x80130330, 0x308, "7226dd4d0fbd15658e7c2d6fbac5c92f4b6ce31bc4a09afb9bfb8f162f86aa1a"),
            (0x801C621C, 0x484, "951a35a04e77205a8d25b4c2e92000e3281bd37c297e9c3767f56c86129770de"),
            (0x800E058C, 0x8F0, "6af437b468b2ecab434423ac2144dcdf8f3ac952b5d1d164d28c6e13ab2ba985")):
        if sha256(image.read(at, size)).hexdigest() != digest:
            raise ValueError("Remote placement or mount callback mismatch")
    reports = {k: s.read_metadata(s.MAPS / k, pin) for k, pin in REMOTE_BATTLE_RECEIPTS.items()}
    flight = reports["gg4e08-bomber-flight.json"]["shared_operands"]
    policy = reports["gg4e08-remote-area-policy.json"]
    clock = policy["shape_clock"]
    area = policy["static_area_rows"][1]
    if (area != reports["gg4e08-remote-area-cascade.json"]["area_row"] or
            (area["key"], area["group"], area["raw_power"]) != (20, 180, 20) or
            image.read(0x803170A0, 20) != bytes.fromhex("10000258 00010102 40a00000 bdcccccd 00000014") or
            image.read(0x8043BC90, 16) != bytes.fromhex("00000000 3ecccccd 3d4ccccd 3f800000")):
        raise ValueError("Remote flight, area or growth operands changed")
    lines = [X_CLOSE_ROW, "part-material=5|0|0|9|loop"]
    for i, (slot, parity, bone) in enumerate((("right-bomb", "even", 8), ("left-bomb", "odd", 4))):
        row = image.read(0x80389F68+20*i, 20)
        record, joint, reset, yaw, x, y, z = struct.unpack(">4h3f", row)
        if ((record, joint, reset, yaw) != (5, bone, i, 0) or
                row[8:] != bytes.fromhex(("c2027766" if i else "42027766")+"41cc978d00000000")):
            raise ValueError("Remote shoulder mount mismatch")
        lines += [f"part-record={slot}|{joint}|{record}", f"part-pose={slot}|{x:.9g}|{y:.9g}|{z:g}|0|0|0",
                  f"part-placement={slot}|{parity}|0.05"]
    queries = clock["shape_return"]-clock["first_publish"]
    tail = clock["carrier_and_view_return"]-clock["shape_return"]
    lines += [
        "# Stand-ins: fixed bob phase, native body contact and raw power damage; unit visits only.",
        f"placement-flight=parent|speed-first-bob-v1|0.1|0|{int(flight['post_stop_angle_step'], 16)}|"
        f"{flight['bob_amplitude']:g}|{flight['floor_margin']:g}|{flight['anchor_fall_step']:g}",
        f"placement-shape=parent|swept-sphere-v1|{flight['swept_shape_distance_threshold']:g}",
        f"placement-terminal-area-scaled=parent|command-damage-expiry|{clock['raw_radius']}|0.01|0.1|1.25|{queries}|20",
        f"placement-terminal-area-tail=parent|{tail}", "placement-terminal-area-hit=parent|owned|20",
        "placement-terminal-area-friendly=parent|5|5",
        "impact-record-bank=visual/impact.hsd",
    ]
    art = explosion_rows(image, archive, key=20)
    if audio is not None:
        paid,blast = audio
        paths = ("audio/placement.pcm","audio/explosion.pcm")
        if (any(p in files for p in paths) or b"placement-sounds=" in files["gameplay.txt"] or
                not 0<len(paid)<=48000*4*3 or not 0<len(blast)<=48000*4*4 or len(paid)%4 or len(blast)%4):
            raise ValueError("conflicting or invalid Remote PCM")
        files.update(zip(paths,audio,strict=True))
        lines.append(f"placement-sounds=parent|{paths[0]}|{paths[1]}")
        source["placement_audio"] = dict(paid=170, area_bound=12, sites=["801305F4","8008623C"],
                                         scope="dry PCM, shared native mixer")
    files["gameplay.txt"] += ("\n".join(lines)+"\n").encode("ascii")+b"\n".join(art)+b"\n"
    files["visual/impact.hsd"] = archive
    source["source_receipts"].update(REMOTE_BATTLE_RECEIPTS)
    source["scope"] = "normal grounded paid placement, stock mounts, unit flight, fresh X and type-5 key 20"
    source["native_policy"].update(
        x=True, terminal_area=True, flight="speed-first; fixed phase zero stand-in", visual="record 5; material loop",
        damage="stand-in: raw power with quarter friendly area; native body proxies and no indexed modifiers")


def battle_test(model, member, digest, *, prefix, body, motion, actor, hit, joints, parts, mounts,
                candidates, pace, level, clips, timing, source, scope, remote_battle=False):
    if remote_battle and (scope != REMOTE or source.get("native_policy", {}).get("x")):
        raise ValueError("Remote battle requires the normal B placement")
    native = source.get("native_policy", {}) if source else {}
    enabled = native.get("x") is True
    receipts = RECEIPTS | {REMOTE_X_RECEIPT: REMOTE_X_SHA256} if enabled else RECEIPTS
    if (model, member, digest) != scope.source[:3] or not source or (
            source.get("source_receipts") != receipts or source.get("borg") != scope.borg
            or (source.get("variant"), source.get("afs_member"), source.get("member_sha256")) != ("normal", member, digest)
            or native.get("input_cooldown_visits") != FRESH_GATE_VISITS or native.get("terminal_area") is not False
            or (enabled and (scope != REMOTE or native.get("x_close_only") != X_CLOSE_POLICY))
            or (not enabled and (native.get("x") is not False or "x_close_only" in native))):
        raise ValueError(f"{scope.name} placement requires the exact normal source")
    pose = whole_body_pose(joints)
    blobs = {"rig_prefix": prefix, "model": body, "pose_profile": pose}
    assets = {i: h for i, _, h in scope.source[3]}
    if ({name: sha256(raw).hexdigest() for name, raw in blobs.items()} != source["installed_role_sha256"]
            or any(sha256(raw).hexdigest() != assets[i] for i, raw in ((0, actor), (2, hit), (3, motion)))
            or level != scope.level or actor[0x9F] != 3):
        raise ValueError(f"{scope.name} placement body, pose, or level-one operands changed")
    if mounts or [(part["joint"], part["record"]) for part in parts["default_candidates"]] != HANDS or (
            not pace or (pace["operand"], pace["record"], pace["native_units_per_tick_x100"]) != ("02C", 0, 500)):
        raise ValueError(f"{scope.name} placement normal part or locomotion binding changed")
    for _, role, g, c, offset, end in scope.roles:
        rows = [r for r in timing if r["archive_offset"] == offset]
        if [tuple(r[1:]) for r in candidates if r[0] == role] != [(g, c)]:
            raise ValueError(f"{scope.name} placement locomotion role changed")
        if ((g, c, offset) not in tuple(map(tuple, clips)) or len(rows) != 1
                or (rows[0]["aobj_flags"], rows[0]["public_joint_count"], rows[0]["authored_end_frames"]) != ([0], 20, [end])
                or rows[0].get("strict_metadata_refusals")):
            raise ValueError(f"{scope.name} placement normal locomotion clip changed")
    _, capacity, _, _, lifetime, record, _, _ = placement.SCOPE[model]
    floor = "stop-on-stage" if remote_battle else "ignore-floor"
    lines = [
        "GFBORG-GAMEPLAY 1", "# Scoped placement with unit-rate input gate. Not retail combat or pose timing.",
        "variant=normal", f"health={scope.level[0]}", "movement=grounded-v1|5.00|13|15",
        "rig-prefix=visual/body.prefix", "pose-profile=visual/body.pose", "body-record=0",
        *([f"body-material={scope.body_material}"] if scope.body_material else []),
        *(f"{field}={g}:{c}" for field, _, g, c, _, _ in scope.roles),
        "part-record=right-hand|7|1", "part-record=left-hand|11|2", "air-action-budget=3",
        f"stock=placement-stock|{capacity}|on-return", f"projectile=parent|orb|1|5|0|0|0|20|{lifetime}|30|{floor}",
        "projectile-placement=parent|dual-role-v1|1", f"projectile-record=parent|{record}|100",
        scope.base.row("placement-launch"),
        *([scope.even.row("placement-launch-even")] if scope.even else []),
        "move=set-bomb|b|10|grounded|4|none", "entry-stock=set-bomb|placement-stock|1",
        f"placement-cooldown=set-bomb|{source['native_policy']['input_cooldown_visits']}",
        "release=set-bomb|1|placement-stock|1|parent",
    ]
    if enabled:
        lines.append(X_CLOSE_ROW)
    return ("\n".join(lines)+"\n").encode("ascii"), pose, source
