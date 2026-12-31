"""Compare installed ordinary air motion pickers on the same stage."""
from argparse import ArgumentParser
from collections import Counter
import json
from pathlib import Path
import re
from shutil import copy2, copytree
from subprocess import run
from tempfile import TemporaryDirectory


def check_meter(log,model,motion):
    knight = model in ("0208","020e")
    launch = 71 if knight else 63
    cost = 80 if knight else 100
    samples = [dict(re.findall(r"(\w+)=(\S+)", row)) for row in motion]
    landing = next(i for i,s in enumerate(samples,1) if s["phase"]=="landing")
    assert 128<=landing<=135, (model,landing)
    actual = [(int(t),int(left)) for t,left in re.findall(
        r"borg-mobility: round=0 tick=(\d+) actor=0 resource=flight remaining=(\d+)/10000",log)]
    expected = [(1,10000)]
    for tick in range(launch,77):
        expected.append((tick,9800-(tick-launch)*100))
    expected.append((84,expected[-1][1]-450))
    for tick in range(85,116):
        expected.append((tick,expected[-1][1]-cost))
    assert expected[-1][1]==(6370 if knight else 4950)
    while expected[-1][1]<10000:
        landing+=1
        expected.append((landing,min(10000,expected[-1][1]+2000)))
    assert actual==expected,(model,actual,expected)
    assert all(s["phase"]=="takeoff" and float(s["speed"])==0 for s in samples[56:launch-1])
    assert all(s["phase"]=="lift" for s in samples[launch-1:76])
    launch_speed = 9 if knight else 5 if model=="0401" else 4
    acceleration = .6 if knight else .3 if model in ("0405","0409") else .4
    assert float(samples[launch-1]["y"])-float(samples[launch-2]["y"])==launch_speed, model
    assert abs(float(samples[launch-1]["vy"])-launch_speed-acceleration)<.001,model
    assert samples[76]["phase"]=="fall" and samples[76]["y"]==samples[77]["y"]
    assert all(s["phase"]=="windup" for s in samples[77:84])
    for age,s in enumerate(samples[84:115]):
        assert s["phase"]=="drive" and int(s["visit"])==age
        assert abs(float(s["speed"])-((29 if knight else 30)-age*.05))<.001,(model,s)
        assert abs(float(s["vy"])+(age+1)*(.07 if knight else .05))<.001
    assert samples[115]["phase"]=="recovery"
    if knight:
        assert samples[123]["phase"]=="recovery" and samples[124]["phase"]=="fall"


def check_relaunch(log,model,motion):
    knight = model in ("0208","020e")
    launch = 171 if knight else 163
    fuel = [(int(t),int(left)) for t,left in re.findall(
        r"borg-mobility: round=0 tick=(\d+) actor=0 resource=flight remaining=(\d+)/10000",log) if int(t)>150]
    expected = [(t,9800-(t-launch)*100) for t in range(launch,190)]
    start = expected[-1][1]-200
    expected.extend((t,start-(t-191)*100) for t in range(191,212))
    samples = [dict(re.findall(r"(\w+)=(\S+)", row)) for row in motion]
    assert samples[189]["phase"]=="fall"
    assert all(s["phase"]=="relaunch" and int(s["visit"])==age for age,s in enumerate(samples[190:211]))
    impulse = 9 if knight else 5 if model=="0401" else 4
    assert abs(float(samples[190]["y"])-float(samples[189]["y"])-float(samples[189]["vy"])-impulse)<.001
    assert float(samples[190]["vy"])==15
    landing = next(i for i,s in enumerate(samples,1) if i>211 and s["phase"]=="landing")
    assert all(s["phase"]=="fall" for s in samples[211:landing-1])
    while expected[-1][1]<10000:
        landing+=1
        expected.append((landing,min(10000,expected[-1][1]+2000)))
    assert fuel==expected,(model,fuel,expected)


