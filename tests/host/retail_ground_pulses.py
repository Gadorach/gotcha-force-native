"""Compare matched ordinary movement packages with the ground-pulse option off/on."""
from argparse import ArgumentParser
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run
from tempfile import TemporaryDirectory


def play(root, ident, capture=None):
    args = [root/"show-attacks.sh", ident, "--frames", "150", "--exercise-battle-mobility",
            "--continuous-battle-demo", "--no-audio", "--size", "640", "448"]
    if capture:
        frame, path = capture
        args.extend(["--capture-frame", str(frame), "--screenshot", path])
    else:
        args.append("--headless")
    result = run(args, capture_output=True, text=True, timeout=45)
    log = result.stderr + result.stdout
    assert result.returncode == 0 and "rejected=0 " in log, (ident, log[-1500:])
    if capture:
        assert "backend=opengl" in log and path.read_bytes().startswith(b"P6\n640 448\n255\n")
    trace = [line for line in log.splitlines() if any(tag in line for tag in
             ("borg-motion:", "borg-api:", "battle-mobility:", "borg-body:", "borg-parts:"))]
    ticks = re.findall(r"borg-motion: round=0 tick=(\d+) ", log)
    assert list(map(int, ticks)) == list(range(1, 151)), (ident, ticks[-3:])
    draws = {int(tick): int(count) for tick, count in
             re.findall(r"impact-record: round=0 tick=(\d+) draws=(\d+)", log)}
    return trace, draws


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path, help="picker with the same attacks, no --ground-pulse-test")
    parser.add_argument("enabled", type=Path, help="matching picker with --ground-pulse-test")
    parser.add_argument("--opengl", action="store_true", help="also compare selected dash and landing frames")
    args = parser.parse_args()
    totals = Counter()
    for path in sorted((args.enabled/"borgs").glob("gg4e08-*/gameplay.txt")):
        old = args.baseline/"borgs"/path.parent.name/"gameplay.txt"
        rules = path.read_bytes()
        if old.read_bytes() == rules:
            continue
        info = json.loads((path.parent/"source-index.json").read_bytes())
        ident, proof = info["id"], info["ground_pulses"]
        assert not proof["retail_behavior_verified"] and proof["unit_rate"] and proof["native_movement"]
        trail = "trail" in proof
        assert proof["records"] == ([31, 32, 5, 69] if trail else [31, 32, 5]), ident
        assert trail == (b"ground-pulse-trail=dash|8|100|50\n" in rules), ident
        for name in ("gameplay.txt", "visual/impact.hsd", "visual/impact-split.hsd"):
            assert sha256((path.parent/name).read_bytes()).hexdigest() == info["asset_sha256"][name], ident
        assert old.read_bytes() == b"".join(line for line in rules.splitlines(True) if not line.startswith(
            (b"ground-pulse", b"impact-record-bank=", b"area-visual-split-bank="))), ident
        before, prior = play(args.baseline, ident)
        after, draws = play(args.enabled, ident)
        assert before == after and not prior, ident
        # Some moves reuse dash_ticks for a charge before the scripted dash.
        # No ordinary movement effects belong to those attack visits.
        assert min(draws, default=0) == 47 and 57 in draws, (ident, after[-1], draws)
        # Active dash starts one visit after the burst. A fresh kind-1
        # instance is visible alongside unchanged record 31.
        assert (draws.get(48, 0) > draws[47]) == trail, (ident, draws)
        landings = [int(re.search(r"tick=(\d+)", row)[1]) for row in after if "phase=landing " in row]
        if landings:
            assert landings[0] in draws, (ident, landings, draws)
            totals["landings"] += 1
        if args.opengl and ident in ("gg4e08:0002", "gg4e08:0004", "gg4e08:0615"):
            with TemporaryDirectory() as directory:
                for frame in (49, landings[0]+4):
                    images = []
                    for i, root in enumerate((args.baseline, args.enabled)):
                        path = Path(directory)/f"art-{i}-{frame}.ppm"
                        trace, _ = play(root, ident, (frame, path))
                        assert trace == before, (ident, frame)
                        images.append(path.read_bytes())
                    assert images[0] != images[1], (ident, frame)
                    totals["opengl_pairs"] += 1
        totals["profiles"] += 1
        totals["trails"] += trail
    assert totals["profiles"] == 117 and totals["trails"] == 74, totals
    print("Ordinary ground art: identical motion, body and action traces", dict(totals))


if __name__ == "__main__":
    main()
