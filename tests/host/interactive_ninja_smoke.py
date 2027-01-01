"""Check both installed Ninja profiles, picker handoff and ST42 projectile inputs."""
from argparse import ArgumentParser
from math import ceil, cos, hypot, radians, sin
import os
from pathlib import Path
import re
from subprocess import run
from tempfile import TemporaryDirectory


def check_hud(root):
    warnings = root/"battle-hud/incoming.gfh"
    projected = warnings.exists() and warnings.read_bytes()[:6] == b"GFIW\0\2"
    with TemporaryDirectory() as directory:
        for width in (320, 512, 640, 1024):
            capture = Path(directory)/f"hud-{width}.ppm"
            launch(root, "show-attacks.sh", ["gg4e08:000a", "--size", str(width), "352",
                   "--capture-frame", "0", "--screenshot", str(capture)], "gg4e08:000a", True)
            header, _, pixels = capture.read_bytes().partition(b"\n255\n")
            assert header == f"P6\n{width} 352".encode() and len(pixels) == width*352*3
            gap = max(16, ceil(96*min(width/640, 352/480))) if projected else 16
            span = min(286, (width-48-gap)//2)
            row = pixels[width*3*32:width*3*33]
            for x, rgb in ((24, (255, 100, 70)), (width-24-span, (100, 170, 255))):
                assert row[3*x:3*(x+span)] == bytes(rgb)*span, (width, x)
                assert row[3*(x-1):3*x] != bytes(rgb) and row[3*(x+span):3*(x+span+1)] != bytes(rgb)
                assert any(b"\xff\xff\xff" in pixels[3*(width*y+x):3*(width*y+x+span)] for y in range(24))
        print("Battle HUD: separate gauges and HP labels passed at four widths")


def check_reticle(ordinary, practice):
    # The demo strafes on ticks 3-5 before pressing B on tick 7. At 145
    # units this moves practice Sasuke just outside the inclusive cutoff.
    cases = (
        (ordinary, "0000", 120, 0, "basic-shot", False),
        (ordinary, "000a", 120, 8, "basic-shot", False),
        (ordinary, "0001", None, 0, "opening-slash", True),
        (practice, "000a", 145, 0, "shuriken-test", True),
        (practice, "000a", 145, 8, "shuriken-test", False),
        (practice, "000a", 146, 0, "shuriken-test", False),
        (practice, "000a", 120, 8, "close-b-test", True),
    )
    with TemporaryDirectory() as directory:
        for n, (root, model, distance, frame, move, spikes) in enumerate(cases):
            ident = f"gg4e08:{model}"
            capture = Path(directory)/f"ring-{n}.ppm"
            args = [ident, "--size", "960", "720", "--benchmark-battle",
                    "--capture-frame", str(frame), "--screenshot", str(capture)]
            if distance is not None:
                args.extend(["--package-battle-distance", str(distance)])
            log = launch(root, "show-attacks.sh", args, ident, True, frames=10)
            assert f"tick=7 actor=0 move={move} event=start " in log, (ident, log[-1000:])
            header, _, pixels = capture.read_bytes().partition(b"\n255\n")
            assert header == b"P6\n960 720" and len(pixels) == 960*720*3

            def red(x, y, tolerance):
                i = 3*(960*y+x)
                return all(abs(pixels[i+k]-v) <= tolerance for k, v in enumerate((255, 44, 0)))

            # Locate the opaque gear independently of the camera and model.
            gear = [(x, y) for y in range(240, 590) for x in range(310, 650)
                    if pixels[3*(960*y+x):3*(960*y+x+1)] == b"\xff,\x00"]
            assert len(gear) > 1300, (n, len(gear))
            cx, cy = ((min(axis)+max(axis))/2 for axis in zip(*gear))

            def sample(angle, radius):
                a = radians(angle-(frame+1)*360/64)
                return red(round(cx+radius*cos(a)), round(cy+radius*sin(a)), 12)

            for angle in range(0, 360, 90):
                assert sample(angle, 62), (n, angle, "missing gear tooth")
                assert not sample(angle, 94), (n, angle, "spike over tooth")
                assert sample(angle+45, 94) == spikes, (n, angle, "between teeth")
    print("Battle reticle: four rotating teeth, interleaved melee spikes and B selection passed")


def check_stars(root):
    # Check the rendered pixels, including the two thin layers. Allow a
    # few codes for blending and framebuffer quantization.
    with TemporaryDirectory() as directory:
        for ident in ("gg4e08:0000", "gg4e08:000a"):
            rules = (root/"borgs"/ident.replace(":", "-")/"gameplay.txt").read_bytes()
            legacy_red = ident.endswith("0000") and b"projectile-team-material=" not in rules
            outer, inner = ((255, 0, 102), (255, 255, 102)) if legacy_red else ((0, 75, 255), (0, 255, 255))
            widths = []
            for sample in (17, 18):
                capture = Path(directory)/f"{ident[-4:]}-{sample}.ppm"
                log = launch(root, "show-attacks.sh", [ident, "--size", "1280", "896", "--benchmark-battle",
                             "--capture-frame", str(sample), "--screenshot", str(capture)], ident, True)
                assert re.findall(r"projectile-record: round=0 tick=(\d+) draws=3\b", log)[0] == "16"
                assert f"projectile-record: round=0 tick={sample+1} draws=3" in log
                _, _, pixels = capture.read_bytes().partition(b"\n255\n")
                def layer(colour):
                    return [x for y in range(435, 590) for x in range(480, 850)
                            if all(abs(pixels[(1280*y+x)*3+k]-c) <= 4 for k, c in enumerate(colour))]
                edge = layer(outer)
                assert len(edge)>800 and len(layer(inner))>200 and len(layer((255,255,255)))>300, (ident, sample)
                widths.append(max(edge)-min(edge))
            assert widths[0]>200 and widths[0]-widths[1]>25, (ident,widths)
            print(f"{ident}: three coloured star layers, consecutive projected widths {widths}")


def launch(root, script, args, start, opengl, frames=120):
    result = run([root/script, *args, "--frames", str(frames), "--no-audio",
                  *([] if opengl else ["--headless"])],
                 env=dict(os.environ, GF_DEMO_BORG=start), capture_output=True, text=True, timeout=60)
    log = result.stderr+result.stdout
    assert result.returncode == 0 and "refused" not in log and "rejected=0 " in log, log[-3000:]
    assert ("backend=opengl" if opengl else "backend=headless") in log, log[:500]
    return log


def walk_trace(root, start, opengl):
    log = launch(root, "show-attacks.sh", [start, "--exercise-walk-stop"], start, opengl)
    trace = [line for line in log.splitlines() if "borg-walk:" in line]
    samples = [dict(re.findall(r"(\w+)=(\S+)", line)) for line in trace]
    assert [int(s["tick"]) for s in samples] == list(range(3, 121)), start
    rows = {int(s["tick"]): s for s in samples}
    return trace, rows


def sweep_stops(root):
    checked = 0
    for profile in sorted((root/"borgs").glob("gg4e08-*/gameplay.txt")):
        rules = profile.read_text().splitlines()
        if not (any(r.startswith("ground-walk=") and r.endswith("|clear") for r in rules)
                and any(r.startswith("walk-stop=") for r in rules)):
            continue
        start = profile.parent.name.replace("-", ":")
        assert "walk-stick=30" in rules, start
        _, rows = walk_trace(root, start, False)
        for first, last in ((20, 20), (25, 38), (53, 53), (77, 90), (95, 120)):
            for tick in range(first, last+1):
                s = rows[tick]
                assert s["state"] == "idle" and int(s["visit"]) == tick-first, (start, s)
                assert s["position"] == rows[first-1]["position"], (start, s)
            if last < 120:
                s = rows[last+1]
                assert s["state"] == "walk" and s["visit"] == "0", (start, s)
                assert s["position"] == rows[last]["position"], (start, s)
        checked += 1
    assert checked == 101, checked
    print(f"{checked} clear-stop profiles passed five releases and four restarts each")


def check_walk(root, start, opengl):
    trace, rows = walk_trace(root, start, opengl)
    assert all(s["position"] == s["root"] for s in rows.values())

    def velocity(tick):
        return tuple(map(float, rows[tick]["velocity"].split(",")))

    # The first two releases leave a live, sub-threshold controller axis.
    # The next three are keyboard-only. The follow camera may still settle.
    for first, last in ((20, 20), (25, 38), (53, 53), (77, 90), (95, 120)):
        for tick in range(first, last+1):
            s = rows[tick]
            n = tick-first
            assert s["raw"] == ("0,-9000" if first < 39 else "0,0"), s
            assert s["stick"] == ("0,-19" if first < 39 else "0,0") and s["dpad"] == "0,0", s
            assert s["state"] == "idle" and int(s["visit"]) == n, s
            assert float(s["speed"]) == 0 and velocity(tick) == (0, 0), s
            assert s["position"] == rows[first-1]["position"], s
            assert int(s["sample"]) == n-int(n >= 10), s
            assert abs(float(s["previous"])-max(0, (10-n)/11)) < 1e-6, s
    for tick, entry in ((3, 10), (21, 10), (39, 10), (54, 8), (91, 9)):
        s = rows[tick]
        assert s["state"] == "walk" and s["visit"] == s["sample"] == "0", s
        assert float(s["previous"]) > .9 and float(s["speed"]) == entry, s
        assert velocity(tick) == (0, 0) and abs(hypot(*velocity(tick+1))-entry) < .001, s
        if tick > 3:
            assert s["position"] == rows[tick-1]["position"], s
    assert rows[21]["raw"] == "0,-20000" and rows[39]["dpad"] == "0,-1"
    assert all(abs(hypot(*velocity(t))-12) < .001 for t in (19, 52, 76))
    assert sum(a*b for a, b in zip(velocity(52), velocity(55))) < 0
    return trace


def check(root, practice, start, target, opengl):
    log = launch(root, "play.sh", ["--demo-battle-pick", target], start, opengl)
    assert f"players={214 if practice else 200} " in log, log
    assert f"active id={target} variant=normal (new round)" in log, log
    assert re.findall(r"slot=0 id=(\S+) variant=normal moves=2 .* unresolved=0", log) == [start, target], log
    assert log.count("slot=1 id=test:target ") == log.count("actors=2 restarts=0") == 2, log
    # This comparison requires a real draw for every body sample, even on
    # slow displays. The walk comparison above uses normal paced playback.
    log = launch(root, "show-attacks.sh", [start, *(["--benchmark-battle"] if opengl else [])], start, opengl)
    trace = [line for line in log.splitlines() if "borg-api:" in line or "borg-body:" in line]
    assert "borg-parts: round=0 tick=1 actor=0 draws=6" in log
    assert re.search(r"projectile-record: round=0 tick=\d+ draws=3\b",log)
    assert "frames=120 actors=2 restarts=1 moved=1 airborne=1" in log, log[-500:]
    if practice and start.endswith("000a"):
        assert "move=shuriken-test event=hit " in log and "move=ninja-bomb " not in log, log[-500:]
    else:
        assert "move=basic-shot event=hit " in log, log[-500:]
        assert "move=ninja-bomb event=debit frame=22 " in log, log[-500:]
        draws = {int(t): int(n) for t, n in re.findall(
            r"borg-parts: round=0 tick=(\d+) actor=0 draws=(\d+)", log)}
        # Grounded X is admitted on tick 42. The two extra draws disappear
        # on the same tick as the debit and independent projectile launch.
        for frame in range(24):
            assert draws[42+frame] == (8 if 10 <= frame <= 21 else 6), (start, frame, draws)
        assert re.search(r"projectile-record: round=0 tick=\d+ draws=2\b",log)
        assert log.count("move=ninja-bomb event=hit ") == 2, log[-500:]
    return trace + check_walk(root, start, opengl)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("ordinary", type=Path)
    parser.add_argument("practice", type=Path)
    parser.add_argument("--opengl", action="store_true")
    parser.add_argument("--sweep-stops", action="store_true", help="check all ordinary clear-stop blends headlessly")
    args = parser.parse_args()
    if args.opengl:
        check_reticle(args.ordinary, args.practice)
        check_hud(args.ordinary)
        check_stars(args.ordinary)
    for practice, root in enumerate((args.ordinary, args.practice)):
        for start, target in (("gg4e08:000a", "gg4e08:0000"), ("gg4e08:0000", "gg4e08:000a")):
            trace = check(root, practice, start, target, False)
            if args.opengl:
                assert trace == check(root, practice, start, target, True), (root, start)
            print(f"{root.name}: {start} -> {target}, {len(trace)} attack, body and walk trace rows passed")
    if args.sweep_stops:
        sweep_stops(args.ordinary)
