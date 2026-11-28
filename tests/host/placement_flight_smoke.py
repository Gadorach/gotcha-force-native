"""Exercise authored flight with a disposable installed Time Bomber."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art, swept=False):
    binary, packages, art = (p.resolve(strict=True) for p in (binary, packages, art))
    with TemporaryDirectory(prefix="gf-placement-flight-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)
        for model in ("gg4e08-0106", "gg4e08-0807"):
            copytree(packages / model, root / "borgs" / model)
        profile = root / "borgs/gg4e08-0106/gameplay.txt"
        original = profile.read_bytes()
        assert b"placement-flight" not in original and b"placement-terminal-area" not in original
        command = (binary, "--headless", "--no-audio", "--battle-mvp-assets", art, "--battle-borg", "gg4e08:0106",
                   "--borg-variant", "normal", "--against-borg", "gg4e08:0807", "--against-variant", "normal",
                   "--package-battle-distance", "900", "--demo-package-battle", "--trace-package-battle", "--frames", "80")
        traces = []
        for enabled, shape in [(False, False), (True, False)] + ([(True, True)] if swept else []):
            row = b"placement-flight=parent|speed-first-bob-v1|0.1|4096|384|40|150|0.125\n" if enabled else b""
            if shape:
                row += b"placement-shape=parent|swept-sphere-v1|0.5\n"
            profile.write_bytes(original + row)
            proc = run(command, cwd=root, capture_output=True, text=True, timeout=30)
            assert proc.returncode == 0, proc.stderr
            events = [(int(t), kind, int(obj), int(value)) for t, kind, obj, value in re.findall(
                r"borg-api: round=0 tick=(\d+) actor=0 move=\S+ event=([\w-]+) frame=\d+ object=(\d+) recipient=\d+ value=(\d+)",
                proc.stderr)]
            published = [(t, obj) for t, kind, obj, _ in events if kind == "placement-published"]
            assert len(published) == 1, events
            tick, carrier = published[0]
            stops = [e for e in events if e[1] == "placement-flight-stopped"]
            assert stops == ([(tick+51, "placement-flight-stopped", carrier, 4096)] if enabled else []), events
            changes = [(t-tick, obj, kind) for t, event, obj, kind in events if event == "placement-shape-changed"]
            if shape:
                assert len(changes) >= 3 and changes[0] == (1, carrier, 2) and changes[2] == (52, carrier, 2), events
                assert 44 <= changes[1][0] <= 46 and changes[1][1:] == (carrier, 0), events
                assert all(obj == carrier and kind == (2 if i % 2 == 0 else 0) for i, (_, obj, kind) in enumerate(changes)), events
            else:
                assert not changes, events
            assert not any(kind in ("placement-flight-floor-refused", "placement-closed", "placement-area-requested", "stock-returned")
                           for _, kind, _, _ in events), events
            traces.append([e for e in events if e[1] not in ("placement-flight-stopped", "placement-shape-changed")])
        assert all(t == traces[0] for t in traces), traces


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--swept", action="store_true")
    opts = parser.parse_args()
    smoke(opts.binary, opts.packages, opts.art, opts.swept)
    label = "stop and sphere/capsule transitions" if opts.swept else "one stop with explicit phase"
    print(f"Authored installed flight: {label}, old package trace otherwise unchanged PASS")
