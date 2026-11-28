"""Play an extracted normal Bomber B policy in the shared desktop battle."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art, control=None, remote=False):
    binary, packages, art = (p.resolve(strict=True) for p in (binary, packages, art))
    if control is not None:
        control = control.resolve(strict=True)
    borg = "0107" if remote else "0106"
    first_remaining, first_bones = ("7", "1025") if remote else ("9", "2049")
    with TemporaryDirectory(prefix="gf-bomber-placement-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)
        for model in (f"gg4e08-{borg}", "gg4e08-0807"):
            copytree(packages / model, root / "borgs" / model)
        cmd = (binary, "--headless", "--no-audio", "--battle-mvp-assets", art,
               "--battle-borg", f"gg4e08:{borg}", "--borg-variant", "normal",
               "--against-borg", "gg4e08:0807", "--against-variant", "normal",
               "--demo-package-battle", "--trace-package-battle", "--frames", "28")
        for distance in (100, 900):
            p = run((*cmd, "--package-battle-distance", str(distance)), cwd=root, capture_output=True, text=True, timeout=30)
            assert p.returncode == 0, p.stderr
            log = p.stderr
            rows = re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=(\S+) event=([\w-]+) "
                              r"frame=\d+ object=(\d+) recipient=\d+ value=(\d+)", log)
            moves = [r for r in rows if r[2] == "start"]
            assert len(moves) == 1 and moves[0][1] == "set-bomb", rows
            assert [r for r in rows if r[2].startswith("placement-cooldown-")] == [
                (moves[0][0], "set-bomb", "placement-cooldown-armed", "0", "5")
            ], rows
            assert "move=opening-slash" not in log and "blast-trigger" not in log, log
            ordered = [r for r in rows if r[2] in ("debit", "placement-pose-launch", "emit", "placement-published")]
            assert [r[2] for r in ordered] == ["debit", "placement-pose-launch", "emit", "placement-published"], rows
            assert all(r[0] == ordered[0][0] for r in ordered), rows
            assert int(ordered[0][0]) == int(moves[0][0]) + 1, rows
            assert ordered[0][3:] == ("0", first_remaining) and ordered[1][3:] == ("1", first_bones), rows
            assert ordered[2][3:] == ("1", "1") and ordered[3][3:] == ("1", "1"), rows
            if distance == 900:
                # In the isolated far case the accepted parent has not
                # contacted a body. Shared rendering submits its record.
                assert re.search(rf"projectile-record: round=0 tick={ordered[0][0]} draws=[1-9]\d*", log), log
                assert "shots=1 hits=0" in log, log
        if control is not None:
            ordinary = root / "control"
            for model in (f"gg4e08-{borg}", "gg4e08-0807"):
                copytree(control / model, ordinary / "borgs" / model)
            p = run((*cmd, "--package-battle-distance", "100"), cwd=ordinary,
                    capture_output=True, text=True, timeout=30)
            assert p.returncode == 0 and "actor=0 move=opening-slash event=start" in p.stderr, p.stderr
            assert "placement-pose-launch" not in p.stderr and "move=set-bomb" not in p.stderr, p.stderr
            assert "placement-cooldown-" not in p.stderr, p.stderr


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        cli.add_argument(name, type=Path)
    cli.add_argument("--control", type=Path, help="matching extraction without the placement flag")
    cli.add_argument("--remote", action="store_true", help="test normal Remote instead of normal Time Bomber")
    args = cli.parse_args()
    smoke(args.binary, args.packages, args.art, args.control, args.remote)
    print(f"Installed {'Remote' if args.remote else 'Time'} Bomber B: cooldown, paid marker, held B and record draw PASS")
