"""Verify authored self-area contact on an installed Time Bomber rig."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory


def smoke(binary, packages, art, pose_receivers=False):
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
        friendly = b"placement-terminal-area-friendly=parent|4|0\n"
        cases = ((b"", False, False), (friendly, True, False))
        if pose_receivers:
            # Tau is present but far away. Give it a real receiver so only
            # the deliberately missing self profile reports a refusal.
            foe = root / "borgs/gg4e08-0807/gameplay.txt"
            foe.write_bytes(foe.read_bytes() + b"area-receiver-sphere=0|0|0|0|20|0\n")
            query = friendly + b"placement-terminal-area-body=parent|pose-v1\n"
            cases = (
                (friendly, True, False), (query, False, True),
                (query + b"area-receiver-capsule=0|-50|430|0|50|430|0|10|900\n", False, False),
                (query + b"area-receiver-capsule=0|0|-60|0|0|150|0|65|0\n", True, False),
                (query + b"area-receiver-sphere=0|0|0|0|110|0\n", True, False),
            )
        controls = []
        for rows, hit, refused in cases:
            profile.write_bytes(base + rows)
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
            assert hits == ([(tick, area, 0, 4)] if hit else []), events
            refusals = [(t, obj, receiver, value) for t, kind, obj, receiver, value in events
                        if kind == "placement-area-receiver-refused"]
            assert refusals == ([(tick, area, 0, 1), (tick + 1, area, 0, 1)] if refused else []), events
            assert not [e for e in events if e[1] in ("placement-area-hit", "blast-triggered")], events
            assert f"shots=2 hits={int(hit)}" in p.stderr, p.stderr
            controls.append([e for e in events if e[1] not in ("hit", "placement-area-receiver-refused")])
        assert all(trace == controls[0] for trace in controls), controls


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("binary", "packages", "art"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--pose-receivers", action="store_true")
    opts = parser.parse_args()
    smoke(opts.binary, opts.packages, opts.art, opts.pose_receivers)
    if opts.pose_receivers:
        print("Authored Time self-area: current-rig sphere/capsule hits, broad miss and missing receiver refusal PASS")
    else:
        print("Authored Time self-area: four received HP on first publication, no placement hit or return change PASS")
