"""Emit one exact normal Time Bomber package with a scoped authored carrier."""
from hashlib import sha256

from tools.analyze import retail_bomber_pose_binding as binding
from tools.analyze import retail_world_b_placement as placement
from tools.analyze.retail_basic_shot_test import whole_body_pose


MODEL, MEMBER, MEMBER_SHA256, ASSETS = placement.TIME
BORG = "gg4e08:0106"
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
# Native motion remains the indexed locomotion pose; this is not an
# animation request for source factory pose token 10.
ROLES = (
    ("idle", "ground-stop", 0, 0, 576, 116.),
    ("walk", "ground-travel", 0, 1, 10112, 29.),
    ("air", "air-continuation", 0, 24, 102688, 1.),
    ("dash", "ground-dash-forward", 0, 2, 15872, 35.),
)
HANDS = [(7, 1), (11, 2)]


def qualify(image):
    binding.verify_source(image)
    reports = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in RECEIPTS.items()}
    if any(report["source_dol_sha256"] != s.SOURCE_SHA256 or report["source_afs_sha256"] != s.AFS_SHA256
           for report in reports.values()):
        raise ValueError("Time Bomber placement evidence does not share the exact source")
    posed = next(w for w in reports["gg4e08-bomber-pose-binding.json"]["witnesses"] if w["borg"] == BORG)
    opened = next(w for w in reports[binding.PRIOR]["witnesses"] if w["borg"] == BORG)
    paid = next(w for w in reports["gg4e08-world-b-placement.json"]["witnesses"] if w["borg"] == BORG)
    joined = next(w for w in reports[SEQUENCE]["witnesses"] if w["borg"] == BORG)
    contact = next(row for row in reports["gg4e08-type41-parent-contact.json"]["cases"]
                   if row["borg"] == BORG and row["case"] == "outgoing-near")
    if (any((w["variant"], w["afs_member"], w["member_sha256"]) != ("normal", MEMBER, MEMBER_SHA256)
            for w in (posed, opened, paid, joined))
            or (opened["installed_config"], opened["close_b_mode"]) != ("80335F48", -1)
            or (paid["parent_type"], paid["factory_call_site"], paid["debit_channel"], paid["debit_cost"]) != (41, "80130580", 0, 1)
            or (contact["parent_radius"], contact["parent_shape_role"], contact["first_amount_row"],
                int.from_bytes(image.read(0x80336418, 2, "data"), "big")) != (20, 3, "80336418", 30)
            or [(row["source_matrix_slot"], row["package_logical_bone"]) for row in posed["bindings"]] != [(1, 1), (4, 4), (8, 8)]):
        raise ValueError("Time Bomber placement source gates disagree")
    for layout in opened["layouts"]:
        first = layout["cases"][0]
        origin = first["origin"]
        if (first["factory_request"] != {"key": 2, "pose": 10} or first["before_debit_stock"] != 10
                or first["after_actor_pass_stock"] != 9 or first["close_callback_ran"]
                or (origin["owner_pose_matrix_slot"], origin["direction_basis_matrix_slot"], origin["yaw_operand"],
                    origin["local_point_bits"], origin["launch_speed_scale_bits"]) != (
                    8, 1, 16384, ["420076C9", "41CEFDF4", "00000000"], "40A00000")):
            raise ValueError("Time Bomber exact B origin changed")
    for trial in paid["controls"]:
        _, no_carrier, no_shape, admitted = trial["cases"]
        birth = admitted["samples"][0]
        if (no_carrier["return_writer"]["visit"] != 1 or no_shape["return_writer"]["visit"] != 2
                or (birth["owning_view_record"], birth["remaining_countdown_if_active"], birth["stock_after_world"]) != (3, 180, 9)
                or not birth["same_parent_shape_in_both_lists"]):
            raise ValueError("Time Bomber paid admission/refusal scope changed")
    blocked, earliest, no_carrier, no_shape = (case["visits"] for case in joined["cases"])
    fresh_gate_ticks = 5
    for rows, reopen in ((blocked, 8), (earliest, 6), (no_carrier, 6), (no_shape, 6)):
        if (any(row["incoming_secondary_rate"] != 1 for row in rows)
                or [row["visit"] for row in rows if row["factory_request"]] != [1, reopen]
                or any(row["counter_after_world"] != fresh_gate_ticks for row in rows if row["factory_request"])):
            raise ValueError("Time Bomber unit-rate placement gate changed")
    empty = opened["layouts"][0]["cases"][3]
    if (empty["before_debit_stock"], empty["factory_request"], empty["cooldown_after_actor_pass_bits"]) != (0, None, "40A00000"):
        raise ValueError("Time Bomber empty-stock gate changed")
    return {
        "borg": BORG, "variant": "normal", "afs_member": MEMBER, "member_sha256": MEMBER_SHA256,
        "source_receipts": dict(RECEIPTS), "installed_role_sha256": posed["installed_role_sha256"],
        "scope": "normal grounded B unit-rate input gate and placement; not retail release timing, pose, trajectory or terminal combat",
        "source_factory": {"family": 41, "key": 2, "pose_token": 10, "call_site": "80130580"},
        "source_stock": {"channel": 0, "capacity": 10, "cost": 1},
        "launch": {"point_bone": 8, "local_xyz": [32.116, 25.874, 0], "direction_bone": 1, "signed_yaw": 16384},
        "source_parent": {"hp": 1, "radius": 20, "base_countdown": 180, "view_record": 3, "speed_scale": 5, "raw_power": 30},
        "native_policy": {"pose": "locomotion only", "release_frame": 1, "action_ticks": 4, "lifetime": 180,
                          "flight": "ordinary native linear shot; no stage contact", "damage": "raw power used as native proxy",
                          "visual": "record 3 sampled by shared native renderer at 100 percent",
                          "input_cooldown_visits": fresh_gate_ticks, "source_slowdown": False, "terminal_area": False, "x": False},
        "retail_behavior_verified": False,
    }


