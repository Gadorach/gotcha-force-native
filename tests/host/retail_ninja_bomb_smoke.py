"""Verify seven Workshop shuriken routes and the two opt-in X bombs."""
from argparse import ArgumentParser
import json
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.analyze.retail_ninja_bomb_test import EVIDENCE, PILOTS, gameplay_rows
from tools.analyze.retail_ninja_presentation import held_bomb_rows
from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage

SPLIT_BANK = b"area-visual-split-bank=visual/impact-split.hsd\n"


def verify_profiles(baseline, opt_in):
    before = {p.parent.name for p in baseline.glob("gg4e08-*/source-index.json")}
    after = {p.parent.name for p in opt_in.glob("gg4e08-*/source-index.json")}
    changed, expected = set(), {f"gg4e08-{model:04x}" for model in PILOTS}
    assert len(before) == 206 and before == after, (len(before), len(after))
    for name in sorted(before):
        old, new = baseline/name, opt_in/name
        b, a = old/"gameplay.txt", new/"gameplay.txt"
        assert b.is_file() == a.is_file(), name
        if not a.is_file() or b.read_bytes() == a.read_bytes():
            continue
        changed.add(name)
        assert name in expected, name
        model = int(name[-4:], 16)
        addition = ("\n".join(gameplay_rows(model))+"\n").encode("ascii")
        addition = addition.replace(b"look=ninja-bomb|18|232|146|43\n", b"projectile-yaw-record=ninja-bomb|14|200|6144\n")
        addition += b"pose-both=ninja-bomb|6\n"
        addition += b"impact-record-bank=visual/impact.hsd\n"
        layers = [row for row in a.read_bytes().splitlines() if row.startswith(b"area-visual-key=")]
        assert len(layers) == 20 and layers[14:] == [
            b"area-visual-key=ninja-bomb|22|material-zero|16|1.25|1.25|1.25|1",
            b"area-visual-key=ninja-bomb|18|static|0|1|1|1|1",
            b"area-visual-key=ninja-bomb|18|static|1|2|1|2|1",
            b"area-visual-key=ninja-bomb|18|static|10|2.5|1|2.5|0",
            b"area-visual-key=ninja-bomb|23|static|17|1.25|1.25|1.25|1",
            b"area-visual-key=ninja-bomb|23|static|47|1.5625|1.5625|1.5625|0"]
        addition += b"\n".join(layers)+b"\n"
        # Both installations share the qualified throw and hand bindings.
        original = b.read_bytes()
        at = original.index(b"\npart-record=hand-a|7|1\n")+1
        current = a.read_bytes()
        if b"impact-area=ninja-bomb|impact|3.1|31|387.5|16|20\n" in current:
            addition=addition.replace(b"impact-area-scaled=ninja-bomb|impact|310|0.01|0.1|1.25|16|20\n",
                                      b"impact-area=ninja-bomb|impact|3.1|31|387.5|16|20\n")
        data = json.loads((new/"source-index.json").read_bytes())
        if "ground_pulses" in data["basic_shot_battle_test"]:
            pulses = b"""ground-pulse=167.759995|1
ground-pulse-key=dash|31|0|1|1
ground-pulse-key=dash|31|10|1.25|1
ground-pulse-key=tail|32|0|1|1
ground-pulse-key=tail|32|15|1.25|0
ground-pulse-key=landing|5|0|1|1
ground-pulse-key=landing|5|5|1.25|1
ground-pulse-key=landing|5|25|1.5|0
"""
            if "trail" in data["basic_shot_battle_test"]["ground_pulses"]:
                pulses += b"""ground-pulse-trail=melee|8|100|50
ground-pulse-key=trail|69|0|1|1|1|1
ground-pulse-key=trail|69|20|1.25|2.5|1.25|0
"""
            assert current.count(SPLIT_BANK+pulses) == 1
            current = current.replace(pulses, b"")
        if SPLIT_BANK in current:
            assert current.count(SPLIT_BANK) == 1
            assert (new/"visual/impact-split.hsd").read_bytes() == (opt_in/"effects/common-split.hsd").read_bytes()
            current = current.replace(SPLIT_BANK, b"")
        assert current.count(held_bomb_rows()) == 1
        assert current.replace(held_bomb_rows(), b"") == original[:at]+addition+original[at:], name
        proof = data["basic_shot_battle_test"]["ninja_bomb_test"]
        assert data["selectable_variants"] == ["normal"] and not proof["retail_behavior_verified"], name
        assert proof["source_factory_key"] == PILOTS[int(name[-4:], 16)][4], name
        assert (proof["projectile_record"], proof["scale_percent"], proof["spin_y"]) == (14, 200, 6144)
        assert proof["held_bomb"] == {"record": 14, "joint": 11, "local": [20, -20, 0],
                                     "window": [10, 21], "requires_positive_stock": True}
        assert proof["source_evidence"] == {f"docs/api-map/gg4e08-bomb-{key}.json": digest
                                            for key, digest in EVIDENCE.items()}, name
        old_assets = json.loads((old/"source-index.json").read_bytes())["asset_sha256"]
        assert (new/"visual/impact.hsd").read_bytes() == (opt_in/"effects/common-single.hsd").read_bytes()
        ignored = {"gameplay.txt", "catalog.txt", "visual/impact.hsd"}
        if "split_archive" in proof["area_visual"]:
            assert proof["area_visual"]["split_archive"] == "common-split" and SPLIT_BANK in a.read_bytes()
            ignored.add("visual/impact-split.hsd")
        assert {k: v for k, v in old_assets.items() if k not in ignored} == {
            k: v for k, v in data["asset_sha256"].items() if k not in ignored}, name
    assert changed == expected, changed


