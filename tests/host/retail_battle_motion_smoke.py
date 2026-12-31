"""Follow converted fighters through continuous shared and split Workshop battles."""
from argparse import ArgumentParser
from collections import Counter
from pathlib import Path
import re
from shutil import copy2, copytree
from struct import iter_unpack
from subprocess import run
from tempfile import TemporaryDirectory

from tools.analyze.retail_dragon_art import record_receipts
from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


def play(native, root, opengl, *, audio=False, malformed=False, model="000a"):
    args = [native, "--battle-borg", f"gg4e08:{model}", "--borg-variant", "normal",
            "--against-borg", "example:flight-stick", "--against-variant", "normal",
            "--roster-borg", "0", "example:flight-stick", "--battle-stage", "example:workshop",
            "--stage-spawns", "dash", "target", "standby", "--demo-package-battle",
            "--continuous-battle-demo", "--trace-package-battle", "--exercise-battle-mobility",
            "--split-battle", "--size", "640", "449", "--frames", "150"]
    if not audio:
        args.append("--no-audio")
    if opengl:
        args.extend(["--capture-frame", "115", "--screenshot", "recovery.ppm"])
    else:
        args.append("--headless")
    result = run(args, cwd=root, capture_output=True, text=True, timeout=60)
    log = result.stderr + result.stdout
    if malformed:
        assert result.returncode and f"unqualified {malformed} sound" in log, log[-900:]
        return
    assert not result.returncode and "actors=3 restarts=0" in log, log[-3000:]
    samples = [dict(re.findall(r"(\w+)=(\S+)", line)) for line in log.splitlines() if "borg-motion:" in line]
    assert [int(s["tick"]) for s in samples] == list(range(1, 151))
    assert all(s["generation"] == "1" and s["round"] == "0" for s in samples)
    package = "sasuke" if model=="000a" else model
    rules = (root/"borgs"/package/"gameplay.txt").read_bytes()
    recovery = 11 if b"air-dash-blend=2|4|4|10\n" in rules else 7
    for first, count, phase in ((78, 7, "windup"), (85, 31, "drive"), (116, recovery, "recovery")):
        for visit in range(count):
            s = samples[first - 1 + visit]
            assert s["phase"] == phase and int(s["visit"]) == visit and float(s["offset"]) == 55, s
    assert abs(float(samples[114]["y"]) - float(samples[84]["y"]) + 93) < .001
    speed = 24.6
    fall = 115+recovery
    for s in samples[115:fall+1]:
        speed *= .99
        assert abs(float(s["speed"]) - speed) < .001, s
    assert samples[fall]["phase"] == "fall" and float(samples[fall]["offset"]) == 0
    pending, = [i for i, s in enumerate(samples) if s["pending"] == "1"]
    assert pending == 128 and samples[pending]["phase"] == "fall" and samples[pending + 1]["phase"] == "landing"
    if "borg-ground-audio:" in log:
        assert re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=- event=ground-sound .* value=(\d+)",log)==[
            ("47","1"),("57","0"),("130","2")]
        assert f"borg-ground-audio: starts={3 if audio else 0} " in log
    if "borg-air-dash-audio:" in log:
        assert re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=- event=air-dash-sound ",log)==["78"]
        assert f"borg-air-dash-audio: starts={int(audio)} " in log
    assert samples[-1]["phase"] == "ground"
    if opengl:
        assert "screenshot recovery.ppm (640x449) frame=115" in log
        header, _, pixels = (root / "recovery.ppm").read_bytes().partition(b"\n255\n")
        assert header == b"P6\n640 449" and len(pixels) == 640 * 449 * 3
        # Only P1 has the blue jump counter. Its label belongs to the top view.
        def contains_color(y0, y1, color):
            return any(pixels[p:p+3] == color for y in range(y0, y1)
                       for p in range(3 * (640 * y + 24), 3 * (640 * y + 120), 3))
        assert contains_color(180, 224, bytes((137, 205, 246)))
        assert not contains_color(224, 449, bytes((137, 205, 246)))
    return samples, [line for line in log.splitlines() if "borg-api:" in line or "borg-roster-state:" in line]