def play(root, model, capture=None, frame=82, *, visits=150, jump_limit=None, metered=False, relaunch=False):
    args = [root/"show-attacks.sh", f"gg4e08:{model}", "--exercise-battle-mobility",
            "--continuous-battle-demo", "--frames", str(visits), "--size", "640", "448"]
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
    assert len(motion) == len(body) == visits, model
    if metered:
        check_meter(log,model,motion)
    if relaunch:
        check_relaunch(log,model,motion)
    if jump_limit:
        jumps = [(int(t),int(left),int(cap)) for t,left,cap in re.findall(
            r"borg-mobility: round=0 tick=(\d+) actor=0 resource=jumps remaining=(\d+)/(\d+)",log)]
        landing = next(i for i,s in enumerate(motion,1) if "phase=landing " in s)
        expected = [(1,jump_limit,jump_limit)]
        expected.extend((t,jump_limit-n,jump_limit) for n,t in enumerate((57,65,71,105)[:jump_limit],1))
        expected.append((landing+1,jump_limit,jump_limit))
        assert jumps == expected, (model,jumps,expected)
        assert f"air-dashes=1 jump-points-used={jump_limit} " in log, model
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


def same_jump_control(root, model, limit, visits=150):
    # The demo adds jump inputs when a separate point count exists. Keep
    # V38's native burst and change only its point rows in a disposable copy.
    with TemporaryDirectory() as temp:
        control = Path(temp)
        copy2(root/"show-attacks.sh",control)
        package = Path("borgs")/f"gg4e08-{model}"
        for rel in ("arena","battle-hud","borgs/training-target",package):
            copytree(root/rel,control/rel)
        path = control/package/"gameplay.txt"
        original = path.read_bytes()
        old = f"air-action-budget={limit}\n".encode()
        assert original.count(old)==1
        path.write_bytes(original.replace(old,(
            f"air-jump-points={limit}\nair-dash-point=seed-if-zero\nair-point-reset=next-grounded-update\n").encode()))
        return play(control,model,visits=visits)


def compare_timed(root, model, index, current, previous, before, after):
    proof = index["timed_air_dash"]
    assert proof["unit_rate"] and not proof["retail_behavior_verified"]
    assert b"air-dash-turn=0.0199999996\n" in current and proof["record"] == 0
    samples = [dict(re.findall(r"(\w+)=(\S+)", row)) for row in after[0]]
    if model in ("0000","000a"):
        assert current.replace(b"air-dash-turn=0.0199999996\n",b"") == previous
        assert before[2] == after[2] and before[0][:84] == after[0][:84]
        assert samples[126]["phase"] == "fall" and samples[127]["phase"] == "landing"
        return "steer"
    # The mobility demo issues additional jump presses on ticks 65, 71
    # and 105 only for the separate-count packages.
    assert before[0][:64] == after[0][:64] and before[1][:64] == after[1][:64]
    assert all(float(samples[i-1]["vy"]) == 12.45 for i in (65,71))
    assert proof["point_limit"] == (4 if model=="0201" else 3)
    control = same_jump_control(root,model,proof["point_limit"])
    assert control[0][:77]==after[0][:77] and control[1][:77]==after[1][:77], model
    assert "phase=air " in control[0][77] and "phase=windup " in after[0][77]
    assert "air_action_budget" not in index and b"air-dash-point=seed-if-zero\n" in current
    assert proof["drive_visits"] == 31
    assert [s["phase"] for s in samples[77:83]] == ["windup"]*6
    assert [int(s["visit"]) for s in samples[77:83]] == list(range(6))
    sword = model.startswith("07")
    split = model in ("0204","020d")
    start,loss = (30,.05) if sword else (22,.02)
    stop = 9 if sword else 23 if split else 40
    assert proof["phases"][1][2] == stop
    assert proof["phases"][2][:3] == ([23,10,34] if sword else [23,24,56] if split else [24,0,1])
    for age,s in enumerate(samples[83:104 if model=="0201" else 114]):
        assert s["phase"]=="drive" and int(s["visit"])==age, (model,s)
        assert abs(float(s["speed"])-(start-age*loss)) < .001, (model,s)
        assert abs(float(s["vy"])+.07*(age+1)) < .001
        assert abs(float(s["y"])-(269.975-.07*age*(age+1)/2)) < .001
    landing = 136 if sword else 138 if split else 139
    if model=="0201":
        assert samples[104]["phase"]=="air" and float(samples[104]["vy"])==12.45
        assert all(s["phase"]=="air" for s in samples[104:])
        landing = None
    else:
        assert samples[landing-1]["phase"]=="landing"
        for age,s in enumerate(samples[114:landing-1]):
            assert s["phase"]==("fall" if stop==40 and age>=13 else "recovery")
            assert abs(float(s["speed"])-(start-30*loss)*.99**(age+1))<.001, (model,s)
    def without_landing(events, tick):
        cues = [s for s in events if "event=ground-sound" in s and s.endswith("value=2")]
        assert [int(re.search(r"tick=(\d+)",s)[1]) for s in cues] == ([tick] if tick else [])
        return [s for s in events if s not in cues]
    assert without_landing(before[2],114) == without_landing(after[2],landing)
    assert without_landing(control[2],120 if landing else None) == without_landing(after[2],landing)
    return f"hold-{stop}"


