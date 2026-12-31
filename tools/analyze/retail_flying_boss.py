"""Authored flying-boss field for six models.

`0e01`-`0e04` share the cruise handler `800633C8` (selector 27) and the
boost handler `80063644` (selector 28). The movement-operand schema labels
every read: meter cap `+0x004`, refill `+0x008`, refill delay `+0x006`,
cruise planar target `+0x02C`, cruise pitch term `+0x044`, boost planar
`+0x058`, planar change `+0x05C`, boost clock `+0x064` and vertical bases
`+0x068`/`+0x070`.

Only 0e01 scans four slots on B. The following field is a stand-in on all
six pilots, including 0e04 whose B callback returns immediately.
"""
from tools.analyze.retail_basic_shot_test import whole_body_pose

# model -> (button, neutral-row selector, callback)
ROUTES = {0x0E01: ("b", 44, 0x801D5964), 0x0E02: ("b", 44, 0x801D75A0),
          0x0E03: ("b", 44, 0x801D5ECC), 0x0E04: ("b", 44, 0x801D66CC),
          0x0E00: ("x", 45, 0x80189FA8), 0x0E05: ("x", 45, 0x80189FA8)}
MODELS = set(ROUTES)
CALLBACKS = {model: route[2] for model, route in ROUTES.items()}
# Recovered operands shared by all four; 0x02C differs per model.
EXPECTED = {"004": 10000, "006": 0, "008": 2000, "044": 2.0, "058": 40.0,
            "05C": 0.0, "064": 30.0, "068": 0.0, "070": 0.0}
CRUISE = {0x0E01: 10.0, 0x0E02: 10.0, 0x0E03: 0.0, 0x0E04: 10.0,
          0x0E00: 0.0, 0x0E05: 0.0}

AUTHORED_HEIGHT = 50
AUTHORED_COST = 1
AUTHORED_RADIUS = 240
AUTHORED_HEIGHT_BAND = 40
AUTHORED_TICKS = 30
AUTHORED_DAMAGE = 10
AUTHORED_INTERVAL = 6
STOCK_CAP = 1
MIN_WALK = 40  # native grounded-v1 floor, used when the recovered target is 0


def source_action(model):
    if model == 0x0E01:
        return dict(leaf="801D59B0", debit=None, child_allocator="8013212C", child_update="801322DC",
                    selection="first of four slots with bit zero set", keys=[22, 23, 24, 25],
                    sound=dict(site="8013229C", cue=7, requires="model match and successful allocation"))
    if model == 0x0E02:
        return dict(leaf="801D75DC", debit=dict(site="801D7614", channel=0, cost=1),
                    child_allocator="801DEB68", child_update="801DEC90", key=9,
                    sound=dict(site="801DEF60", cue=281, requires="child initialization, biased dispatch"))
    if model == 0x0E03:
        return dict(leaf="801D6034", debit=dict(site="801D6060", channel=0, cost=1),
                    child_allocator="801F3784", child_update="801F38B0",
                    sound=dict(site="801F3D94", cue=272, requires="later child phase, biased dispatch"))
    if model == 0x0E04:
        return dict(leaf="801D66CC", debit=None, behavior="immediate return")
    if model in (0x0E00, 0x0E05):
        return dict(leaf="8018A23C", debit=dict(site="8018A01C", channel=2, cost=1),
                    child_allocator="801F2BF8", child_update="801F2D40",
                    sound=dict(site="801F32B8", cue=272, requires="later child phase, biased dispatch"))
    raise ValueError("unknown flying boss")


def walk_for(model):
    """Native target from the shared pace normalisation, floored at 0.40."""
    return max(MIN_WALK, int(CRUISE[model] * 500 / 12 + 0.5))