def ground_pulse_pixels(native, root):
    package = root / "borgs/sasuke"
    bank = package / "visual/impact-split.hsd"
    gameplay = package / "gameplay.txt"
    rules = gameplay.read_bytes()
    if b"ground-pulse=" not in rules:
        return
    original = bank.read_bytes()

    def capture(frame, split):
        args = [native, "--battle-borg", "gg4e08:000a", "--borg-variant", "normal",
                "--against-borg", "example:flight-stick", "--against-variant", "normal",
                "--roster-borg", "0", "example:flight-stick", "--battle-stage", "example:workshop",
                "--stage-spawns", "dash", "target", "standby", "--demo-package-battle",
                "--continuous-battle-demo", "--exercise-battle-mobility", "--benchmark-battle",
                "--size", "960", "672", "--frames", str(frame+1), "--no-audio",
                "--capture-frame", str(frame), "--screenshot", "pulse.ppm"]
        if split:
            args.append("--split-battle")
        path = root / "pulse.ppm"
        path.unlink(missing_ok=True)
        result = run(args, cwd=root, capture_output=True, text=True, timeout=30)
        assert not result.returncode, result.stderr[-1500:]
        header, _, pixels = path.read_bytes().partition(b"\n255\n")
        assert header == b"P6\n960 672" and len(pixels) == 960 * 672 * 3
        return pixels

    # Only the three movement records change. The bomb shares the same archive.
    records = record_receipts(original, (5, 31, 32))["records"]
    probe = bytearray(original)
    for i, j in ((5, 31), (31, 32), (32, 5)):
        a, b = (32 + records[k]["descriptor_offset"] for k in (i, j))
        probe[a:a+4] = original[b:b+4]
    try:
        for frame in (48, 58, 134):
            solo, split = capture(frame, False), capture(frame, True)
            bank.write_bytes(probe)
            assert capture(frame, False) == solo, frame
            changed = capture(frame, True)
            half = len(split)//2
            assert changed[:half] != split[:half] and changed[half:] != split[half:], frame
            bank.write_bytes(original)
            # The idle close-chain preview requires the movement artwork.
            # This dash-only control has no registered close target.
            gameplay.write_bytes(b"".join(r for r in rules.splitlines(True) if not r.startswith(
                (b"ground-pulse", b"neutral-"))))
            assert capture(frame, False) != solo, frame
            gameplay.write_bytes(rules)
        if b"ground-pulse-trail=" in rules:
            # Ninja +4B0->+8 has bit 2 clear. Verify the skipped drive
            # and recovery calls, then isolate record 69 in an authored control.
            assert rules.count(b"ground-pulse-trail=melee|") == 1
            baseline = capture(58, True)
            records = record_receipts(original, (5, 69))["records"]
            a, b = (32 + records[k]["descriptor_offset"] for k in (69, 5))
            trail_probe = bytearray(original)
            trail_probe[a:a+4] = original[b:b+4]
            bank.write_bytes(trail_probe)
            assert capture(58, True) == baseline
            gameplay.write_bytes(rules.replace(b"ground-pulse-trail=melee|", b"ground-pulse-trail=dash|"))
            altered = capture(58, True)
            bank.write_bytes(original)
            authored = capture(58, True)
            assert authored != baseline
            half = len(authored)//2
            assert authored[:half] != altered[:half] and authored[half:] != altered[half:]
            print("Ninja dash gate: no trail; authored control selects record 69 in both views")
    finally:
        bank.write_bytes(original)
        gameplay.write_bytes(rules)
    print("Sasuke: dash, tail and landing visible in solo and both split views")


def cpu_battle(native, root, model, opengl, frames, restart_capture=None, *, audio=False):
    args = [native, "--battle-borg", "example:flight-stick", "--borg-variant", "normal",
            "--against-borg", "example:flight-stick", "--against-variant", "normal",
            "--roster-borg", "0", f"gg4e08:{model}", "--battle-stage", "example:workshop",
            "--stage-spawns", "standby", "target", "dash", "--demo-package-battle",
            "--trace-package-battle", "--split-battle",
            "--size", "640", "449", "--frames", str(frames)]
    if not audio:
        args.append("--no-audio")
    if restart_capture is None:
        args.append("--continuous-battle-demo")
    else:
        args.extend(["--capture-frame", str(frames - 1), "--screenshot", restart_capture])
    if not opengl:
        args.append("--headless")
    result = run(args, cwd=root, capture_output=True, text=True, timeout=60)
    log = result.stderr + result.stdout
    restarts = int(restart_capture is not None and frames > 85)
    assert not result.returncode and f"frames={frames} actors=3 restarts={restarts}" in log, (model, log[-3000:])
    return log


def restart_pixels(native, root):
    images = []
    for frame, rnd, tick in ((0, 0, 1), (85, 1, 0), (86, 1, 1)):
        capture = root / f"restart-{frame}.ppm"
        log = cpu_battle(native, root, "0107", True, frame + 1, capture)
        assert f"borg-roster-round: round={rnd} tick={tick} " in log
        header, _, pixels = capture.read_bytes().partition(b"\n255\n")
        assert header == b"P6\n640 449" and len(pixels) == 640 * 449 * 3
        images.append(pixels)
    assert images[0] == images[2], "Remote Bomber split image changed on restart"
    assert images[0] != images[1], "tick zero control failed to distinguish the first motion sample"


