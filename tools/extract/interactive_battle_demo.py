"""Assemble a private, fresh Battle Test install from an already extracted roster."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
import shlex

from tools.extract.demo_borgs import prepare as generate_sticks
from tools.analyze.retail_code_atlas import read_bounded
from tools.extract.portable_borg_preview import ART, CUSTOM_NAMES, prepare as generate_example
from tools.extract import battle_fly_presets, battle_recovery_presets


# Ordered ground-only rows from the qualified normal extraction. The complete
# gameplay file varies with opt-in attacks, CPU rules and sound bindings.
PRACTICE_GROUND_SHA256 = "02f7b7f43ed3a6d93ae24284e612c49d4a7b6a5db98b10135f4276b313dfe417"
LEGACY_GROUND_SHA256 = "18b7d5edf7acd31a645b8c53bb8be337e4a459e31f24c7afc79df43a56bc4be6"
GROUND_KEYS = (b"ground-walk=", b"walk-cycle=", b"walk-reselect=", b"walk-stop=", b"ground-drive=",
               b"walk-brake=", b"walk-brake-clip=", b"walk-stick=",
               b"ground-dash-timing=", b"dash-back=", b"dash-left=", b"dash-right=")


def practice_ground_rules(source, evidence, data):
    """Use the exact normal ground bindings with the authored practice moves."""
    rules = read_bounded(source/"gameplay.txt", 16 << 10)
    hashes = evidence["asset_sha256"]
    if sha256(rules).hexdigest() != hashes.get("gameplay.txt"):
        raise ValueError("practice movement gameplay differs from its index")
    visual = source/"visual"
    if source.is_symlink() or visual.is_symlink():
        raise ValueError("linked practice package")
    pins = ART["sasuke"][3]
    for i, suffix in ((0, "hsd"), (1, "prefix"), (3, "motions")):
        name = "visual/body."+suffix
        if hashes.get(name) != pins[i] or sha256(read_bounded(source/name, 1 << 20)).hexdigest() != pins[i]:
            raise ValueError(f"practice movement requires the exact normal {suffix}")
    lines = rules.splitlines()
    if not any(line.startswith(b"ground-walk=") for line in lines):
        return data
    def values(rows, key):
        return [line for line in rows if line.startswith(key)]
    target = data.splitlines()
    if (evidence.get("id") != "gg4e08:000a" or evidence.get("variant") != 0 or
            evidence.get("member") != 495 or evidence.get("selectable_variants") != ["normal"] or
            any(values(rows, b"variant=") != [b"variant=normal"] for rows in (lines, target)) or
            values(lines, b"body-record=") != [b"body-record=0"] or
            values(target, b"body-record=") or values(target, GROUND_KEYS)):
        raise ValueError("practice movement requires unambiguous normal profiles")
    for key in (b"idle=", b"walk=", b"dash="):
        bound = values(lines, key)
        if len(bound) != 1 or bound != values(target, key):
            raise ValueError("practice movement clip mismatch")
    # Practice owns its own pose profile, airborne rules, FX, stock and moves.
    ground = b"".join(line+b"\n" for line in values(lines, GROUND_KEYS))
    if sha256(ground).hexdigest() not in (PRACTICE_GROUND_SHA256, LEGACY_GROUND_SHA256):
        raise ValueError("unqualified practice ground bindings")
    if "ninja_throw" in evidence.get("basic_shot_battle_test", {}):
        from tools.analyze.retail_ninja_presentation import held_bomb_rows, throw_rows
        bomb = evidence["basic_shot_battle_test"].get("ninja_bomb_test", {})
        expected = throw_rows() + (held_bomb_rows() if "held_bomb" in bomb else b"")
        pose = "visual/body.pose"
        if (hashes.get(pose) != pins[2] or sha256(read_bounded(source/pose, 4096)).hexdigest() != pins[2] or
                values(lines, (b"part-", b"pose-start=", b"pose-walk-aim=",
                               b"projectile-spin-record=")) != expected.splitlines()):
            raise ValueError("unqualified practice throw bindings")
        replace = [b"look=shuriken|64|122|218|255", b"projectile-animation=shuriken|0.36|0|0",
                   b"pose-start=shuriken-test|7"]
        if (any(target.count(row) != 1 for row in replace+[b"move=shuriken-test|b|20|grounded|24|3:0"]) or
                values(target, (b"part-", b"pose-walk-aim=", b"projectile-spin-record="))):
            raise ValueError("practice throw presentation conflict")
        data = b"".join(row+b"\n" for row in target if row not in replace)
        data += throw_rows("shuriken-test", "shuriken", 24)
        material = values(lines, b"projectile-team-material=")
        flight = evidence["basic_shot_battle_test"].get("star_flight", {})
        if material or "viewer_material" in flight:
            if (material != [b"projectile-team-material=shot|0|1"] or flight.get("viewer_material") != [0, 1] or
                    flight.get("record") != 15 or values(target, b"projectile-team-material=")):
                raise ValueError("unqualified practice star palette")
            data += b"projectile-team-material=shuriken|0|1\n"
        if "star_flight" in evidence["basic_shot_battle_test"]:
            source_rows = [b"projectile=shot|shuriken|1|40|0|0|0|12|599|8|stop-on-stage",
                           b"origin=shot|7|-50|0|20|target-height", b"release=basic-shot|9|shot-stock|1|shot",
                           b"throw-aim=basic-shot|-x|85|4864|30"]
            if "retained_target" in flight:
                source_rows[-1] += b"|retain"
            star = b"projectile=shuriken|shuriken|1|42|0|0|0|8|120|9|ignore-floor"
            release = b"release=shuriken-test|3|shuriken-stock|1|shuriken"
            if (any(lines.count(row) != 1 for row in source_rows) or
                    any(target.count(row) != 1 for row in (star, release, b"origin=shuriken|7|-50|0|20|target-height")) or
                    values(target, b"throw-aim=")):
                raise ValueError("unqualified practice star flight")
            data = data.replace(star, b"projectile=shuriken|shuriken|1|40|0|0|0|8|599|9|stop-on-stage")
            data = data.replace(release, b"release=shuriken-test|9|shuriken-stock|1|shuriken")
            data += b"throw-aim=shuriken-test|-x|85|4864|30\n"
    ranges = values(lines, b"target-ranges=")
    if len(ranges)>1 or values(data.splitlines(), b"target-ranges="):
        raise ValueError("ambiguous practice target ranges")
    return data+ground+b"".join(row+b"\n" for row in ranges)


def source_movement_rules(source, id, data, *, generated=False):
    """Bind exact indexed clips and a published native pace, never borrowed art."""
    index=source/"source-index.json"
    if source.is_symlink() or index.is_symlink() or not index.is_file():
        raise ValueError(f"missing exact pace index for {id}")
    evidence=json.loads(read_bounded(index, 2 << 20))
    if not isinstance(evidence,dict) or not isinstance(evidence.get("asset_sha256"),dict):
        raise ValueError(f"invalid pace index for {id}")
    pace=evidence.get("lab_ground_pace")
    if evidence.get("id")!=id or not generated and evidence["asset_sha256"].get("gameplay.txt")!=sha256(data).hexdigest():
        raise ValueError(f"pace index does not match {id}")
    if b"\ncruise-boost=" in data or b"\nbody-motion=" in data:
        return data
    if generated:
        data=practice_ground_rules(source,evidence,data)
    if pace:
        speed=pace["native_units_per_tick_x100"]
        if (pace["native_policy"]!="source-relative-ground-v1" or pace["operand"]!="02C" or
                type(speed) is not int or not 40<=speed<=1600):
            raise ValueError(f"unqualified ground pace for {id}")
        data,n=re.subn(rb"(?m)^movement=grounded-v1\|[^|\n]+\|",
                      f"movement=grounded-v1|{speed//100}.{speed%100:02d}|".encode("ascii"),data)
        if n!=1:
            raise ValueError(f"ambiguous ground pace for {id}")
    slots={(g,c):at for g,c,at in evidence["raw_animation_slots"]}
    timing={t["archive_offset"]:t for t in evidence["local_clip_timing"]}
    roles={name:(g,c) for name,g,c in evidence["role_preview_clips"]}
    def qualified(role,start=0):
        pair=roles.get(role)
        meta=timing.get(slots.get(pair))
        return pair if (meta and meta["aobj_timing"]=="indexed" and not meta.get("strict_metadata_refusals") and
                        meta.get("animated_joint_count") and min(meta.get("authored_end_frames") or [0])>=start) else None
    # Role previews only fill gaps. A converted clip already has an owner.
    bound={line.partition(b"=")[0] for line in data.splitlines()}
    additions=[]
    for key,role in (("takeoff-clip","ground-takeoff"),("landing-clip","landing")):
        if key.encode() in bound or (key=="takeoff-clip" and bound & {b"ground-jump-clips",b"metered-lift-clips"}):
            continue
        if pair:=qualified(role):
            additions.append(f"{key}={pair[0]}:{pair[1]}")
    if b"\ndash=" in data and b"\ndash-policy=disabled\n" not in data:
        for key,role in (("dash-back","ground-dash-backward"),("dash-left","ground-dash-left"),("dash-right","ground-dash-right")):
            if key.encode() in bound:
                continue
            if pair:=qualified(role):
                additions.append(f"{key}={pair[0]}:{pair[1]}")
        if b"air-dash" not in bound:
            starts=evidence.get("lab_air_dash_starts")
            start=starts[1] if starts else 0
            pair=qualified("air-dash-active",start)
            additions.append(f"air-dash={pair[0]}:{pair[1]}|{start}" if pair else "air-dash=none")
    return data+("".join(row+"\n" for row in additions)).encode("ascii")


def projectile_stage_inputs(stage, ground, files):
    """Check the three ST42 grids before creating a launcher that needs them."""
    if (stage/"projectile-stage.gfsr").exists():
        return  # Authored stages carry their own grids; the host validates them.
    if not any(line.startswith(b"bomb-attraction=") or
               (line.startswith(b"projectile=") and line.endswith((b"|stop-on-stage", b"|clip-on-stage")))
               for source, relative, _, _ in files if relative.name == "gameplay.txt"
               for line in read_bounded(source, 16 << 10).splitlines()):
        return
    if ground is None:
        raise ValueError("stage projectiles need --source-ground-assets or --practice with the ST42 grids")
    from tools.analyze.retail_st42_wall import GRIDS
    paths = (stage/"floor.stih", ground/"secondary.stih", ground/"tertiary.stih")
    for path, (size, digest, _) in zip(paths, GRIDS, strict=True):
        if sha256(read_bounded(path, size)).hexdigest() != digest:
            raise ValueError(f"mismatched ST42 grid: {path.name}")


def prepare(roster, executable, stage, output, *, practice=None, source_ground_assets=None,
            movement_sfx=None, recovery_presets=False, fly_test=False):
    roster, executable, stage = (Path(p).resolve(strict=True) for p in (roster,executable,stage))
    output = Path(output)
    repo = Path(__file__).resolve().parents[2]
    if output.resolve().is_relative_to(repo) and not output.resolve().is_relative_to(repo/"local"):
        raise ValueError("in-repository demo output must stay under local/")
    if output.exists() or output.is_symlink():
        raise FileExistsError("refusing to overwrite a demo install")
    if not executable.is_file() or not stage.is_dir():
        raise ValueError("provide the native executable and prepared Battle Test stage")
    bank = roster/"borgs"
    receipt=bank/"roster-extraction.json"
    if bank.is_symlink() or receipt.is_symlink() or not receipt.is_file():
        raise ValueError("expected an owned roster directory and ledger")
    with receipt.open("rb") as inp:
        raw = inp.read((1<<20)+1)
    if len(raw)>1<<20:
        raise ValueError("roster ledger size")
    ledger = json.loads(raw)
    if not isinstance(ledger,dict):
        raise ValueError("expected a roster ledger object")
    shots = ledger.get("authored_basic_shot_test_ids",[])
    melee = ledger.get("authored_basic_melee_test_ids",[])
    short_range = ledger.get("authored_short_range_test_ids",[])
    held = ledger.get("authored_held_fire_test_ids",[])
    if ledger.get("revision")!="GG4E08" or not all(isinstance(group,list) for group in (shots,melee,short_range,held)):
        raise ValueError("expected a qualified local roster ledger")
    ids = shots+melee+held
    remote = ledger.get("remote_bomber_placement_test")
    if remote is not None:
        if (not isinstance(remote, dict) or remote.get("borg") != "gg4e08:0107" or
                remote.get("variant") != "normal" or not isinstance(remote.get("native_policy"), dict)):
            raise ValueError("unexpected Remote placement identity")
        policy = remote["native_policy"]
        if policy.get("terminal_area") is True:
            if policy.get("x") is not True or "x_close_only" in policy:
                raise ValueError("inconsistent Remote placement command")
            ids.append(remote["borg"])
    if (not 1<=len(ids)<=206 or any(not isinstance(id,str) or not re.fullmatch(r"gg4e08:[0-9a-f]{4}",id) for id in ids) or
            len(set(ids))!=len(ids)):
        raise ValueError("playable roster ID extent or identity")
    files = []
    total = 0
    if practice is not None:
        practice=Path(practice).resolve(strict=True)
        if source_ground_assets is not None:
            raise ValueError("--practice already supplies --source-ground-assets")
        if not {"gg4e08:0615","gg4e08:000a"}<=set(ids):
            raise ValueError("mechanics demo needs the G-Red and Sasuke slots")
    ground = practice if source_ground_assets is None else Path(source_ground_assets).resolve(strict=True)
    overrides={"gg4e08:0615","gg4e08:000a"} if practice is not None else set()
    presets = battle_recovery_presets.plan(bank, set(ids)-overrides) if recovery_presets else {}
    if fly_test and not recovery_presets:
        raise ValueError("--fly-test requires --recovery-presets")
    flight, flight_presets = battle_fly_presets.plan(bank, set(ids)-overrides) if fly_test else ({}, {})
    presets.update(flight_presets)
    for id in sorted(ids):
        if id in overrides:
            continue
        source = bank/id.replace(":","-")
        if not source.is_dir() or source.is_symlink():
            raise ValueError(f"not an owned package directory: {id}")
        for path in sorted(source.rglob("*")):
            if path.is_symlink() or not (path.is_dir() or path.is_file()):
                raise ValueError(f"{id}: linked or unsupported path")
            if path.is_file():
                size = path.stat().st_size
                total += size
                if size>32<<20 or total>1<<30 or len(files)>=20000:
                    raise ValueError("demo copy byte or file budget")
                files.append((path,Path("borgs")/path.relative_to(bank),size,id))
        if not (source/"gameplay.txt").is_file() or not (source/"borg.manifest").is_file():
            raise ValueError(f"{id}: missing playable package files")
    projectile_stage_inputs(stage, ground, files)
    hud = bank/"battle-hud"
    if hud.is_symlink():
        raise ValueError("linked battle HUD")
    if hud.exists():
        expected = {"single": "971ff27697ce48c1edb3f93bca7fcb42d197d2359b4b6adcdf9781b9a7174333",
                    "split": "9a50fe58fab2e5075c47b9e823ff1c7b1c2d85a42efa035f66a865dbbd088d5d"}
        if (hud/"badges.gfh").exists() or (hud/"badges.gfh").is_symlink():
            expected["badges"] = "55ea99d5f9f8293fe07bc6f06d5986a1e667b3d9a48ea852fa7d0d9bc9f4c595"
        if (hud/"arrows.gfh").exists() or (hud/"arrows.gfh").is_symlink():
            expected["arrows"] = "0507db1836ab09ec350632cb1d9270d66eeb72bc01c34d7ae9ae071181164957"
        if (hud/"incoming.gfh").exists() or (hud/"incoming.gfh").is_symlink():
            expected["incoming"] = "800608b8727bb4a833c273a25ac369e60dc6a8b23b65dbf4e7f0896150c8b099"
        if (hud/"incoming-split.gfh").exists() or (hud/"incoming-split.gfh").is_symlink():
            expected["incoming-split"] = "208f1c8866dec29428418657e44366b212087ef0a7c6fb5d5483d04b97c37143"
        for name, digest in expected.items():
            path = hud/(name+".gfh")
            if path.is_symlink() or not path.is_file():
                raise ValueError("missing or linked cockpit bank")
            data = read_bounded(path, (1 << 20)+24)
            actual = sha256(data).hexdigest()
            if name == "incoming" and actual == "2b76ee206e9c91e79aba633d715858aa955d5cebb0790e51acb5c0e75c2101ed":
                expected[name] = actual  # keep the same verified v1 input through the copy
            elif actual != digest:
                raise ValueError("unexpected cockpit bank")
            files.append((path, path.relative_to(bank), len(data), None))
    generate_sticks(output)
    generate_example("target",stage,output/"borgs/training-target")
    if practice is not None:
        generate_example("g-red",stage,output/"borgs/gg4e08-0615",practice=practice,battle_test=True,movement_sfx=movement_sfx)
        source_sasuke=bank/"gg4e08-000a"
        generate_example("sasuke",stage,output/"borgs/gg4e08-000a",battle_test=True,movement_sfx=movement_sfx,
                         gameplay_transform=lambda data:source_movement_rules(source_sasuke,"gg4e08:000a",data,generated=True))
        for name in sorted(CUSTOM_NAMES.keys()-{"target"}):
            generate_example(name,stage,output/"borgs"/name)
    generated_fly = {}
    for source,relative,size,id in files:
        dest = output/relative
        dest.parent.mkdir(parents=True,exist_ok=True)
        with source.open("rb") as inp:
            data = inp.read(size+1)
        if len(data)!=size:
            raise ValueError(f"package changed while copying: {relative}")
        if relative.parent==Path("battle-hud") and sha256(data).hexdigest()!=expected[relative.stem]:
            raise ValueError("cockpit bank changed while copying")
        if relative.name=="gameplay.txt":
            if id in flight and sha256(data).hexdigest()!=flight[id][0]:
                raise ValueError(f"Fly gameplay changed while copying: {id}")
            if practice is not None:
                data=source_movement_rules(source.parent,id,data)
            if id in flight:
                data+=flight[id][2]
                generated_fly[id]=data
        if relative.name=="source-index.json" and id in flight:
            data=battle_fly_presets.annotate(data,flight[id][1],generated_fly[id],flight[id][2])
        with dest.open("xb") as out:
            out.write(data)
    default = "gg4e08:0615" if "gg4e08:0615" in ids else sorted(ids)[0]
    starter = '#!/bin/sh\nset -eu\ncd -- "$(dirname -- "$0")"\n'
    command = (f'exec {shlex.quote(str(executable))} --battle-borg "$borg" --against-borg test:target '
               f'--battle-mvp-assets {shlex.quote(str(stage))}')
    if ground is not None:
        command+=f' --source-ground-assets {shlex.quote(str(ground))}'
    with (output/"play.sh").open("x") as f:
        f.write(starter+f'borg=${{GF_DEMO_BORG:-{default}}}\n'+command+' --battle-picker "$@"\n')
    with (output/"show-attacks.sh").open("x") as f:
        f.write(starter+f'borg=${{1:-{default}}}\nif [ "$#" -gt 0 ]; then shift; fi\n'
                'case "$borg" in\n'
                +("  "+"|".join(melee+short_range)+') set -- --package-battle-distance 90 "$@" ;;\n'
                   if (melee or short_range) else "")
                +'esac\n'+command+' --demo-package-battle --trace-package-battle "$@"\n')
    for file in ("play.sh","show-attacks.sh"):
        (output/file).chmod(0o755)
    if (practice is None and ground is not None and {"gg4e08:0000","gg4e08:000a"}<=set(ids)
            and all(b"\nneutral-chain-preview=" in read_bounded(output/"borgs"/name/"gameplay.txt", 16 << 10)
                    for name in ("gg4e08-0000", "gg4e08-000a"))):
        duel = ('case "${1:-}" in\n'
                '  sasuke) shift; borg=gg4e08:000a; rival=gg4e08:0000 ;;\n'
                '  *) borg=gg4e08:0000; rival=gg4e08:000a ;;\n'
                'esac\n'+command.replace("--against-borg test:target", '--against-borg "$rival"')+
                ' --package-battle-distance 160 ')
        preview = output/"play-chain.sh"
        with preview.open("x") as f:
            f.write(starter+'echo "Neutral B preview: melee contacts do not change HP." >&2\n'+duel+'"$@"\n')
        preview.chmod(0o755)
        if all(b"\nneutral-response=" in read_bounded(output/"borgs"/name/"gameplay.txt", 16 << 10)
               for name in ("gg4e08-0000", "gg4e08-000a")):
            response = output/"play-response.sh"
            with response.open("x") as f:
                f.write(starter+duel+'--neutral-response-duel "$@"\n')
            response.chmod(0o755)
    if presets:
        battle_recovery_presets.install(output, presets)
        script = output/"play-recovery.sh"
        native = shlex.quote(str(executable))
        with script.open("x") as f:
            f.write(starter+'case "${1:-}" in\n'
                    '  --list) shift; exec '+native+' --list-battle-rosters recovery-presets "$@" ;;\n'
                    '  */*) echo "Choose a .roster filename, not a path" >&2; exit 2 ;;\n'
                    '  *.roster) preset=$1; shift; exec '+native+' --battle-roster "recovery-presets/$preset" "$@" ;;\n'
                    'esac\nexec '+native+' --browse-battle-rosters recovery-presets "$@"\n')
        script.chmod(0o755)
    return len(ids)+2+(len(CUSTOM_NAMES)-1 if practice is not None else 0)


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("roster","executable","stage","output"):
        parser.add_argument(name,type=Path)
    parser.add_argument("--practice",type=Path,help="add checked G-Red/Sasuke mobility profiles and authored mechanics examples")
    parser.add_argument("--source-ground-assets",type=Path,help="ST42 projectile grids without practice profile overrides")
    parser.add_argument("--movement-sfx",type=Path,help="optional qualified flight/jump/landing PCM for G-Red and Sasuke")
    parser.add_argument("--recovery-presets",action="store_true",
                        help="add labelled authored rifle, jump-point, and drop trials for the installed rules")
    parser.add_argument("--fly-test",action="store_true",
                        help="opt exact normal Wings/Valkyries into a metered X Fly mobility test with authored motion")
    args = parser.parse_args()
    try:
        if args.movement_sfx is not None and args.practice is None:
            raise ValueError("--movement-sfx requires --practice")
        count = prepare(args.roster,args.executable,args.stage,args.output,practice=args.practice,source_ground_assets=args.source_ground_assets,
                        movement_sfx=args.movement_sfx,recovery_presets=args.recovery_presets,fly_test=args.fly_test)
    except (OSError,ValueError) as error:
        parser.exit(2,f"interactive Battle Test: {error}\n")
    print(f"{count} selectable combatants. Start with {args.output/'play.sh'}")
    if args.recovery_presets:
        print(f"Experimental presets: {args.output/'play-recovery.sh'}")
