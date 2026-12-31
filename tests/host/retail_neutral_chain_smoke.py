"""Run the opt-in grounded B preview with real package banks in the Workshop."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


def rows(log, name, actor="0"):
    return [dict(re.findall(r"(\w+)=(\S+)", line)) for line in log.splitlines()
            if f"borg-{name}:" in line and f"actor={actor} " in line]


def exercise(native, source, opengl):
    with TemporaryDirectory() as tmp:
        root = Path(tmp)/"content"
        prepare(root)
        stage = prepare_stage(root)
        with (stage/"stage.manifest").open("a", encoding="ascii") as stream:
            stream.write("spawn=first|-400|0|-800\nspawn=second|-400|0|-640\nspawn=far|-400|0|-1660\n"
                         "spawn=wall|-400|0|280\nspawn=near|-400|0|120\nspawn=third|-1400|0|-1200\n"
                         "spawn=approach|-400|0|-1200\nspawn=long|-400|0|-600\nspawn=edge|-400|0|-405\n")
        copytree(source/"battle-hud", root/"battle-hud")
        for name in ("gg4e08-0000", "gg4e08-000a"):
            copytree(source/name, root/"borgs"/name)

        def play(a, b, first="first", second="second", frame=118, capture=False, restart=False):
            (root/"pair.roster").write_text(
                "GFROSTER 1\nlocals=2\nstage=example:workshop\n"
                f"fighter=0|gg4e08:{a}|normal|{first}\nfighter=1|gg4e08:{b}|normal|{second}\n"
                "fighter=0|example:flight-stick|normal|third\n", encoding="ascii")
            cmd = [native, "--battle-roster", "pair.roster", "--split-battle", "--size", "960", "720",
                   "--demo-package-battle", "--exercise-neutral-chain", "--continuous-battle-demo", "--trace-package-battle",
                   "--no-audio", "--frames", str(frame+1)]
            if capture:
                cmd += ["--benchmark-battle", "--capture-frame", str(frame), "--screenshot", "check.ppm"]
            else:
                cmd.append("--headless")
            if restart:
                cmd.remove("--continuous-battle-demo")
            result = run(cmd, cwd=root, capture_output=True, text=True, timeout=65)
            log = result.stderr+result.stdout
            assert result.returncode == 0, log[-1800:]
            if capture:
                assert "backend=opengl" in log
                header, _, pixels = (root/"check.ppm").read_bytes().partition(b"\n255\n")
                (root/"check.ppm").unlink()
                assert header == b"P6\n960 720" and len(pixels) == 960*720*3
                return log, pixels
            return log

        for a, b in (("0000", "000a"), ("000a", "0000")):
            log = play(a, b)
            chain, slashes = rows(log, "close"), rows(log, "slash")
            contacts = rows(log, "close-probe")
            bound = b"neutral-contacts-preview=" in (source/f"gg4e08-{a}/gameplay.txt").read_bytes()
            assert [int(r["visit"]) for r in chain] == list(range(81)), chain[-3:]
            assert [(r["visit"], r["hand"]) for r in chain if r["hand"]!="0"] == [("0", "2"), ("32", "3")]
            assert [int(r["visit"]) for r in chain if r["event"]=="1"] == [22, 45]
            assert [int(r["visit"]) for r in chain if r["burst"]=="1"] == [1, 32]
            assert all(r["retained"]=="1" for r in chain[:-1]) and chain[-1]["retained"]=="255"
            assert len(slashes)==48 and all(r["stage"]=="0" for r in slashes)
            assert sum(r["record"]=="15" for r in slashes)==28
            assert sum(r["record"]=="16" for r in slashes)==20
            if bound:
                assert [int(r["visit"]) for r in chain if r["registered"]=="1"] == [23,24,25,46,47,48,49]
                assert sum(r["registered"]=="1" for r in slashes)==28
                assert [(int(r["tick"])-7, int(r["token"]), int(r["row"]), int(r["descriptor"]))
                        for r in contacts] == [(22,1,4,13),(23,2,2,13),(45,3,4,12),(46,4,3,13)], contacts
                assert all(r["refused"]=="0" and r["target"]=="1" for r in contacts)
            else:
                assert not contacts
            print(a, "two swings, 81 visits, 48 slash samples,", len(contacts), "contact proposals")
            assert not rows(log, "throw")
            assert "actor=0 move=ninja-bomb event=start " in log
            far = play(a, b, second="far", frame=17)
            assert not rows(far, "close") and len(rows(far, "throw"))==1
            # Although planar distance is 795, the prepared shape is outside
            # the 800-unit XYZ cutoff. At 600, visit 12 is still approach.
            edge = play(a, b, "approach", "edge", frame=17)
            assert not rows(edge, "close") and len(rows(edge, "throw"))==1
            assert float(rows(edge, "target")[6]["distance"])>800
            long = play(a, b, "approach", "long", frame=90)
            assert len(rows(long, "close"))==75 and len(rows(long, "slash"))==24
            assert all(r["program"]=="0" for r in rows(long, "close"))
            wall = play(a, b, "wall", "near", frame=80)
            assert any(r["stage"]=="1" for r in rows(wall, "slash")), rows(wall, "close")[-1:]
            held = play(a, b, restart=True)
            for kind in ("close", "slash", "close-probe"):
                before, after = [[r | {"round":"0"} for r in rows(held, kind) if r["round"]==n] for n in ("0","1")]
                assert before==after[:len(before)], (kind, before[:1], after[:1])
                if kind=="close":
                    assert len(before)==40 and len(after)==65 and all(r["program"]=="0" for r in after)
                if kind=="close-probe" and bound:
                    assert [r["token"] for r in after]==["1","2"]
            if opengl:
                rendered, _ = play(a, b, frame=80, capture=True)
                assert rows(rendered, "close")==chain[:75] and rows(rendered, "slash")==slashes
                assert rows(rendered, "close-probe")==contacts
                # Move only the first child above both cameras. The HUD,
                # second fighter and poses must stay on the same timeline.
                rules = root/f"borgs/gg4e08-{a}/gameplay.txt"
                original = rules.read_bytes()
                cue = b"0000000042c800004248000041f00000"
                assert original.count(cue)==2
                for frame in (29, 44):
                    baseline, shown = play(a, b, frame=frame, capture=True)
                    rules.write_bytes(original.replace(cue, b"0000000044fa00004248000041f00000", 1))
                    control, hidden = play(a, b, frame=frame, capture=True)
                    rules.write_bytes(original)
                    assert rows(baseline, "close")==rows(control, "close")
                    half = len(shown)//2
                    changes = [sum(x!=y for x,y in zip(shown[k:k+half],hidden[k:k+half])) for k in (0,half)]
                    print(a, "frame", frame, "slash RGB differences in each view", changes)
                    assert min(changes)>100, changes


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("source", type=Path)
    parser.add_argument("--opengl", action="store_true")
    args = parser.parse_args()
    exercise(args.native.resolve(strict=True), args.source, args.opengl)
