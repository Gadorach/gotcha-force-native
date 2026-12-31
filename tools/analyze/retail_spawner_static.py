"""Authored single-shot B for 0f04 from the shared 80-byte child.

The B state machine aims through 800853EC, then pays channel 0 before
requesting row 23 through 80084600. The native free projectile keeps
the row speed and timer. Its stock policy and placement are stand-ins.
"""
from tools.analyze.retail_basic_shot_test import whole_body_pose

MODEL = 0x0F04
CALLBACK = 0x801F0EC4
CONFIG = "803A15D8"
CONTEXT_TABLE = "803A17B0"
MAIN_HANDLER = "801F0E8C"
ROW_KEY = 23
ROW_SPEED = 25.0
ROW_LIFETIME = 60
AUTHORED_DAMAGE = 8
AUTHORED_RADIUS = 16
ORIGIN_JOINT = 2
ORIGIN_HEIGHT = 60
AUTHORED_PACE = 600


def battle_test(model, joints, level, actions):
    if model != MODEL or level[0] < 1 or level[0] > 10000:
        raise ValueError("static spawner shot needs its exact model and health")
    if any(actions.get(k) for k in ("refused_bindings", "open_path_boundaries", "unresolved_stores")):
        raise ValueError("static spawner shot needs its exact installer scope")
    profile = next((p for p in actions.get("profiles", []) if p.get("config") == CONFIG), None)
    if (profile is None or profile.get("context_table") != CONTEXT_TABLE or
            profile.get("main_handler") != MAIN_HANDLER):
        raise ValueError("static spawner shot needs its exact installer profile")
    neutral = []
    for group in profile.get("groups", []):
        if group.get("group") != "B-shot":
            continue
        for row in group.get("rows", []):
            if (0, 0) in map(tuple, row.get("contexts", [])):
                neutral.append(row)
    if (not neutral or any(
            (row.get("state"), row.get("selector"), row.get("handler_pair"),
             row.get("class_callback_candidate")) != (0, 44, [61, 0], f"{CALLBACK:08X}")
            for row in neutral)):
        raise ValueError("static spawner shot needs its exact neutral B-shot row")
    if len(joints) <= ORIGIN_JOINT:
        raise ValueError("static spawner shot needs its record-zero body")
    lines = [
        "GFBORG-GAMEPLAY 1",
        "# Authored free shot, origin, look and damage; source row 23 requires payment.",
        "variant=normal", f"health={level[0]}",
        f"movement=grounded-v1|{AUTHORED_PACE//100}.{AUTHORED_PACE%100:02d}|13|15",
        "rig-prefix=visual/body.prefix", "pose-profile=visual/body.pose", "body-record=0",
        "body-motion=static-grounded",
        f"projectile=spawn|bullet|1|{ROW_SPEED:g}|0|0|0|{AUTHORED_RADIUS}|{ROW_LIFETIME}|"
        f"{AUTHORED_DAMAGE}|ignore-floor",
        f"origin=spawn|{ORIGIN_JOINT}|0|0|{ORIGIN_HEIGHT}|target-height",
        "look=spawn|28|255|170|90",
        "move=spawn-shot|b|10|grounded|28|none",
        "free-release=spawn-shot",
        "release=spawn-shot|12|none|0|spawn",
    ]
    return ("\n".join(lines) + "\n").encode("ascii"), whole_body_pose(joints), {
        "kind": "authored 80-byte spawner hitbox; exact key/speed, origin/look/damage authored",
        "retail_behavior_verified": False, "preview_clip": "none",
        "source_profile": {"config": CONFIG, "context_table": CONTEXT_TABLE,
                           "main_handler": MAIN_HANDLER, "callback": f"{CALLBACK:08X}",
                           "state": 0, "selector": 44, "handler_pair": [61, 0],
                           "row": {"key": ROW_KEY, "speed": ROW_SPEED, "lifetime": ROW_LIFETIME},
                           "state_table": "803A15B8", "aim": "800853EC",
                           "child": {"factory": "80084600", "site": "801F10FC", "type": 1,
                                     "update": "80084740", "state_table": "802DA018"},
                           "sound": {"cue": 6, "site": "80084CC8", "requires": "child shape bind"}},
        "source_debit": {"site": "801F10DC", "helper": "8006DBE0", "channel": 0, "cost": 1, "commit": True},
        "authored": {"damage": AUTHORED_DAMAGE, "radius": AUTHORED_RADIUS,
                     "origin_joint": ORIGIN_JOINT, "origin_height": ORIGIN_HEIGHT,
                     "stock": "free release; source channel-0 lifecycle absent",
                     "note": "chest origin, look and damage are authored; no child shape bind"},
    }