def has_remote_placement(root):
    return "\npart-placement=" in (root / "borgs/0107/gameplay.txt").read_text(encoding="ascii")


def remote_split_art(native, root):
    bank = root / "borgs/0107/visual/impact-split.hsd"
    if "area-visual-split-bank=" not in (root / "borgs/0107/gameplay.txt").read_text(encoding="ascii"):
        return  # Older conversions use one bank for both layouts.
    original = bank.read_bytes()
    for players in (1, 2):
        (root / f"remote-{players}.roster").write_text(
            f"GFROSTER 1\nlocals={players}\nstage=example:workshop\n"
            "fighter=0|gg4e08:0107|normal|standby\nfighter=1|gg4e08:0000|normal|target\n"
            "fighter=0|gg4e08:0208|normal|dash\nfighter=1|gg4e08:000a|normal|east-rear\n",
            encoding="ascii")

    def capture(players, refusal=None):
        args = [native, "--battle-roster", f"remote-{players}.roster", "--size", "960", "672",
                "--demo-package-battle", "--benchmark-battle", "--no-audio", "--frames", "21",
                "--capture-frame", "20", "--screenshot", "remote.ppm"]
        if players == 2:
            args.append("--split-battle")
        path = root / "remote.ppm"
        path.unlink(missing_ok=True)
        result = run(args, cwd=root, capture_output=True, text=True, timeout=30)
        if refusal:
            assert result.returncode and refusal in result.stderr and not path.exists(), result.stderr[-1500:]
            return
        assert not result.returncode, result.stderr[-1500:]
        header, _, pixels = path.read_bytes().partition(b"\n255\n")
        assert header == b"P6\n960 672" and len(pixels) == 960 * 672 * 3
        return pixels

    solo, split = capture(1), capture(2)
    # These records can look identical across layouts. Exchange just the
    # static roots in the disposable split copy to make selection observable.
    records = record_receipts(original, (18, 23))["records"]
    a, b = (32 + records[i]["descriptor_offset"] for i in (18, 23))
    probe = bytearray(original)
    probe[a:a+4], probe[b:b+4] = probe[b:b+4], probe[a:a+4]
    try:
        bank.write_bytes(probe)
        assert capture(1) == solo
        changed = capture(2)
        half = len(split)//2
        assert changed[:half] != split[:half] and changed[half:] != split[half:]
        bank.write_bytes(b"invalid")
        capture(1, "hsd record bank:")
        bank.unlink()
        capture(1, "required split area archive")
        bank.symlink_to("impact.hsd")
        capture(1, "required split area archive")
    finally:
        bank.unlink(missing_ok=True)
        bank.write_bytes(original)
    print("Remote Bomber: split bank selected in both views, solo unchanged, invalid archives refused")


def remote_audio(native, root):
    folder = root/"borgs/0107"
    if b"placement-sounds=" not in (folder/"gameplay.txt").read_bytes():
        return
    roster = root/"remote-sound.roster"
    roster.write_text("GFROSTER 1\nlocals=1\nstage=example:workshop\n"
                      "fighter=0|gg4e08:0107|normal|standby\nfighter=1|gg4e08:0000|normal|target\n"
                      "fighter=0|gg4e08:0208|normal|dash\nfighter=1|gg4e08:000a|normal|east-rear\n",
                      encoding="ascii")
    args = [native,"--battle-roster",roster.name,"--headless","--demo-package-battle",
            "--continuous-battle-demo","--trace-package-battle","--frames","32"]
    traces=[]
    for mute in (False,True):
        result=run(args+(["--no-audio"] if mute else []),cwd=root,capture_output=True,text=True,timeout=30)
        log=result.stderr+result.stdout
        assert not result.returncode,log[-900:]
        traces.append([r for r in log.splitlines() if "borg-api:" in r])
        assert f"borg-release-audio: starts={0 if mute else 2} " in log
        assert f"borg-impact-audio: starts={0 if mute else 2}" in log
        assert "dropped=0" in next(r for r in log.splitlines() if "borg-roster-audio:" in r)
    assert traces[0]==traces[1]
    events=[dict(re.findall(r"(\w+)=(\S+)",r)) for r in traces[0] if "actor=0 " in r]
    def at(kind):
        return [r for r in events if r["event"]==kind]
    assert len(at("debit"))==2
    assert [r["tick"] for r in at("release-sound")]==[r["tick"] for r in at("debit")]
    assert [(r["tick"],r["object"]) for r in at("placement-area-bound")]==[("17","3"),("22","4")]
    assert [(r["tick"],r["object"],r["source"]) for r in at("impact-sound")]==[("17","3","1"),("22","4","2")]
    for file in ("placement.pcm","explosion.pcm"):
        path=folder/"audio"/file
        original=path.read_bytes()
        try:
            path.write_bytes(b"bad")
            result=run([*args,"--no-audio"],cwd=root,capture_output=True,text=True,timeout=30)
            assert result.returncode and "unqualified" in result.stderr, result.stderr[-600:]
        finally:
            path.write_bytes(original)
    print("Remote Bomber: two paid cues, commanded blast, cascade, mute and malformed PCM passed")


