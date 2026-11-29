"""Drive generated recovery presets through the shared headless Battle Test."""
import argparse
from pathlib import Path
import re
from subprocess import run

from tools.extract.battle_recovery_presets import ANGELS, RIFLES
from tools.analyze.retail_projectile_continuation import TEAM_CALLS


def launch(root, *args):
    result = run([root/"play-recovery.sh", *args], capture_output=True, text=True, timeout=45)
    if result.returncode:
        raise ValueError(result.stderr)
    return result.stdout+result.stderr


def trial(root, preset, frames):
    return launch(root, preset+".roster", "--headless", "--no-audio", "--demo-package-battle",
                  "--trace-package-battle", "--frames", str(frames))


def rifle_hits(output, num):
    assert output.count("move=basic-shot event=debit ") == 1, output
    assert output.count("move=basic-shot event=socket-launch ") == num, output
    return [tuple(map(int, row)) for row in re.findall(
        r"round=0 tick=(\d+) actor=0 move=basic-shot event=hit frame=\d+ object=(\d+)"
        r" recipient=(\d+) value=(\d+)", output)]


def check(base, opted):
    for code, name in RIFLES.items():
        num = len(TEAM_CALLS[code])
        before = rifle_hits(trial(base, f"base-{name}-rifle-line", 50), num)
        after = rifle_hits(trial(opted, f"opt-{name}-rifle-line", 50), num)
        offset = rifle_hits(trial(opted, f"opt-{name}-rifle-offset", 50), num)
        assert len(before) == num and all(r[2] == 1 and r[3] > 0 for r in before), before
        assert len(after) == 2*num and before == [r for r in after if r[2] == 1] == offset, (before, after, offset)
        for first in before:
            later = [r for r in after if r[1] == first[1] and r[2] == 2]
            assert len(later) == 1 and later[0][0] > first[0] and later[0][3] == first[3], after
        print(f"{name}: one B debit, {num} carrier(s), aligned={len(after)} hits, offset={len(offset)}")
    for name in ANGELS.values():
        for root, mode, kind, expected in [(base, "base", "air-actions", "32"), (opted, "opt", "jumps", "3210")]:
            output = trial(root, f"{mode}-{name}-jump-points", 82)
            remaining = re.findall(rf"round=0 tick=\d+ actor=0 resource={kind} remaining=(\d)/3", output)
            assert "".join(remaining) == expected, output
        print(f"{name}: authored combined gauge and separate three-jump gauge both run")
    for root, mode in [(base, "base"), (opted, "opt")]:
        # Filename labels and stages come from the generated listing, then
        # the real browser selects/follows up on a neutral headless round.
        listing = launch(root, "--list")
        heights = {int(h) for h in re.findall(r"stage=example:drop-(\d+)", listing)}
        assert heights == {45, 50, 70, 100, 185}, listing
        first, second = f"{mode}-machine-red-drop-100.roster", f"{mode}-machine-red-drop-185.roster"
        output = launch(root, "--demo-roster-select", first, "--demo-roster-next", second,
                        "--headless", "--no-audio", "--frames", "45")
        assert f"roster-browser: returned {first}" in output and f"roster-browser: selected {second}" in output, output
        for height in sorted(heights):
            line = next(line for line in listing.splitlines() if f"stage=example:drop-{height} " in line)
            preset = line.split()[0]
            output = launch(root, preset, "--headless", "--no-audio", "--trace-package-battle", "--frames", "1")
            assert f"position=0.00,{height}.00,-115.00" in output, output
        print(f"{mode}: opened all five authored ledge stages")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("base", type=Path)
    parser.add_argument("opted", type=Path)
    args = parser.parse_args()
    check(args.base.resolve(strict=True), args.opted.resolve(strict=True))
