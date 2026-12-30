"""Compare visible real-time battles with deterministic offline visits (OpenGL)."""
from argparse import ArgumentParser
from pathlib import Path
import re
from subprocess import run
from tempfile import TemporaryDirectory
from time import monotonic

from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


def check(binary, root, split, size):
    args = [binary, "--battle-roster", "split.roster" if split else "solo.roster",
            "--size", *map(str, size), "--no-audio", "--trace-package-battle"]
    if split:
        args.append("--split-battle")
    demo = ["--demo-package-battle", "--continuous-battle-demo"]

    def battle(mode, *flags):
        start = monotonic()
        result = run([*args, *flags], cwd=root, text=True, capture_output=True, timeout=45)
        elapsed = monotonic() - start
        log = result.stderr
        assert not result.returncode, log[-1800:]
        match = re.search(rf"battle-clock: mode={mode} hz=60 presents=(\d+) tick=(\d+) dropped=(\d+)", log)
        assert match, log[-1600:]
        presents, tick, dropped = map(int, match.groups())
        assert tick == 120 and not dropped, (mode, match.group(), log[-1200:])
        if mode in ("live", "scripted"):
            assert elapsed >= 1.99, elapsed
        else:
            assert presents == 120, presents
        rows = [line for line in log.splitlines() if any(tag in line for tag in
                ("borg-cpu:", "borg-api:", "borg-motion:", "borg-roster-", "borg-aim-cycle:"))]
        assert any("borg-roster-state:" in line for line in rows)
        return presents, rows

    _, reference = battle("headless", *demo, "--frames", "120", "--headless")
    # A slow display can present fewer than 116 frames. Capture by script
    # sample even if that sample falls in the middle of a catch-up batch.
    with TemporaryDirectory(prefix="gf-clock-images-") as images:
        expected = Path(images) / "benchmark.ppm"
        actual = Path(images) / "scripted.ppm"
        capture = ["--capture-frame", "115", "--screenshot"]
        _, benchmark = battle("benchmark", *demo, "--frames", "120", "--benchmark-battle", *capture, expected)
        presents, playback = battle("scripted", *demo, "--seconds", "2", *capture, actual)
        assert expected.stat().st_size and expected.read_bytes() == actual.read_bytes(), "sample 115 differs"
    assert reference == benchmark == playback
    live, _ = battle("live", "--seconds", "2")
    print(f"{'split' if split else 'solo'}: 120 ticks in two seconds, "
          f"{presents} scripted and {live} live presents; {len(reference)} matching replay rows and identical sample 115")
    for invalid in (["--frames", "10"], demo, [*demo, "--frames", "10", "--seconds", "2"],
                    [*demo, "--frames", "10", "--headless"]):
        result = run([*args, "--benchmark-battle", *invalid], cwd=root, capture_output=True, timeout=15)
        assert result.returncode != 0


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--workshop", type=Path, help="existing solo.roster and split.roster fixture")
    parser.add_argument("--size", type=int, nargs=2, default=(640, 448))
    options = parser.parse_args()
    binary = options.binary.resolve(strict=True)
    with TemporaryDirectory(prefix="gf-clock-") as scratch:
        root = options.workshop or Path(scratch) / "content"
        if not options.workshop:
            prepare(root)
            prepare_stage(root)
            for name, locals_count in (("solo", 1), ("split", 2)):
                (root / f"{name}.roster").write_text(
                    f"GFROSTER 1\nlocals={locals_count}\nstage=example:workshop\n"
                    "fighter=0|example:flight-stick|normal|west\n"
                    "fighter=1|example:jump-stick|normal|east\n"
                    "fighter=0|example:jump-stick|normal|west-outer\n"
                    "fighter=1|example:flight-stick|normal|east-outer\n")
        for split in (False, True):
            check(binary, root, split, options.size)


if __name__ == "__main__":
    main()
