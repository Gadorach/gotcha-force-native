"""Exercise authored terminal areas on both installed Bomber rigs without editing the source packages."""
from argparse import ArgumentParser
from collections import Counter
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art, scaled=False):
    binary, packages, art = (p.resolve(strict=True) for p in (binary, packages, art))
    with TemporaryDirectory(prefix="gf-placement-area-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        for model, trigger, count in (("0106", "expiry", 1), ("0107", "command", 2)):
            root = Path(scratch) / model
            folder = f"gg4e08-{model}"
            for package in (folder, "gg4e08-0807"):
                copytree(packages / package, root / "borgs" / package)
            profile = root / "borgs" / folder / "gameplay.txt"
            base = profile.read_bytes()
            assert b"placement-terminal-area" not in base and b"release=set-bomb|1|placement-stock|1|parent\n" in base
            if trigger == "expiry":
                # Short authored countdown, not a retail lifetime replay.
                old = b"projectile=parent|orb|1|5|0|0|0|20|180|30|ignore-floor\n"
                assert base.count(old) == 1
                base = base.replace(old, old.replace(b"|180|", b"|3|"))
            else:
                assert b"placement-command=x|placement-stock|parent|first-placed-v1\n" in base
            if scaled:
                rows = (f"placement-terminal-area-scaled=parent|{trigger}|310|0.01|0.1|1.25|16|5\n"
                        "placement-terminal-area-tail=parent|33\n")
                queries, return_delay, frames = 16, 33, 78
            else:
                rows = f"placement-terminal-area=parent|{trigger}|24|12|60|2|5\n"
                queries, return_delay, frames = 2, 1, 30
            profile.write_bytes(base + rows.encode("ascii"))
            cmd = (binary, "--headless", "--no-audio", "--battle-mvp-assets", art,
                   "--battle-borg", f"gg4e08:{model}", "--borg-variant", "normal",
                   "--against-borg", "gg4e08:0807", "--against-variant", "normal",
                   "--package-battle-distance", "900", "--demo-package-battle", "--trace-package-battle", "--frames", str(frames))
            p = run(cmd, cwd=root, capture_output=True, text=True, timeout=30)
            assert p.returncode == 0, p.stderr
            log = p.stderr
            rows = [(int(tick), event, int(obj)) for tick, event, obj in re.findall(
                r"borg-api: round=0 tick=(\d+) actor=0 move=\S+ event=([\w-]+) frame=\d+ object=(\d+)", log)]

            def select(kind):
                return [(t, obj) for t, event, obj in rows if event == kind]

            requests = select("placement-area-requested")
            allocations = select("placement-area-allocated")
            assert len(requests) == len(allocations) == count, rows
            if trigger == "expiry":
                assert requests == [(t+3, parent) for t, parent in select("placement-published")], rows
            else:
                assert requests == select("placement-command"), rows
            assert select("placement-area-bound") == allocations, rows
            visible = Counter()
            for (t, parent), (allocated, child) in zip(requests, allocations, strict=True):
                assert allocated == t and child != parent, rows
                assert [(tick, event) for tick, event, obj in rows if obj == child] == [
                    (t, "placement-area-allocated"), (t, "placement-area-bound"),
                    (t+1, "placement-area-published"), (t+queries+1, "placement-area-closed"),
                    (t+queries+1+return_delay, "placement-area-retired")
                ], rows
                assert [(tick, event) for tick, event, obj in rows if obj == parent and event in (
                    "placement-area-requested", "placement-closed", "stock-returned", "retire"
                )] == [(t, "placement-area-requested"), (t, "placement-closed"),
                       (t+1, "stock-returned"), (t+2, "retire")], rows
                visible.update(range(t+1, t+queries+1))
            draws = re.findall(r"placement-area-draw: round=0 tick=(\d+) areas=(\d+)", log)
            assert draws == [(str(t), str(n)) for t, n in sorted(visible.items())], log
            assert not select("placement-area-refused") and not select("blast-triggered") and f"shots={2*count} hits=0" in log, log


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        cli.add_argument(name, type=Path)
    cli.add_argument("--scaled", action="store_true", help="exercise scale-first growth and a 33-visit inert tail")
    args = cli.parse_args()
    smoke(args.binary, args.packages, args.art, args.scaled)
    print(f"Authored {'scaled/tail' if args.scaled else 'linear'} expiry and command areas: next-visit draw and separate returns PASS")
