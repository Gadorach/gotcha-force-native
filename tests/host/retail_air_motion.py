"""Compare installed ordinary air motion pickers on the same stage."""
from argparse import ArgumentParser
from collections import Counter
import json
from pathlib import Path
import re
from subprocess import run
from tempfile import TemporaryDirectory


def play(root, model, capture=None, frame=82):
    args = [root/"show-attacks.sh", f"gg4e08:{model}", "--exercise-battle-mobility",
            "--continuous-battle-demo", "--frames", "150", "--size", "640", "448"]
    if capture:
        args.extend(["--benchmark-battle", "--no-audio", "--capture-frame", str(frame), "--screenshot", capture])
    else:
        args.append("--headless")
    result = run(args, capture_output=True, text=True, timeout=45)
    log = result.stderr + result.stdout
    assert result.returncode == 0 and "rejected=0 " in log, (model, log[-1400:])
    assert re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=- event=air-dash-sound ", log) == ["78"], model
    if not capture:
        assert "borg-air-dash-audio: starts=1 blocks=33 nonzero=1" in log
    motion = [s for s in log.splitlines() if "borg-motion:" in s]
    body = [s for s in log.splitlines() if "borg-body:" in s and "actor=0 " in s]
    events = [s for s in log.splitlines() if "borg-api:" in s]
    assert len(motion) == len(body) == 150, model
    return motion, body, events


def compare_blend(model, index, current, previous, before, after):
    proof = index["air_dash_blend"]
    assert proof["mode"] == 1 and proof["unit_rate"] and not proof["retail_behavior_verified"]
    row = "air-dash-blend=" + "|".join(map(str, proof["durations"])) + "\n"
    assert current == previous.replace(b"air-dash-sound=", row.encode()+b"air-dash-sound="), model
    assert before[2] == after[2], model
    if model in ("0000","000a"):
        assert proof["durations"] == [2,4,4,10]
        # Four more recovery updates. The offset persists until the next
        # selector. Gravity, root motion, landing and release stay unchanged.
        for tick,(old,new) in enumerate(zip(before[0],after[0],strict=True),1):
            if 123 <= tick <= 126:
                old = old.replace("phase=fall visit=0",f"phase=recovery visit={tick-116}")
                old = old.replace("offset=0.00000","offset=55.00000")
            assert new == old, (model, tick, old, new)
        assert "phase=fall " in after[0][126] and "phase=landing " in after[0][127]
        # The grounded bomb owns both lanes through tick 89 in this script.
        assert before[1][:89] == after[1][:89] and before[1][89:127] != after[1][89:127]
        return "ninja"
    mode,duration = index["air_dash_clip"]["source_blend"]
    assert mode == 1 and proof["durations"] == [0,duration,0,0]
    assert before[0] == after[0] and before[1][:77] == after[1][:77], model
    assert before[1][77:89] != after[1][77:89], model
    return "clip"


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("enabled", type=Path)
    parser.add_argument("--opengl", action="store_true")
    parser.add_argument("--blends", action="store_true", help="compare V37 with the mode-1 transition conversion")
    args = parser.parse_args()
    totals = Counter()
    for path in sorted((args.enabled/"borgs").glob("gg4e08-*/gameplay.txt")):
        model = path.parent.name[-4:]
        previous = (args.baseline/"borgs"/path.parent.name/"gameplay.txt").read_bytes()
        current = path.read_bytes()
        if previous == current:
            continue
        index = json.loads((path.parent/"source-index.json").read_bytes())
        before, after = (play(root, model) for root in (args.baseline, args.enabled))
        if args.blends:
            totals[compare_blend(model,index,current,previous,before,after)] += 1
        elif model == "0000":
            assert index["basic_shot_battle_test"]["normal_ninja_air_test"]["config"] == "802D3DC8"
            assert after[0] == play(args.enabled, "000a")[0]
            assert before[0][:56] == after[0][:56] and before[0][77] != after[0][77]
            for tick, phase in ((78,"windup"),(85,"drive"),(116,"recovery"),(123,"fall"),(128,"landing")):
                assert f"phase={phase} " in after[0][tick-1]
            totals["ninja"] += 1
        else:
            proof = index["air_dash_clip"]
            assert proof["clip"] == [0,23] and proof["start"] == (4 if model=="0102" else 0)
            assert current.replace(f"air-dash=0:23|{proof['start']}\n".encode(), b"") == previous
            assert before[0] == after[0] and before[2] == after[2], model
            assert before[1][:77] == after[1][:77] and before[1][77:89] != after[1][77:89], model
            totals["clip"] += 1
        captures = ("0000","0001","000a","0400") if args.blends else ("0000","0001","0102","0400")
        if args.opengl and model in captures:
            frame = 116 if args.blends and model in ("0000","000a") else 82
            with TemporaryDirectory() as temp:
                paths = [Path(temp)/f"{i}.ppm" for i in range(2)]
                for i, root in enumerate((args.baseline, args.enabled)):
                    assert play(root, model, paths[i], frame) == (before,after)[i]
                assert paths[0].read_bytes() != paths[1].read_bytes(), model
            totals["capture"] += 1
    assert totals == Counter(clip=46 if args.blends else 70, ninja=2 if args.blends else 1,
                             capture=4 if args.opengl else 0), totals
    print("Ordinary active poses, Normal Ninja trajectory and changed captures:", dict(totals))


if __name__ == "__main__":
    main()
