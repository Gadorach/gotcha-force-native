"""Verify authored self-area contact on an installed Time Bomber rig."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art):
    binary, packages, art = (p.resolve(strict=True) for p in (binary, packages, art))
    with TemporaryDirectory(prefix="gf-area-friendly-",
                            dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)
        for name in ("gg4e08-0106", "gg4e08-0807"):
            copytree(packages / name, root / "borgs" / name)
        profile = root / "borgs/gg4e08-0106/gameplay.txt"
        original = profile.read_bytes()
        carrier = b"projectile=parent|orb|1|5|0|0|0|20|180|30|ignore-floor\n"
        assert original.count(carrier) == 1 and b"placement-terminal-area" not in original
        # Use an authored short timer in scratch; the actual normal package stays unchanged.
        base = original.replace(carrier, carrier.replace(b"|180|", b"|3|"))
        base += b"placement-terminal-area=parent|expiry|80|20|140|2|11\n"
        cmd = (binary, "--headless", "--no-audio", "--battle-mvp-assets", art,
               "--battle-borg", "gg4e08:0106", "--borg-variant", "normal",
               "--against-borg", "gg4e08:0807", "--against-variant", "normal",
               "--package-battle-distance", "900", "--demo-package-battle", "--trace-package-battle", "--frames", "28")
        controls = []
        for enabled in (False, True):
            row = b"placement-terminal-area-friendly=parent|4|0\n" if enabled else b""
            profile.write_bytes(base + row)
            p = run(cmd, cwd=root, capture_output=True, text=True, timeout=30)
            assert p.returncode == 0, p.stderr
            events = [(int(t), kind, int(obj), int(recipient), int(value))
                      for t, kind, obj, recipient, value in re.findall(
                r"borg-api: round=0 tick=(\d+) actor=0 move=\S+ event=([\w-]+) frame=\d+ object=(\d+) recipient=(\d+) value=(\d+)",
                p.stderr)]
            published = [(t, obj) for t, kind, obj, _, _ in events if kind == "placement-area-published"]
            assert len(published) == 1, events
            tick, area = published[0]
            hits = [(t, obj, receiver, value) for t, kind, obj, receiver, value in events if kind == "hit"]
            assert hits == ([(tick, area, 0, 4)] if enabled else []), events
            assert not [e for e in events if e[1] in ("placement-area-hit", "blast-triggered")], events
            assert f"shots=2 hits={int(enabled)}" in p.stderr, p.stderr
            controls.append([e for e in events if e[1] != "hit"])
        assert controls[0] == controls[1], controls


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        parser.add_argument(name, type=Path)
    opts = parser.parse_args()
    smoke(opts.binary, opts.packages, opts.art)
    print("Authored Time self-area: four received HP on first publication, no placement hit or return change PASS")
