"""Exercise an authored area-to-placement cascade on an installed Remote rig."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art):
    binary, packages, art = (p.resolve(strict=True) for p in (binary, packages, art))
    with TemporaryDirectory(prefix="gf-area-cascade-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)
        for name in ("gg4e08-0107", "gg4e08-0807"):
            copytree(packages / name, root / "borgs" / name)
        profile = root / "borgs/gg4e08-0107/gameplay.txt"
        base = profile.read_bytes()
        assert b"placement-terminal-area" not in base and b"placement-command=x|placement-stock|parent|first-placed-v1\n" in base
        profile.write_bytes(base +
            b"placement-terminal-area=parent|command-or-area-destroyed|200|25|300|3|5\n"
            b"placement-terminal-area-hit=parent|owned|4\n")
        cmd = (binary, "--headless", "--no-audio", "--battle-mvp-assets", art,
               "--battle-borg", "gg4e08:0107", "--borg-variant", "normal",
               "--against-borg", "gg4e08:0807", "--against-variant", "normal",
               "--package-battle-distance", "900", "--demo-package-battle", "--trace-package-battle", "--frames", "32")
        p = run(cmd, cwd=root, capture_output=True, text=True, timeout=30)
        assert p.returncode == 0, p.stderr
        log = p.stderr
        events = [(int(t), k, int(obj), int(value), int(src or 0)) for t, k, obj, value, src in re.findall(
            r"borg-api: round=0 tick=(\d+) actor=0 move=\S+ event=([\w-]+) frame=\d+ object=(\d+) "
            r"recipient=\d+ value=(\d+)(?: source=(\d+))?", log)]

        def select(kind):
            return [(t, obj, value, source) for t, k, obj, value, source in events if k == kind]

        births = select("placement-published")
        allocations = select("placement-area-allocated")
        assert len(births) == len(allocations) == 2 and [r[2] for r in select("debit")] == [7, 6], events
        first, sibling = (row[1] for row in births)
        t, area, *_ = allocations[0]
        sibling_closes, child, *_ = allocations[1]
        assert len({first, sibling, area, child}) == 4 and sibling_closes == t+2, events
        assert select("placement-area-hit") == [(t+1, sibling, 1, area)], events
        assert select("placement-area-requested") == [(t, first, 1, 0), (t+2, sibling, 2, 0)], events
        assert [(when, obj) for when, obj, _, _ in select("placement-closed")] == [(t, first), (t+2, sibling)], events
        assert select("stock-returned") == [(t+1, first, 7, 0), (t+3, sibling, 8, 0)], events
        assert [(when, obj) for when, obj, _, _ in select("retire")] == [(t+2, first), (t+4, sibling)], events
        assert [(when, obj) for when, obj, _, _ in select("placement-area-published")] == [(t+1, area), (t+3, child)], events
        assert [obj for _, obj, _, _ in select("placement-command")] == [first], events
        assert not select("hit") and not select("blast-triggered") and "shots=4 hits=0" in log, log


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        parser.add_argument(name, type=Path)
    opts = parser.parse_args()
    smoke(opts.binary, opts.packages, opts.art)
    print("Authored area-to-placement: actual object IDs, deferred zero-HP child, two parent returns and no body hit PASS")
