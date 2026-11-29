"""Build authored Battle Test layouts around already-extracted, exact normal rules."""
import json
from hashlib import sha256

from tools.analyze import retail_ground_drop_binding as drop, retail_p125_air_point_policy as p125
from tools.analyze import retail_projectile_continuation as rifle, retail_sasuke_air_point_policy as points
from tools.analyze.retail_code_atlas import read_bounded
from tools.extract.demo_borgs import arena, collision_grid, model, write_new
from tools.extract.portable_stage_example import prepare_stage


RIFLES = {0x0600: "machine-red", 0x0608: "cyber-mars", 0x0616: "proto-red", 0x061C: "proto-mars"}
ANGELS = {0x0900: "angel-nurse", 0x0908: "angel-rescue", 0x090D: "nao"}
LEDGES = {
    **{m: (name, (100, 185), 140, drop.TEST_KEY, drop.LEDGE_SHA256 if m == rifle.MODEL else drop.P076_LEDGE_SHA256)
       for m, name in RIFLES.items()},
    **{m: (name, (45,), 40, drop.SHORT_TEST_KEY, drop.P125_LEDGE_SHA256) for m, name in ANGELS.items()},
    0x0102: ("gatling-gunner", (100,), 40, drop.TEST_KEY, drop.LEDGE_SHA256),
    0x000A: ("sasuke", (45,), 40, drop.SHORT_TEST_KEY, drop.SHORT_LEDGE_SHA256),
    0x0004: ("accel-ninja", (50,), 50, drop.SHORT_TEST_KEY, drop.SHORT_LEDGE_SHA256),
    0x0501: ("alien-worm", (70,), 70, drop.SHORT_TEST_KEY, drop.SHORT_LEDGE_SHA256),
}


def _layout(stage, borg, local_players, *, opponent="first", other="second"):
    return (
        "GFROSTER 1\n"
        "# Experimental Battle Test; native geometry and timing, not original gameplay.\n"
        f"locals={local_players}\nstage={stage}\nfighter=0|{borg}|normal|pilot\n"
        f"fighter=1|test:target|normal|{opponent}\nfighter=1|test:target|normal|{other}\n"
    )


def _status(proof, digest, has_rows, *, label):
    if proof is None and not has_rows:
        return "base"
    if (not isinstance(proof, dict) or proof.get("source_evidence_sha256") != digest
            or proof.get("retail_behavior_verified") is not False or not has_rows):
        raise ValueError(f"mismatched rules or extracted proof for {label}")
    return "opt"


def _object(parent, key):
    value = parent.get(key, {})
    if not isinstance(value, dict):
        raise ValueError(f"malformed recovery preset index: {key}")
    return value


