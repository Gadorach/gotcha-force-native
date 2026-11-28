"""Use the real pad mapping and installed rig for an authored or extracted X command."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


X_CLOSE_ROW = b"placement-command=x|placement-stock|parent|first-placed-v1\n"


def smoke(binary, packages, art, control=None):
    binary, packages, art = (p.resolve(strict=True) for p in (binary, packages, art))
    if control is not None:
        control = control.resolve(strict=True)
    with TemporaryDirectory(prefix="gf-placement-command-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)

        def install(source, where):
            for model in ("gg4e08-0107", "gg4e08-0807"):
                copytree(source / model, where / "borgs" / model)
            return where / "borgs/gg4e08-0107/gameplay.txt"

        gameplay = install(packages, root)
        control_root = root / "control" if control is not None else root
        base = install(control, control_root).read_bytes() if control is not None else gameplay.read_bytes()
        assert b"release=set-bomb|1|placement-stock|1|parent\n" in base and b"placement-command=" not in base
        cmd = (binary, "--headless", "--no-audio", "--battle-mvp-assets", art,
               "--battle-borg", "gg4e08:0107", "--borg-variant", "normal",
               "--against-borg", "gg4e08:0807", "--against-variant", "normal",
               "--package-battle-distance", "900", "--demo-package-battle", "--trace-package-battle")

        def trace(where, frames):
            p = run((*cmd, "--frames", str(frames)), cwd=where, capture_output=True, text=True, timeout=30)
            assert p.returncode == 0, p.stderr
            return p.stderr

        # The ordinary demo presses X at frame 41 while the B-only
        # carrier is still live; the package must ignore it.
        baseline = trace(control_root, 46)
        assert "placement-command" not in baseline and "placement-closed" not in baseline and "shots=1 hits=0" in baseline, baseline
        if control is None:
            gameplay.write_bytes(base + X_CLOSE_ROW)
        else:
            assert gameplay.read_bytes() == base + X_CLOSE_ROW, "generated package must already contain exactly the close-only row"
        log = trace(root, 28)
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
    cli.add_argument("--control", type=Path, help="matched B-only extraction; use the generated command package as-is")
    args = cli.parse_args()
    smoke(args.binary, args.packages, args.art, args.control)
    print(f"{'Extracted' if args.control else 'Authored'} Remote command: B-only control, fresh X, ordered returns and no child PASS")