def compare_counts(root, model, index, current, previous, before, after):
    timed = "timed_air_dash" in index
    proof = index["timed_air_dash" if timed else "ordinary_air_points"]
    limit = proof["point_limit"]
    assert not proof["retail_behavior_verified"] and "air_action_budget" not in index
    assert before[0][:64]==after[0][:64] and before[1][:64]==after[1][:64],model
    assert before[0][64]!=after[0][64],model
    rows = (f"air-jump-points={limit}\nair-dash-point=seed-if-zero\n"
            "air-point-reset=next-grounded-update\n").encode()
    old = f"air-action-budget={limit}\n".encode()
    assert previous.count(old)==1 and current.count(rows)==1
    if not timed:
        assert previous.replace(old,rows)==current,model
        assert proof["dash_policy"]=="seed-if-zero" and proof["reset_policy"]=="next-grounded-update"
        return f"points-{limit}"
    assert proof["recovery_followup"]==[24,0,1,20] and proof["windup_elapsed_wait"]==5
    control = same_jump_control(root,model,limit,visits=len(after[0]))
    assert control[0][:77]==after[0][:77] and control[1][:77]==after[1][:77],model
    assert "phase=air " in control[0][77] and "phase=windup " in after[0][77]
    samples = [dict(re.findall(r"(\w+)=(\S+)", row)) for row in after[0]]
    drive = next(i for i,s in enumerate(samples) if s["phase"]=="drive")
    assert 83<=drive<=87 and all(s["phase"]=="windup" for s in samples[77:drive])
    for age,s in enumerate(samples[drive:drive+31]):
        assert s["phase"]=="drive" and int(s["visit"])==age
        assert abs(float(s["speed"])-(20-age*.05))<.001
        assert abs(float(s["vy"])+.1*(age+1))<.001
    landing = next(i for i,s in enumerate(samples) if s["phase"]=="landing")
    assert landing>drive+31+15,model
    for age,s in enumerate(samples[drive+31:landing]):
        assert s["phase"]=="recovery" and int(s["visit"])==age
        assert abs(float(s["speed"])-18.5*.99**(age+1))<.001
    return "followup"


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("enabled", type=Path)
    parser.add_argument("--opengl", action="store_true")
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument("--blends", action="store_true", help="compare V37 with the mode-1 transition conversion")
    modes.add_argument("--timed", action="store_true", help="compare V38 with timer-controlled movement")
    modes.add_argument("--counts", action="store_true", help="compare V39 with separate jump points and recovery followups")
    modes.add_argument("--metered", action="store_true", help="compare V40 with metered lift, drive and refill")
    modes.add_argument("--relaunch", action="store_true", help="compare V41 with paired relaunch and fall poses")
    args = parser.parse_args()
    totals = Counter()
    for path in sorted((args.enabled/"borgs").glob("gg4e08-*/gameplay.txt")):
        model = path.parent.name[-4:]
        previous = (args.baseline/"borgs"/path.parent.name/"gameplay.txt").read_bytes()
        current = path.read_bytes()
        if previous == current:
            continue
        index = json.loads((path.parent/"source-index.json").read_bytes())
        visits = 310 if args.relaunch else 175 if args.counts else 150
        limit = index.get("ordinary_air_points",index.get("timed_air_dash",{})).get("point_limit") if args.counts else None
        before = play(args.baseline,model,visits=visits,relaunch=args.relaunch)
        after = play(args.enabled,model,visits=visits,jump_limit=limit,metered=args.metered,relaunch=args.relaunch)
        if args.relaunch:
            knight = model in ("0208","020e")
            plan = index["metered_air"]["relaunch_clips"]
            assert plan==([7,1,2,4,0,0] if knight else [14,1,10,5,15,9])
            row = ("metered-relaunch-clips=0:"+"|".join(map(str,plan))+"\n").encode()
            assert current.replace(row,b"")==previous
            assert before[2]==after[2] and before[1][:190]==after[1][:190]
            assert before[1][190:211]!=after[1][190:211] and before[1][211:228]!=after[1][211:228]
            # Only the pose clock resets on the second fall request.
            handoff = 247 if knight else 229
            assert before[0][:handoff-1]==after[0][:handoff-1] and "visit=0 " in after[0][handoff-1]
            for old,new in zip(before[0],after[0],strict=True):
                assert re.sub(r"visit=\d+","",old)==re.sub(r"visit=\d+","",new),model
            totals["knight" if knight else "robot"]+=1
        elif args.metered:
            proof = index["metered_air"]
            assert proof["policy"]==1 and proof["unit_rate"] and proof["release_visits"]==31
            assert not proof["retail_behavior_verified"] and "air_action_budget" not in index
            assert b"air-action-budget=" in previous and b"air-action-budget=" not in current
            assert before[0][:56]==after[0][:56] and before[1][:56]==after[1][:56]
            assert before[1][56:116]!=after[1][56:116]
            totals["knight" if model in ("0208","020e") else "robot"]+=1
        elif args.counts:
            totals[compare_counts(args.baseline,model,index,current,previous,before,after)] += 1
        elif args.timed:
            totals[compare_timed(args.baseline,model,index,current,previous,before,after)] += 1
        elif args.blends:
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
        if args.timed:
            captures = ("0200","0201","0204","0700")
        if args.counts:
            captures = ("0107","0802","0900","0902")
        if args.metered or args.relaunch:
            captures = ("0208","020e","0400","0405")
        if args.opengl and model in captures:
            frame = 116 if args.blends and model in ("0000","000a") else 82
            if args.timed:
                frame = 110 if model=="0204" else 102
            if args.counts:
                frame = 131 if model=="0902" else 98
            if args.metered:
                frame = 103 if model.startswith("02") else 95
            if args.relaunch:
                frame = 196 if model in ("0208","0400") else 220
            with TemporaryDirectory() as temp:
                paths = [Path(temp)/f"{i}.ppm" for i in range(2)]
                for i, root in enumerate((args.baseline, args.enabled)):
                    assert play(root,model,paths[i],frame,visits=visits,jump_limit=limit if i else None,
                                metered=args.metered and i==1,relaunch=args.relaunch)==(before,after)[i]
                assert paths[0].read_bytes() != paths[1].read_bytes(), model
            totals["capture"] += 1
    expected = (Counter({"steer":2,"hold-40":6,"hold-23":2,"hold-9":7}) if args.timed else
                Counter(clip=46 if args.blends else 70,ninja=2 if args.blends else 1))
    if args.counts:
        expected = Counter({"points-2":2,"points-3":46,"points-4":1,"followup":11})
    if args.metered or args.relaunch:
        expected = Counter(knight=2,robot=10)
    if args.opengl:
        expected["capture"] = 4
    assert totals == expected, totals
    print("Ordinary air motion and changed captures:", dict(totals))


if __name__ == "__main__":
    main()