def cpu_trace(native, root, model, opengl, finish=False):
    log = cpu_battle(native, root, model, opengl, 100 if finish else 430)
    commands = [line for line in log.splitlines() if "borg-cpu:" in line]
    ticks = [int(re.search(r"tick=(\d+)", line)[1]) for line in commands]
    assert ticks == list(range(1, 86 if finish else 431)), (model, ticks[-5:])
    assert "actor=2 generation=1 target=1 target-generation=1" in commands[0]
    if model in ("0001", "0107"):
        assert "stick=0,-43 jump=0 dash=0 pressed=0" in commands[0]
        assert "direction=00080000" in commands[0]
    actions = re.findall(r"borg-api: round=0 tick=(\d+) actor=2 move=(\S+) event=start ", log)
    starts = [tick for tick, move in actions]
    hits = re.findall(r"borg-api: round=0 tick=(\d+) actor=2 move=\S+ event=hit .* recipient=1 ", log)
    expected = {"0001": (58, 67), "0000": (1, 21), "000a": (1, 21), "0107": (40, 49)}
    if model == "0107" and has_remote_placement(root):
        expected[model] = (21, 62)
        # In this layout the CPU commands the first parent before placing
        # another. Each return restores eight, so the next debit is odd again.
        pulses = re.findall(r"tick=(\d+) actor=2 move=- event=placement-command frame=0 object=(\d+) ", log)
        assert len(pulses) == 7 and "opening-slash" not in log
        for i, (tick, parent) in enumerate(pulses):
            at = 51 + 60*i
            assert int(tick) == at and "pressed=2 held=2" in commands[at-1]
            assert "pressed=0 held=0 released=2" in commands[at]
            for when, event, value in ((at-29, "placement-pose-launch", 1025), (at+1, "stock-returned", 8)):
                assert (f"tick={when} actor=2 move=set-bomb event={event} frame={int(when < at)} "
                        f"object={parent} recipient=255 value={value}") in log
    assert len(starts) >= 2 and len(hits) >= 2 and (int(starts[0]), int(hits[0])) == expected[model]
    for tick, move in actions:
        expected_press = 2 if move == "ninja-bomb" else 1
        assert f"pressed={expected_press} " in commands[int(tick) - 1], (model, tick, move)
    if not finish and model in ("0000", "000a"):
        folder = root / "borgs" / ("sasuke" if model == "000a" else model)
        if b"move=ninja-bomb|x|" in (folder / "gameplay.txt").read_bytes():
            # After ten paid throws the CPU can use the independent X stock.
            assert actions[:10] == [(str(t), "basic-shot") for t in range(1, 301, 30)]
            assert actions[10] == ("301", "ninja-bomb")
    if finish:
        # The two later moving requests re-enter stationary aim. Each
        # request pays once at the upper cue, using the resident hand.
        assert starts == ["1", "31", "61"]
        assert re.findall(r"borg-api: round=0 tick=(\d+) actor=2 move=basic-shot event=socket-launch frame=9 "
                          r"object=\d+ recipient=255 value=7\b", log) == ["10", "42", "72"]
        assert hits == ["21", "55", "85"]
        assert "borg-roster-ko: round=0 tick=85 actor=1" in log
        assert "borg-roster-round: round=0 tick=85 result=team0 alive=0x5" in log
        assert "borg-roster-state: round=0 tick=85 actor=1 hp=0 " in log
    return [line for line in log.splitlines() if any(tag in line for tag in
            ("borg-cpu:", "borg-api:", "borg-roster-state:", "borg-roster-ko:", "borg-roster-round:"))]


