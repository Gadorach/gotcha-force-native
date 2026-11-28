"""Use the real pad mapping and installed rig for a temporary authored X command."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art):
    binary, packages, art = (p.resolve(strict=True) for p in (binary, packages, art))
    with TemporaryDirectory(prefix="gf-placement-command-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)
        for model in ("gg4e08-0107", "gg4e08-0807"):
            copytree(packages / model, root / "borgs" / model)
        gameplay = root / "borgs/gg4e08-0107/gameplay.txt"
        base = gameplay.read_bytes()
        assert b"release=set-bomb|1|placement-stock|1|parent\n" in base and b"placement-command=" not in base
        cmd = (binary, "--headless", "--no-audio", "--battle-mvp-assets", art,
               "--battle-borg", "gg4e08:0107", "--borg-variant", "normal",
               "--against-borg", "gg4e08:0807", "--against-variant", "normal",
               "--package-battle-distance", "900", "--demo-package-battle", "--trace-package-battle", "--frames", "28")

        def trace():
            p = run(cmd, cwd=root, capture_output=True, text=True, timeout=30)
            assert p.returncode == 0, p.stderr
            return p.stderr

        control = trace()
        assert "placement-command" not in control and "shots=1 hits=0" in control, control
        gameplay.write_bytes(base + b"placement-command=x|placement-stock|parent|first-placed-v1\n")
        log = trace()
        rows = [(int(t), move, event, int(object_id), int(value)) for t, move, event, object_id, value in re.findall(
            r"borg-api: round=0 tick=(\d+) actor=0 move=(\S+) event=([\w-]+) frame=\d+ object=(\d+) recipient=\d+ value=(\d+)",
            log)]
        select = lambda event: [row for row in rows if row[2] == event]
        refusals = select("placement-command-refused")
        births = select("placement-published")
        accepted = select("placement-command")
        assert len(refusals) == 1 and refusals[0][3:] == (0, 3), rows
        assert [r[1] for r in select("start")] == ["set-bomb"] * 2, rows
        assert [r[4] for r in select("debit")] == [7, 6], rows
        assert [r[4] for r in select("placement-pose-launch")] == [1025, 2049], rows
        assert len(accepted) == len(births) == 2 and [r[3] for r in accepted] == [r[3] for r in births], rows
        assert refusals[0][0] < births[0][0] < births[1][0] < accepted[0][0] < accepted[1][0], rows
        assert [r[4] for r in accepted] == [6, 7], rows
        for t, _, _, parent, remaining in accepted:
            assert [(r[0], r[2]) for r in rows if r[3] == parent and
                    r[2] in ("placement-command", "placement-closed", "stock-returned", "retire")] == [
                (t, "placement-command"), (t, "placement-closed"), (t+1, "stock-returned"), (t+2, "retire")
            ], rows
            assert [r[4] for r in select("stock-returned") if r[3] == parent] == [remaining+1], rows
        assert not select("detonation") and not select("blast-triggered") and "shots=2 hits=0" in log, log


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        cli.add_argument(name, type=Path)
    args = cli.parse_args()
    smoke(args.binary, args.packages, args.art)
    print("Authored Remote command: real X edges, first placement, deferred stock/cell returns and no child PASS")
