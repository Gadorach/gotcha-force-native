"""Exercise authored flight with a disposable installed Time Bomber."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art):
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
        for enabled in (False, True):
            row = b"placement-flight=parent|speed-first-bob-v1|0.1|4096|384|40|150|0.125\n" if enabled else b""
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
            assert not any(kind in ("placement-flight-floor-refused", "placement-closed", "placement-area-requested", "stock-returned")
                           for _, kind, _, _ in events), events
            traces.append([e for e in events if e[1] != "placement-flight-stopped"])
        assert traces[0] == traces[1], traces


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        parser.add_argument(name, type=Path)
    opts = parser.parse_args()
    smoke(opts.binary, opts.packages, opts.art)
    print("Authored installed flight: one stop with explicit phase, old package trace otherwise unchanged PASS")