def compare_mixer(model, muted, mixed, counts):
    def simulation(log):
        return [line for line in log.splitlines() if any(tag in line for tag in
                ("borg-cpu:", "borg-api:", "borg-roster-state:", "borg-roster-ko:", "borg-roster-round:"))]
    assert simulation(muted)==simulation(mixed), model
    cues = Counter(re.findall(r"borg-api: .* actor=2 move=\S+ event=([\w-]+)-sound ",mixed))
    meter = re.search(r"borg-roster-audio: mixed-actors=0x([0-9a-f]+) dropped=(\d+)",mixed)
    if not meter:
        assert not cues, (model,cues)
        return
    counts["bound"]+=1
    mask,dropped = int(meter[1],16),int(meter[2])
    assert "borg-roster-audio: mixed-actors=0x0 dropped=0" in muted
    assert not cues or mask&4, (model,mask,cues)
    assert not re.search(r"borg-[a-z-]+-audio: starts=[1-9]",muted)
    counts["mixed"]+=bool(mask&4)
    counts["dropped"]+=dropped
    if dropped:
        print(f"{model}: {dropped} dropped voices; requests {dict(cues)}")
    # Every request must correspond to a start or a dropped voice.
    missing=0
    for kind in ("launch","release","contact","motion","impact","action","ground","air-dash"):
        summary=re.search(rf"borg-{kind}-audio: (.*)",mixed)
        stats={k:int(v) for k,v in re.findall(r"(\w+)=(\d+)",summary[1])} if summary else {}
        n=stats.get("starts",0)
        assert n<=cues[kind], (model,kind,n,cues)
        if stats:
            assert bool(n)==bool(stats["blocks"]) and (n or not stats["nonzero"]), (model,kind,stats)
        counts[kind]+=n
        missing+=cues[kind]-n
    assert missing==dropped, (model,missing,dropped,cues)


def sweep(native, root, roster, *, audio=False):
    totals = Counter()
    mix = Counter()
    for profile in sorted(roster.glob("gg4e08-*/gameplay.txt")):
        model = profile.parent.name.removeprefix("gg4e08-")
        assert re.fullmatch("[0-9a-f]{4}", model), model
        # Only the current opponent and the two standing fixtures need
        # discovery. Avoid scanning a growing package tree at every launch.
        with TemporaryDirectory(prefix="cpu-", dir=root / "borgs") as current:
            if model != "000a":
                copytree(profile.parent, current, dirs_exist_ok=True)
            log = cpu_battle(native, root, model, False, 150)
            if audio:
                compare_mixer(model,log,cpu_battle(native,root,model,False,150,audio=True),mix)
        ticks = re.findall(r"borg-cpu: round=0 tick=(\d+) actor=2 ", log)
        assert list(map(int, ticks)) == list(range(1, 151)), model
        events = Counter(re.findall(r"borg-api: round=0 tick=\d+ actor=2 move=\S+ event=(\w+) ", log))
        totals["profiles"] += 1
        totals["commands"] += len(ticks)
        for kind in ("start", "emit", "hit"):
            totals[kind] += bool(events[kind])
        totals["repeat"] += events["start"] > 1
    assert totals["profiles"] == 198, totals
    print("Workshop CPU sweep:", dict(totals))
    if audio:
        assert mix["launch"] and mix["mixed"] and mix["impact"] and mix["contact"], mix
        print("Workshop audio sweep:",dict(mix))
        assert not mix["dropped"], mix