def plan(bank, ids):
    """Read only installed profiles; never infer behavior from a family/model label."""
    presets = {}
    for number in sorted(RIFLES.keys() | ANGELS.keys() | LEDGES.keys()):
        borg = f"gg4e08:{number:04x}"
        if borg not in ids:
            continue
        package = bank/borg.replace(":", "-")
        if package.is_symlink() or not package.is_dir():
            raise ValueError(f"not an owned recovery package: {borg}")
        manifest = read_bounded(package/"borg.manifest", 16 << 10)
        rules = read_bounded(package/"gameplay.txt", 32 << 10)
        index = json.loads(read_bounded(package/"source-index.json", 2 << 20))
        if not isinstance(index, dict):
            raise ValueError(f"malformed recovery preset index: {borg}")
        member = index.get("member_sha256")
        if (not isinstance(member, str) or len(member) != 64 or any(c not in "0123456789abcdef" for c in member)
                or manifest.splitlines().count(f"id={borg}".encode("ascii")) != 1
                or rules.splitlines().count(b"variant=normal") != 1
                or index.get("id") != borg or index.get("variant") != 0
                or _object(index, "asset_sha256").get("gameplay.txt") != sha256(rules).hexdigest()):
            raise ValueError(f"recovery preset needs an unedited exact normal package: {borg}")
        lines = rules.splitlines()
        if lines.count(b"body-record=0") != 1:
            raise ValueError(f"recovery preset needs the normal body record: {borg}")
        shot = _object(index, "basic_shot_battle_test")
        if number in RIFLES:
            name = RIFLES[number]
            expected = [rifle.POLICY]
            if len(rifle.TEAM_CALLS[number]) == 2:
                expected.append(b"actor-contact=shot-second|continue-once-per-actor")
            scope = [row for row in lines if row.startswith((b"actor-contact=shot|", b"actor-contact=shot-second|"))]
            if scope and scope != expected:
                raise ValueError(f"unexpected rifle policy in {borg}")
            proof = shot.get("projectile_continuation_test")
            state = _status(proof,
                            rifle.EVIDENCE_SHA256 if number == rifle.MODEL else rifle.TEAM_SHA256,
                            scope == expected, label=borg)
            if state == "opt" and member != (
                    rifle.MEMBER_SHA256 if number == rifle.MODEL else proof.get("source_member_sha256")):
                raise ValueError(f"rifle proof belongs to a different normal member: {borg}")
            for tag, second in (("line", "second"), ("offset", "offset")):
                presets[f"{state}-{name}-rifle-{tag}"] = _layout(
                    "example:workshop", borg, 2, other=second)
        if number in ANGELS:
            scope = [row for row in lines if row.startswith((b"air-jump-points=", b"air-dash-point=", b"air-point-reset="))]
            if scope and scope != list(points.POINT_ROWS):
                raise ValueError(f"unexpected jump-point policy in {borg}")
            if lines.count(points.OLD) != int(not scope):
                raise ValueError(f"missing or conflicting air action budget in {borg}")
            state = _status(shot.get(p125.KEY), p125.EVIDENCE_SHA256, scope == list(points.POINT_ROWS), label=borg)
            if state == "opt" and shot[p125.KEY].get("normal_member_sha256") != member:
                raise ValueError(f"air-point proof belongs to a different normal member: {borg}")
            presets[f"{state}-{ANGELS[number]}-jump-points"] = _layout(
                "example:workshop", borg, 1, opponent="jump-first", other="jump-second")
        name, heights, limit, key, digest = LEDGES[number]
        scope = [row for row in lines if row.startswith(b"ground-drop-limit=")]
        if scope and scope != [f"ground-drop-limit={limit}".encode("ascii")]:
            raise ValueError(f"unexpected ground-drop policy in {borg}")
        if key == drop.TEST_KEY:
            attack = _object(index, "held_fire_battle_test") if number == 0x0102 else shot
            proof = attack.get(key)
        else:
            proof = index.get(key)
        state = _status(proof, digest, bool(scope), label=borg)
        if proof and proof.get("observed_step_limit") != limit:
            raise ValueError(f"ground-drop proof has the wrong limit: {borg}")
        for height in heights:
            presets[f"{state}-{name}-drop-{height}"] = _layout(f"example:drop-{height}", borg, 1)
    if not presets:
        raise ValueError("no exact normal recovery preset subjects in this roster")
    return presets


def _drop_stage(root, height):
    # A flat two-level authored floor. Visual box tops coincide with the
    # collision planes; there is no original stage art, slope or floor seam.
    def platform(z0, z1, y, tint):
        a, b, c, d = (-1999, y, z0), (-1999, y, z1), (1999, y, z0), (1999, y, z1)
        render = ((0, 0, 0), None, None, None,
                  [((0, y-105, (z0+z1)/2), (1999, 105, (z1-z0)/2))], tint)
        return ((a+b+c, (0, 1, 0, -y)), (c+b+d, (0, 1, 0, -y))), [render]

    top_floor, top_art = platform(-1999, 0, height, 0x507F9CFF)
    low_floor, low_art = platform(0, 1999, 0, 0x576448FF)
    # The package stage view presents records 0 and 2.
    art, _ = model([top_art, top_art, low_art], static_stage=True)
    geometry = arena(projectile_geometry=True)
    declaration = (
        f"GFSTAGE 1\nid=example:drop-{height}\nname=Authored {height}-Unit Step\narena-half=1800\n"
        "model=stage.hsd\nfloor=floor.stih\nprojectile-stage=bounds.gfsr\nsecondary=empty.stih\ntertiary=empty.stih\n"
        f"spawn=pilot|0|{height+10}|-115\nspawn=first|0|10|820\nspawn=second|130|10|1050\n"
    )
    write_new(root/"stages"/f"drop-{height}", {
        "stage.manifest": declaration, "stage.hsd": art, "floor.stih": collision_grid(top_floor+low_floor),
        "bounds.gfsr": geometry["projectile-stage.gfsr"], "empty.stih": geometry["tertiary.stih"],
    })


def install(root, presets):
    stages = {row.removeprefix("stage=") for text in presets.values() for row in text.splitlines() if row.startswith("stage=")}
    if "example:workshop" in stages:
        workshop = prepare_stage(root)
        with (workshop/"stage.manifest").open("a", encoding="ascii") as out:
            # Same authored range/spacing as the two-receiver native smoke.
            out.write("spawn=pilot|0|0|-950\nspawn=first|0|0|-260\n"
                      "spawn=second|0|0|-172\nspawn=offset|280|0|-172\n"
                      "spawn=jump-first|0|0|-690\nspawn=jump-second|360|0|-500\n")
    for stage in sorted(stages - {"example:workshop"}):
        _drop_stage(root, int(stage.removeprefix("example:drop-")))
    write_new(root/"recovery-presets", {name+".roster": value for name, value in presets.items()})