def battle_test(model, joints, role_clips, operands, level, actions):
    if model not in MODELS or level[0] < 1 or level[0] > 10000 or len(joints) < 2:
        raise ValueError("flying boss field needs its exact model, health and body")
    if any(actions.get(k) for k in ("refused_bindings", "open_path_boundaries", "unresolved_stores")):
        raise ValueError("flying boss field needs its exact installer scope")
    if operands is None:
        raise ValueError("flying boss field needs the movement operands")
    binding = operands.get("class_installer_binding") or {}
    selected = binding.get("selected_record")
    if binding.get("status") != "one-static-slot-0-record" or type(selected) is not int \
            or not 0 <= selected < len(operands.get("records") or []):
        raise ValueError("flying boss field needs the bound slot-0 record")
    values = {key: (record.get("value") if record else None)
              for key, record in operands["records"][selected]["operands"].items()}
    if any(values.get(key) != want for key, want in EXPECTED.items()):
        raise ValueError("flying boss field needs its exact cruise and meter operands")
    if values.get("02C") != CRUISE[model]:
        raise ValueError("flying boss field needs its exact cruise planar target")
    button, selector, callback = ROUTES[model]
    group_name = "B-shot" if button == "b" else "X"
    state = 0 if button == "b" else 2
    neutral = []
    for profile in actions.get("profiles", []):
        for group in profile.get("groups", []):
            if group.get("group") != group_name:
                continue
            for row in group.get("rows", []):
                if (0, 0) in map(tuple, row.get("contexts", [])):
                    neutral.append(row)
    if (not neutral or any(
            (row.get("state"), row.get("selector"), row.get("handler_pair"),
             row.get("class_callback_candidate")) != (state, selector, [61, 0], f"{callback:08X}")
            for row in neutral)):
        raise ValueError("flying boss field needs its exact neutral row")
    walk = walk_for(model)
    lines = [
        "GFBORG-GAMEPLAY 1",
        "# Authored flying-boss field; exact cruise/meter operands, authored geometry and damage.",
        "variant=normal", f"health={level[0]}",
        f"movement=grounded-v1|{walk//100}.{walk%100:02d}|13|15",
        "rig-prefix=visual/body.prefix", "pose-profile=visual/body.pose", "body-record=0",
        "body-motion=static-cruise",
        f"cruise-boost={AUTHORED_HEIGHT}|{EXPECTED['004']}|{AUTHORED_COST}|"
        f"{EXPECTED['008']}|{EXPECTED['006']}|{int(EXPECTED['064'])}",
        f"field=wing-hit|3|sphere|{AUTHORED_RADIUS}|{AUTHORED_RADIUS}|{AUTHORED_RADIUS}|"
        f"{AUTHORED_TICKS}|0|{AUTHORED_HEIGHT_BAND}|190|90|220|120",
        "field-follow=wing-hit|source",
        f"field-core-damage=wing-hit|enemies|{AUTHORED_RADIUS}|{AUTHORED_DAMAGE}|{AUTHORED_INTERVAL}",
    ]
    if button == "x":
        # The X route pays the exact channel-2 cost 1 before it spawns.
        lines.insert(10, f"stock=wing-stock|{STOCK_CAP}|180")
        lines.append("field-debit=wing-hit|wing-stock|1")
    lines.append(f"move=wing-hit|{button}|10|airborne|28|none")
    return ("\n".join(lines) + "\n").encode("ascii"), whole_body_pose(joints), {
        "kind": "authored flying-boss field; exact cruise/meter operands, "
                "geometry and damage authored",
        "retail_behavior_verified": False, "preview_clip": "none",
        "source_profile": {"callback": f"{callback:08X}", "state": state, "selector": selector,
                           "button": button, "handler_pair": [61, 0],
                           "cruise_handler": "800633C8", "cruise_selector": 27,
                           "boost_handler": "80063644", "boost_selector": 28,
                           **source_action(model),
                           "operands": {key: EXPECTED[key] for key in sorted(EXPECTED)}
                           | {"02C": CRUISE[model]},
                           "walk": walk,
                           **({"walk_authored": True, "recovered_cruise": CRUISE[model]}
                              if CRUISE[model] == 0.0 else {})},
        "authored": {"field_radius": AUTHORED_RADIUS, "height_band": AUTHORED_HEIGHT_BAND,
                     "ticks": AUTHORED_TICKS, "damage": AUTHORED_DAMAGE,
                     "interval": AUTHORED_INTERVAL, "cruise_height": AUTHORED_HEIGHT,
                     "boost_cost_per_tick": AUTHORED_COST,
                     "stock": "one paid field, refill 180" if button == "x" else "free field",
                     "note": "the native field, contact, timing and boost cost are authored; no child lifecycle"},
    }