def team_match(native, root, opengl, *, audio=False):
    # The three CPUs have ordinary movement, ammo and action constraints.
    # Leave the result on screen for six frames to catch post-KO updates.
    remote = has_remote_placement(root)
    bombs = remote and all(b"move=ninja-bomb|x|" in (root/"borgs"/folder/"gameplay.txt").read_bytes()
                           for folder in ("0000", "sasuke"))
    retained = bombs and all(b"|4864|30|retain\n" in (root/"borgs"/folder/"gameplay.txt").read_bytes()
                             for folder in ("0000", "sasuke"))
    preview = retained and all(b"neutral-chain-preview=" in (root/"borgs"/folder/"gameplay.txt").read_bytes()
                               for folder in ("0000", "sasuke"))
    if preview:
        end, kos, hp = 1315, [("530", "3"), ("693", "2"), ("1315", "0")], "109"
        counts = {"0": 2, "1": 38, "2": 15, "3": 18}
    elif retained:
        end, kos, hp = 1217, [("492", "2"), ("836", "3"), ("1217", "0")], "145"
        counts = {"1": 39, "2": 14, "3": 20}
    elif bombs:
        # V19 opt-in: X remains available after all ten throws have been paid.
        end, kos, hp = 1033, [("492", "2"), ("749", "3"), ("1033", "0")], "135"
        counts = {"1": 33, "2": 14, "3": 24}
    elif remote:
        end, kos, hp = 2063, [("524", "3"), ("951", "2"), ("2063", "0")], "104"
        counts = {"1": 46, "2": 18, "3": 18}
    else:
        end, kos, hp = 1027, [("615", "2"), ("1027", "0")], "150"
        counts = {"1": 23, "2": 10, "3": 28}
    args = [native, "--battle-roster", "workshop-solo.roster",
            "--frames", str(end+6), "--demo-package-battle", "--continuous-battle-demo",
            "--trace-package-battle", "--size", "640", "448"]
    if not audio:
        args.append("--no-audio")
    if not opengl:
        args.append("--headless")
    result = run(args, cwd=root, capture_output=True, text=True, timeout=150)
    log = result.stderr + result.stdout
    assert not result.returncode and f"frames={end+6} actors=4 restarts=0" in log, log[-3000:]
    if audio:
        assert "borg-roster-audio: mixed-actors=0xf dropped=0" in log, log[-1600:]
        print("Four-fighter mix:", [line for line in log.splitlines() if "-audio: starts=" in line])
    if retained:
        shots = re.findall(r"borg-throw: round=0 tick=(\d+) actor=(\d+) selected=(\d+) retained=(\d+) shape=(\d+) ", log)
        if preview:
            assert shots[:2] == [("16", "0", "1", "1", "8"), ("137", "1", "2", "2", "8")], shots[:2]
            assert "borg-close: round=0 tick=1 actor=1 visit=0 " in log
        else:
            assert shots[:2] == [("10", "1", "2", "2", "8"), ("16", "0", "1", "1", "8")], shots[:2]
    assert re.findall(r"borg-roster-ko: round=0 tick=(\d+) actor=(\d+)", log) == kos
    assert f"borg-roster-round: round=0 tick={end} result=team1 alive=0x{'2' if remote else 'a'}" in log
    assert re.findall(rf"borg-roster-state: round=0 tick={end} actor=(\d+) hp=(\d+)", log) == [
        ("0", "0"), ("1", hp), ("2", "0"), ("3", "0" if remote else "100")]
    assert Counter(re.findall(r"borg-api: round=0 tick=\d+ actor=(\d+) move=\S+ event=hit ", log)) == counts
    return [line for line in log.splitlines() if any(tag in line for tag in
            ("borg-cpu:", "borg-api:", "borg-roster-state:", "borg-roster-ko:", "borg-roster-round:",
             "borg-target:", "borg-throw:", "borg-close:", "borg-close-probe:", "borg-slash:"))]


def split_hud(native, root):
    roster = root / "workshop-split.roster"
    roster.write_text((root / "workshop-solo.roster").read_text().replace("locals=1", "locals=2"), encoding="ascii")
    result = run([native, "--battle-roster", roster, "--split-battle", "--no-audio", "--frames", "117",
                  "--demo-package-battle", "--continuous-battle-demo", "--size", "960", "672",
                  "--capture-frame", "116", "--screenshot", "split.ppm"],
                 cwd=root, capture_output=True, text=True, timeout=60)
    assert not result.returncode, result.stderr[-3000:]
    header, _, pixels = (root / "split.ppm").read_bytes().partition(b"\n255\n")
    assert header == b"P6\n960 672" and len(pixels) == 960 * 672 * 3

    def matches(x, y, width, height, rgb):
        color = bytes(rgb)
        return sum(pixels[p:p+3] == color for row in range(y, y + height)
                   for p in range(3 * (960 * row + x), 3 * (960 * row + x + width), 3))

    # The central label fits above the head, between the two team panels.
    assert matches(445, 20, 70, 26, (255, 205, 90)) > 20
    assert matches(820, 630, 140, 42, (137, 205, 246)) > 20
    assert not matches(480, 630, 140, 42, (137, 205, 246))


def split_star(native, root):
    # Keep the CPU shooter in seat 2 and switch its team, so neither
    # the shooter index nor the camera index predicts the palette.
    rules = (root / "borgs/sasuke/gameplay.txt").read_text().splitlines()
    legacy = not any(row.startswith("projectile-team-material=") for row in rules)
    if not legacy:
        assert "projectile-team-material=shot|0|1" in rules
    for team in (0, 1):
        (root / "star.roster").write_text(
            "GFROSTER 1\nlocals=2\nstage=example:workshop\n"
            "fighter=0|gg4e08:0208|normal|dash\nfighter=1|gg4e08:0107|normal|target\n"
            f"fighter={team}|gg4e08:000a|normal|standby\n", encoding="ascii")
        result = run([native, "--battle-roster", "star.roster", "--split-battle", "--size", "960", "720",
                      "--no-audio", "--frames", "20", "--demo-package-battle", "--trace-package-battle",
                      "--benchmark-battle", "--capture-frame", "19", "--screenshot", "star.ppm"],
                     cwd=root, capture_output=True, text=True, timeout=30)
        assert not result.returncode, result.stderr[-2000:]
        assert re.findall(r"tick=(\d+) actor=(\d+) move=\S+ event=socket-launch ", result.stderr) == [("10", "2")]
        header, _, pixels = (root / "star.ppm").read_bytes().partition(b"\n255\n")
        assert header == b"P6\n960 720" and len(pixels) == 960 * 720 * 3
        half = len(pixels)//2
        for viewer in (0, 1):
            colors = Counter(iter_unpack("BBB", pixels[viewer*half:(viewer+1)*half]))
            def layer(rgb):
                return sum(n for color, n in colors.items() if all(abs(a-b) <= 4 for a, b in zip(color, rgb)))
            blue = (layer((0, 75, 255)), layer((0, 255, 255)))
            red = (layer((255, 0, 101)), layer((255, 255, 101)))
            visible, absent = (blue, red) if legacy or viewer == team else (red, blue)
            assert min(visible) > 40 and not any(absent), (team, viewer, blue, red)
    print("Workshop: one CPU shuriken across opposing views on both teams passed", "(legacy)" if legacy else "")


