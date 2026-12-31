"""Check prior/current target publications and isolate the cockpit's anchor change."""
from argparse import ArgumentParser
from collections import Counter
from hashlib import sha256
import json
from math import dist
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


def samples(log):
    return [dict(re.findall(r"(\w+)=(\S+)", line)) for line in log.splitlines() if "borg-target:" in line]


def sweep(picker):
    counts = Counter()
    total = 0
    for path in sorted((picker/"borgs").glob("gg4e08-*/gameplay.txt")):
        rules = path.read_bytes()
        if b"target-anchor=" not in rules:
            continue
        data = json.loads((path.parent/"source-index.json").read_bytes())
        ident, anchor = data["id"], data["target_anchor"]
        assert sha256(rules).hexdigest() == data["asset_sha256"]["gameplay.txt"]
        result = run([picker/"show-attacks.sh", ident, "--frames", "24", "--continuous-battle-demo",
                      "--headless", "--no-audio", "--size", "640", "448"],
                     capture_output=True, text=True, timeout=45)
        log = result.stdout+result.stderr
        assert not result.returncode and "rejected=0 " in log, (ident, log[-1200:])
        rows = samples(log)
        assert [int(r["tick"]) for r in rows] == list(range(1, 25)), (ident, rows[-2:])
        for i, row in enumerate(rows):
            assert (row["actor"], row["target"], row["generation"]) == ("1", "0", "1")
            assert int(row["descriptor"]) == anchor["descriptor"] and row["melee"] == "0"
            if i:
                assert row["prepared"] == rows[i-1]["current"], (ident, i)
        total += len(rows)
        counts[anchor["shape"]] += 1
    assert counts == {0: 165, 1: 4, 2: 10}, counts
    print(f"{sum(counts.values())} target anchors: {total} visits, centre handoff matched")


def cockpit(native, picker):
    with TemporaryDirectory() as tmp:
        root = Path(tmp)/"content"
        prepare(root)
        stage = prepare_stage(root)
        with (stage/"stage.manifest").open("a", encoding="ascii") as stream:
            stream.write("spawn=first|0|0|-800\nspawn=second|0|0|-1400\nspawn=third|-1000|0|-1200\n")
        copytree(picker/"battle-hud", root/"battle-hud")
        for name in ("gg4e08-0000", "gg4e08-000a"):
            copytree(picker/"borgs"/name, root/"borgs"/name)
        (root/"pair.roster").write_text(
            "GFROSTER 1\nlocals=2\nstage=example:workshop\n"
            "fighter=0|gg4e08:0000|normal|first\nfighter=1|gg4e08:000a|normal|second\n"
            "fighter=0|example:flight-stick|normal|third\n", encoding="ascii")

        def play(label, frame=5):
            path = root/f"{label}.ppm"
            result = run([native, "--battle-roster", "pair.roster", "--split-battle", "--size", "960", "720",
                          "--demo-package-battle", "--continuous-battle-demo", "--trace-package-battle",
                          *(["--exercise-neutral-chain"] if preview else []),
                          "--benchmark-battle", "--no-audio", "--frames", str(frame+1),
                          "--capture-frame", str(frame), "--screenshot", path.name],
                         cwd=root, capture_output=True, text=True, timeout=45)
            log = result.stderr+result.stdout
            assert result.returncode == 0 and "backend=opengl" in log, log[-1200:]
            header, _, pixels = path.read_bytes().partition(b"\n255\n")
            assert header == b"P6\n960 720" and len(pixels) == 960*720*3
            traces = [line for line in log.splitlines() if any(tag in line for tag in
                      ("borg-body:", "borg-parts:", "borg-api:", "borg-roster-state:", "borg-cpu:"))]
            if frame == 17:
                shot, = [dict(re.findall(r"(\w+)=(\S+)", line)) for line in log.splitlines()
                         if "borg-throw:" in line and "actor=0 " in line]
                assert shot["retained"] == "1" and shot["shape"] == "8", shot
                aim, = [r for r in samples(log) if r["actor"] == "0" and r["tick"] == shot["tick"]]
                origin = tuple(map(float, shot["socket"].split(",")))
                velocity = tuple(map(float, shot["velocity"].split(",")))
                def expected(sample):
                    point = tuple(map(float, aim[sample].split(",")))
                    return tuple(40*(a-b)/dist(origin, point) for a, b in zip(point, origin))
                assert dist(velocity, expected("prepared")) < .00002, (shot, aim)
                assert dist(velocity, expected("current")) > .00002, (shot, aim)
                print(label, "retained socket launch", shot["velocity"])
            return pixels, traces, samples(log)

        rules = root/"borgs/gg4e08-000a/gameplay.txt"
        original = rules.read_bytes()
        preview = b"neutral-chain-preview=" in original
        row = b"target-anchor=7|3|0|1|0\n"
        assert original.count(row) == 1
        normal, trace, observations = play("normal")
        for owner in ("0", "1"):
            rows = [r for r in observations if r["actor"] == owner and r["target"] != "2"]
            assert rows and all(r["descriptor"] == "7" and r["melee"] == str(int(preview)) for r in rows), rows
        rules.write_bytes(original.replace(row, b"target-anchor=7|3|0|75|0\n"))
        raised, moved, _ = play("raised")
        half = len(normal)//2
        assert trace == moved and normal[:half] != raised[:half] and normal[half:] == raised[half:]
        (root/"battle-hud").rename(root/"disabled")
        hidden, _, _ = play("hidden")
        rules.write_bytes(original)
        assert play("hidden-control")[0] == hidden
        print("Moving only Sasuke's anchor changed P1's cockpit; P2, gameplay and HUD-free frames matched")
        if b"|retain\n" in original:
            if preview:
                manifest = stage/"stage.manifest"
                manifest.write_text(manifest.read_text().replace("second|0|0|-1400", "second|0|0|-1700"))
            play("normal-throw", 17)
            roster = root/"pair.roster"
            roster.write_text(roster.read_text().replace("000a", "temp").replace("0000", "000a").replace("temp", "0000"))
            play("sasuke-throw", 17)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("picker", type=Path)
    parser.add_argument("--opengl", type=Path, help="native executable for split-screen pixel controls")
    args = parser.parse_args()
    if args.opengl:
        cockpit(args.opengl.resolve(strict=True), args.picker)
    sweep(args.picker)