def battle_test(model, member, digest, *, prefix, body, motion, actor, hit, joints, parts, mounts,
                candidates, pace, level, clips, timing, source):
    if (model, member, digest) != (MODEL, MEMBER, MEMBER_SHA256) or not source or (
            source.get("source_receipts") != RECEIPTS or source.get("borg") != BORG
            or source.get("member_sha256") != MEMBER_SHA256 or source["native_policy"]["input_cooldown_visits"] != 5):
        raise ValueError("Time Bomber placement requires the exact normal source")
    pose = whole_body_pose(joints)
    blobs = {"rig_prefix": prefix, "model": body, "pose_profile": pose}
    if ({name: sha256(raw).hexdigest() for name, raw in blobs.items()} != source["installed_role_sha256"]
            or sha256(motion).hexdigest() != next(h for i, _, h in ASSETS if i == 3)
            or sha256(hit).hexdigest() != next(h for i, _, h in ASSETS if i == 2)
            or sha256(actor).hexdigest() != next(h for i, _, h in ASSETS if i == 0)
            or level != (220, 10, 10, 2, 0, 3, 3, 1, 300) or actor[0x9F] != 3):
        raise ValueError("Time Bomber placement body, pose, or level-one operands changed")
    if mounts or [(part["joint"], part["record"]) for part in parts["default_candidates"]] != HANDS or (
            not pace or (pace["operand"], pace["record"], pace["native_units_per_tick_x100"]) != ("02C", 0, 500)):
        raise ValueError("Time Bomber placement normal part or locomotion binding changed")
    for _, role, g, c, offset, end in ROLES:
        rows = [r for r in timing if r["archive_offset"] == offset]
        if [tuple(r[1:]) for r in candidates if r[0] == role] != [(g, c)]:
            raise ValueError("Time Bomber placement locomotion role changed")
        if ((g, c, offset) not in tuple(map(tuple, clips)) or len(rows) != 1
                or (rows[0]["aobj_flags"], rows[0]["public_joint_count"], rows[0]["authored_end_frames"]) != ([0], 20, [end])
                or rows[0].get("strict_metadata_refusals")):
            raise ValueError("Time Bomber placement normal locomotion clip changed")
    lines = [
        "GFBORG-GAMEPLAY 1", "# Scoped placement with unit-rate input gate. Not retail combat or pose timing.",
        "variant=normal", "health=220", "movement=grounded-v1|5.00|13|15",
        "rig-prefix=visual/body.prefix", "pose-profile=visual/body.pose", "body-record=0",
        *(f"{field}={g}:{c}" for field, _, g, c, _, _ in ROLES),
        "part-record=right-hand|7|1", "part-record=left-hand|11|2", "air-action-budget=3",
        "stock=placement-stock|10|on-return", "projectile=parent|orb|1|5|0|0|0|20|180|30|ignore-floor",
        "projectile-placement=parent|dual-role-v1|1", "projectile-record=parent|3|100",
        "placement-launch=parent|8|32.116|25.874|0|1|16384",
        "move=set-bomb|b|10|grounded|4|none", "entry-stock=set-bomb|placement-stock|1",
        f"placement-cooldown=set-bomb|{source['native_policy']['input_cooldown_visits']}",
        "release=set-bomb|1|placement-stock|1|parent",
    ]
    return ("\n".join(lines)+"\n").encode("ascii"), pose, source