def play(native, package, model, wall, opengl, *, split=False, single_bank=False, audio=False, legacy_jump=False):
    with TemporaryDirectory(prefix="gf-ninja-bomb-smoke-") as temp:
        root = Path(temp)/"content"
        prepare(root)
        workshop = prepare_stage(root)
        with (workshop/"stage.manifest").open("a", encoding="ascii") as stream:
            # Declared native placements, never restored original coordinates.
            stream.write(f"spawn=thrower|0|0|{-360 if wall else -800}\n"
                         f"spawn=receiver|0|0|{700 if wall else -380}\n"
                         "spawn=standby|1000|0|-1200\n")
        copytree(package, root/"borgs/ninja")
        if legacy_jump:
            # Isolate the changed release height on a disposable copy.
            profile = root/"borgs/ninja/gameplay.txt"
            lines = profile.read_bytes().splitlines(True)
            filtered = [r for r in lines if not r.startswith((b"ground-jump=", b"ground-jump-clips="))]
            assert model == 0 and len(lines)-len(filtered) == 2
            profile.write_bytes(b"".join(filtered))
        if single_bank:
            profile = root/"borgs/ninja/gameplay.txt"
            profile.write_bytes(profile.read_bytes().replace(SPLIT_BANK, b""))
            (root/"borgs/ninja/visual/impact-split.hsd").unlink()
        (root/"borgs/flight-stick/gameplay.txt").write_text(
            "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=500\n"
            "rig-prefix=body.prefix\npose-profile=body.pose\nidle=0:0\nmovement=stationary-v1\n",
            encoding="ascii")
        roster = root/"ninja.roster"
        roster.write_text("GFROSTER 1\nlocals=2\nstage=example:workshop\n"
                          f"fighter=0|gg4e08:{model:04x}|normal|thrower\n"
                          "fighter=1|example:flight-stick|normal|receiver\n"
                          "fighter=0|example:flight-stick|normal|standby\n", encoding="ascii")
        argv = [native, "--battle-roster", roster, "--demo-package-battle", "--trace-package-battle",
                "--frames", "83"]
        if not audio:
            argv.append("--no-audio")
        if not opengl:
            argv.append("--headless")
        elif not audio:
            argv.append("--benchmark-battle")
        if split:
            argv.append("--split-battle")
        result = run(argv, cwd=root, capture_output=True, text=True, timeout=50)
        log = result.stderr+result.stdout
        assert result.returncode == 0, log[-5000:]
        if audio:
            assert re.search(r"borg-motion-audio: starts=2 blocks=[1-9]\d* nonzero=1",log)
            assert re.search(r"borg-impact-audio: starts=1 blocks=[1-9]\d* nonzero=1",log)
            assert "event=impact-sound frame=0 object=3 recipient=255 value=1 source=2" in log
            if b"launch-sound=shot|" in (package/"gameplay.txt").read_bytes():
                assert re.search(r"borg-launch-audio: starts=1 blocks=[1-9]\d* nonzero=1",log)
        events = re.findall(r"round=0 tick=(\d+) actor=0 move=(basic-shot|ninja-bomb) event=([\w-]+)"
                            r" frame=(\d+) object=(\d+) recipient=(\d+) value=(\d+)", log)
        return [
            (move, kind, int(tick), int(frame), int(obj), int(target), int(value))
            for tick, move, kind, frame, obj, target, value in events
        ]


