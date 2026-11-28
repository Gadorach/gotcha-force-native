"""Emit exact normal Bomber placement profiles through the shared native rows."""
from dataclasses import dataclass
from hashlib import sha256

from tools.analyze import retail_bomber_pose_binding as binding
from tools.analyze import retail_world_b_placement as placement
from tools.analyze.retail_basic_shot_test import whole_body_pose


s = binding.s
POSE_SHA256 = "6fee44117a0728830d2a7691ee0bf95da910b755d84153ca7c47059b9faf28eb"
PARENT_SHA256 = "2934423345d6d87e948edd1336fef00869c5c3bfec5a25678381a0c858c28a28"
SEQUENCE = "gg4e08-bomber-b-sequence.json"
RECEIPTS = {
    "gg4e08-bomber-pose-binding.json": POSE_SHA256,
    binding.PRIOR: binding.PRIOR_SHA256,
    "gg4e08-world-b-placement.json": binding.context.PRIOR["gg4e08-world-b-placement.json"],
    "gg4e08-type41-parent-contact.json": PARENT_SHA256,
    SEQUENCE: "bc8df7ff402a9844d95fda5fd2158750ba512dc612aa7c2565730ea79afc7b78",
}
HANDS = [(7, 1), (11, 2)]
FRESH_GATE_VISITS = 5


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


def qualify(image, scope):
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
    return source


def battle_test(model, member, digest, *, prefix, body, motion, actor, hit, joints, parts, mounts,
                candidates, pace, level, clips, timing, source, scope):
    if (model, member, digest) != scope.source[:3] or not source or (
            source.get("source_receipts") != RECEIPTS or source.get("borg") != scope.borg
            or source.get("member_sha256") != digest or source["native_policy"]["input_cooldown_visits"] != FRESH_GATE_VISITS):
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
    lines = [
        "GFBORG-GAMEPLAY 1", "# Scoped placement with unit-rate input gate. Not retail combat or pose timing.",
        "variant=normal", f"health={scope.level[0]}", "movement=grounded-v1|5.00|13|15",
        "rig-prefix=visual/body.prefix", "pose-profile=visual/body.pose", "body-record=0",
        *([f"body-material={scope.body_material}"] if scope.body_material else []),
        *(f"{field}={g}:{c}" for field, _, g, c, _, _ in scope.roles),
        "part-record=right-hand|7|1", "part-record=left-hand|11|2", "air-action-budget=3",
        f"stock=placement-stock|{capacity}|on-return", f"projectile=parent|orb|1|5|0|0|0|20|{lifetime}|30|ignore-floor",
        "projectile-placement=parent|dual-role-v1|1", f"projectile-record=parent|{record}|100",
        scope.base.row("placement-launch"),
        *([scope.even.row("placement-launch-even")] if scope.even else []),
        "move=set-bomb|b|10|grounded|4|none", "entry-stock=set-bomb|placement-stock|1",
        f"placement-cooldown=set-bomb|{source['native_policy']['input_cooldown_visits']}",
        "release=set-bomb|1|placement-stock|1|parent",
    ]
    return ("\n".join(lines)+"\n").encode("ascii"), pose, source