def target_combinations(native, root, roster, hud):
    # Both selectors use the same target. Only the viewer's outer range
    # and the teammate's distance to it change across these four captures.
    copytree(hud, root / "battle-hud")
    for model in ("090b", "0109"):
        copytree(roster / f"gg4e08-{model}", root / "borgs" / model)
    for viewer, gear in (("090b", False), ("000a", True)):
        for spawn, filled in (("west-outer", False), ("dash", True)):
            name = f"{viewer}-{spawn}"
            (root / f"{name}.roster").write_text(
                "GFROSTER 1\nlocals=1\nstage=example:workshop\n"
                f"fighter=0|gg4e08:{viewer}|normal|standby\nfighter=1|gg4e08:0000|normal|target\n"
                f"fighter=0|gg4e08:0109|normal|{spawn}\n", encoding="ascii")
            result = run([native, "--battle-roster", f"{name}.roster", "--size", "960", "720",
                          "--no-audio", "--frames", "1", "--demo-package-battle", "--continuous-battle-demo",
                          "--benchmark-battle", "--capture-frame", "0", "--screenshot", f"{name}.ppm"],
                         cwd=root, capture_output=True, text=True, timeout=30)
            assert not result.returncode, result.stderr[-2000:]
            header, _, pixels = (root / f"{name}.ppm").read_bytes().partition(b"\n255\n")
            assert header == b"P6\n960 720" and len(pixels) == 960 * 720 * 3
            blue = [(x, y) for y in range(50, 670) for x in range(960)
                    if pixels[3*(960*y+x):3*(960*y+x+1)] == b"\x00\x5e\xff"]
            assert len(blue) > 60, (name, "missing arrows")
            cx, cy = ((min(axis)+max(axis))//2 for axis in zip(*blue))
            assert 65 <= cx < 895 and 65 <= cy < 655, (name, cx, cy)
            # At tick 1 the tooth and arrow have rotated in opposite directions.
            for dx, dy in ((1, 0), (0, 1), (-1, 0), (0, -1)):
                def sample(x, y):
                    i = 3*(960*(cy+x*dy+y*dx)+cx+x*dx-y*dy)
                    return pixels[i:i+3]
                assert (sample(62, -6) == b"\xff,\x00") == gear, (name, dx, dy, "gear")
                assert (sample(30, -25) == b"\x00\x5e\xff") == filled, (name, dx, dy, "arrow")
    print("Workshop: both player reticles combined independently with filled and outline teammate arrows")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("air_points_roster", type=Path)
    parser.add_argument("--opengl", action="store_true")
    parser.add_argument("--target-hud", type=Path, help="installed battle-hud directory with arrows.gfh")
    parser.add_argument("--cpu-pursuit", action="store_true",
                        help="also check a roster extracted with the scan, pursuit and basic melee options")
    parser.add_argument("--sweep", action="store_true", help="run 150 headless ticks per scan-enabled profile")
    parser.add_argument("--sweep-audio",action="store_true",help="repeat the CPU sweep with the mixer enabled")
    args = parser.parse_args()
    if args.sweep_audio:
        args.sweep=True
    if args.target_hud and not (args.opengl and args.cpu_pursuit):
        parser.error("--target-hud requires --opengl and --cpu-pursuit")
    native = args.native.resolve(strict=True)
    with TemporaryDirectory(prefix="gf-motion-") as temp:
        # Keep one executable revision throughout the multi-process sweep.
        if args.sweep:
            native = Path(copy2(native, temp)).resolve(strict=True)
        root = Path(temp) / "content"
        prepare(root)
        stage = prepare_stage(root)
        with (stage / "stage.manifest").open("a", encoding="ascii") as stream:
            stream.write("spawn=dash|0|0|-800\nspawn=target|0|0|-1400\nspawn=standby|-1000|0|-1200\n")
        copytree(args.air_points_roster / "gg4e08-000a", root / "borgs/sasuke")
        (root / "borgs/flight-stick/gameplay.txt").write_text(
            "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=500\nrig-prefix=body.prefix\n"
            "pose-profile=body.pose\nidle=0:0\nmovement=stationary-v1\n", encoding="ascii")
        reference = play(native, root, False)
        if args.sweep_audio and b"ground-entry-sound=" in (root/"borgs/sasuke/gameplay.txt").read_bytes():
            assert play(native, root, False, audio=True)==reference
            for cue in ("ground-30","ground-15","air-dash"):
                path=root/f"borgs/sasuke/audio/{cue}.pcm"
                if cue=="air-dash" and not path.exists():
                    continue
                data=path.read_bytes()
                try:
                    path.write_bytes(b"bad")
                    play(native, root, False, malformed="air dash" if cue=="air-dash" else "ground entry")
                finally:
                    path.write_bytes(data)
            print("Sasuke: ordinary dash, ascent and deferred landing audio; malformed samples refused")
        if args.opengl:
            assert play(native, root, True) == reference, "OpenGL changed the motion or gameplay trace"
            ground_pulse_pixels(native, root)
        print("Sasuke: 150 continuous visits, air dash, recovery, fall and landing passed")
        if args.sweep:
            # Use a declared band only for the disposable receiver during
            # the two mixer passes, then restore the ordinary CPU fixture.
            target=root/"borgs/flight-stick/gameplay.txt"
            ordinary=target.read_bytes()
            if args.sweep_audio:
                target.write_bytes(ordinary+b"contact-sound-band=0\n")
            sweep(native, root, args.air_points_roster, audio=args.sweep_audio)
            if args.sweep_audio:
                target.write_bytes(ordinary)
        if args.cpu_pursuit:
            for model in ("0001", "0000", "000a", "0107"):
                if model != "000a":
                    copytree(args.air_points_roster / f"gg4e08-{model}", root / "borgs" / model)
                if model=="0000" and b"air-dash-windup=" in (root/"borgs/0000/gameplay.txt").read_bytes():
                    assert play(native,root,False,model=model)[0]==reference[0]
                    if args.opengl:
                        assert play(native,root,True,model=model)[0]==reference[0]
                    print("Normal Ninja: all 150 split motion samples match Sasuke, including air-dash recovery")
                commands = cpu_trace(native, root, model, False)
                if model in ("0000", "000a"):
                    rows = (args.air_points_roster / f"gg4e08-{model}/gameplay.txt").read_text().splitlines()
                    assert "ground-walk=10|9.5|9|8.5|8|12|0.0399999991|11|19|clear" in rows
                    assert "walk-cycle=0|25" in rows and "ground-drive=10|12|30" in rows
                    assert "walk-stop=10|120" in rows and "walk-stick=30" in rows
                    assert sum(line.startswith("ground-dash-timing=") for line in rows) == 4
                if args.opengl:
                    assert cpu_trace(native, root, model, True) == commands, model
                print(f"{model}: 430 CPU commands, repeated action acceptance and hits passed")
            if args.opengl:
                restart_pixels(native, root)
                print("Remote Bomber: both split views match pixel for pixel after restart")
            target = root / "borgs/flight-stick/gameplay.txt"
            target.write_text(target.read_text().replace("health=500", "health=21"), encoding="ascii")
            result = cpu_trace(native, root, "000a", False, finish=True)
            if args.opengl:
                assert cpu_trace(native, root, "000a", True, finish=True) == result
            print("Sasuke CPU: three hits, KO and stable round result passed")
            copytree(args.air_points_roster / "gg4e08-0208", root / "borgs/0208")
            (root / "workshop-solo.roster").write_text(
                "GFROSTER 1\nlocals=1\nstage=example:workshop\n"
                "fighter=0|gg4e08:000a|normal|standby\nfighter=1|gg4e08:0000|normal|target\n"
                "fighter=0|gg4e08:0208|normal|dash\nfighter=1|gg4e08:0107|normal|east-rear\n",
                encoding="ascii")
            match = team_match(native, root, False)
            if args.sweep_audio:
                assert team_match(native, root, False, audio=True)==match
            remote_audio(native, root)
            if args.opengl:
                assert team_match(native, root, True) == match
                split_hud(native, root)
                split_star(native, root)
                remote_split_art(native, root)
            print("Four converted fighters: KO order, damage, final HP and team result passed")
            if args.target_hud:
                target_combinations(native, root, args.air_points_roster, args.target_hud)


if __name__ == "__main__":
    main()