def compare_audio(native, baseline, opt_in, opengl):
    """Compare a full previous picker with the action-sound conversion."""
    for model in (0,2,3,8,10,11,12):
        name=f"gg4e08-{model:04x}"
        launch_audio=b"launch-sound=shot|" in (opt_in/name/"gameplay.txt").read_bytes()
        for wall in (False,True):
            for split in ((False,True) if opengl else (False,)):
                old=play(native,baseline/name,model,wall,opengl,split=split)
                new=play(native,opt_in/name,model,wall,opengl,split=split)
                if launch_audio:
                    launch,=[r for r in new if r[1]=="launch-sound"]
                    socket,=[r for r in new if r[:2]==("basic-shot","socket-launch")]
                    assert launch[0]=="basic-shot" and launch[2:5]==socket[2:5]
                    assert launch[2]==(16 if model in PILOTS else 13)
                added={"motion-sound","impact-sound"} if model in PILOTS else set()
                if launch_audio and not any(r[1]=="launch-sound" for r in old):
                    added.add("launch-sound")
                comparison = new
                if (model == 0 and b"ground-jump=" in (opt_in/name/"gameplay.txt").read_bytes() and
                        b"ground-jump=" not in (baseline/name/"gameplay.txt").read_bytes()):
                    comparison = play(native,opt_in/name,model,wall,opengl,split=split,legacy_jump=True)
                    # The demo jumps on 57 before the socket release on 64.
                    # Only the bomb's terminal ticks can change. Keep the
                    # independent split camera/input fixture as its own control.
                    contact = 70 if wall else (71 if split else 72)
                    delta = ((70 if split else 71) if wall else 73) - contact
                    assert [r[2] for r in comparison if r[1]=="impact-sound"] == [contact]
                    terminal = {"hit","stage-impact","retire","impact-hazard-placed","impact-sound"}
                    assert new == [(*r[:2],r[2]+delta,*r[3:]) if r[0]=="ninja-bomb" and r[1] in terminal
                                   else r for r in comparison]
                assert old and old==[r for r in comparison if r[1] not in added]
                if model not in PILOTS:
                    continue
                assert new==play(native,opt_in/name,model,wall,opengl,split=split,audio=True)
                assert [(r[2],r[3],r[6]) for r in new if r[1]=="motion-sound"]==[(70,22,9),(83,35,103)]
                bound,=[r for r in new if r[1]=="impact-hazard-placed"]
                blast,=[r for r in new if r[1]=="impact-sound"]
                assert bound[2]==blast[2] and bound[4]==blast[4]==3
                assert any(r[0]=="ninja-bomb" and r[1]==("stage-impact" if wall else "hit") and r[4]==2 for r in new)
    print("Seven shuriken routes unchanged; both X sounds and bound child cues passed")


def smoke(native, baseline, opt_in, opengl=False):
    native = native.resolve(strict=True)
    verify_profiles(baseline, opt_in)
    for model in (0, 2, 3, 8, 10, 11, 12):
        name = f"gg4e08-{model:04x}"
        for wall in (False, True):
            old = play(native, baseline/name, model, wall, opengl)
            assert old and all(e[0] == "basic-shot" for e in old), old
            launch, = [e for e in old if e[1] == "socket-launch"]
            cue = 9 if model in PILOTS else 6
            assert launch[2:4] == (7+cue, cue) and launch[6] == (11 if model in (2, 11) else 7), old
            contact, retire = [e for e in old if e[1] in ("hit", "stage-impact", "retire")]
            assert launch[4] == contact[4] == retire[4] and launch[2] < contact[2] == retire[2], old
            assert retire[1] == "retire" and retire[6] == (8 if wall else 1), old
            assert (contact[1], *contact[5:]) == (("stage-impact", 255, 2) if wall else ("hit", 1, 7)), old
            if model not in PILOTS:
                continue
            events = play(native, opt_in/name, model, wall, opengl)
            if opengl and SPLIT_BANK in (opt_in/name/"gameplay.txt").read_bytes():
                # Camera-relative movement changes the launch position between
                # layouts. Vary only the bank declaration within each layout.
                assert play(native, opt_in/name, model, wall, True, single_bank=True) == events, (model, wall)
                split = play(native, opt_in/name, model, wall, True, split=True)
                assert any(e[:2] == ("ninja-bomb", "impact-hazard-placed") for e in split), split
                assert play(native, opt_in/name, model, wall, True, split=True, single_bank=True) == split, (model, wall)
            assert old == [e for e in events if e[0] == "basic-shot"], events
            bomb = [e[1:] for e in events if e[0] == "ninja-bomb"]
            one = lambda kind: [e for e in bomb if e[0] == kind]
            debit, = one("debit")
            sampled, = one("socket-launch")
            area, = one("impact-hazard-placed")
            assert debit[2] == sampled[2] == 22, bomb
            assert debit[5] == 4 and sampled[5] == 11 and area[3] != sampled[3], bomb
            if wall:
                stage, = one("stage-impact")
                assert stage[1] == area[1] and stage[3] == sampled[3] and stage[5] == 2 and not one("hit"), bomb
            else:
                direct, child = one("hit")
                assert direct[1] == area[1] < child[1] and direct[3] == sampled[3] and child[3] == area[3], bomb
                assert direct[4] == child[4] == 1 and (direct[5], child[5]) == (9, 19), bomb
                print(f"{model:04x}: native direct hit tick {direct[1]} ({direct[5]} HP), "
                      f"area hit tick {child[1]} ({child[5]} HP)")
            assert not one("impact-hazard-refused") and not one("projectile-shape-refused"), bomb
    print(f"Seven stars and two opt-in bombs: actor and static wall routes passed "
          f"({'OpenGL' if opengl else 'headless'})")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for arg in ("native", "baseline", "opt_in"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--opengl", action="store_true")
    parser.add_argument("--compare-action-audio",action="store_true",help="compare two bomb-enabled picker rosters")
    args = parser.parse_args()
    if args.compare_action_audio:
        compare_audio(args.native.resolve(strict=True),args.baseline,args.opt_in,args.opengl)
    else:
        smoke(args.native, args.baseline, args.opt_in, args.opengl)
