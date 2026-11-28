"""Portable reserve Battle Test with authored fixtures and an optional installed roster."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


def melee(hp, cost, name, damage=12):
    return (f"GFBORG-GAMEPLAY 1\nvariant=normal\nhealth={hp}\nko-force-cost={cost}\n"
            "movement=grounded-v1|5|13|15\nrig-prefix=body.prefix\npose-profile=body.pose\n"
            "body-record=0\nidle=0:0\nwalk=0:1\nair=0:2\ndash=0:3\n"
            f"move={name}|b|10|grounded|24|0:4\nrange={name}|150\n"
            f"melee={name}|9|14|88|38|52|44|{damage}\n")


def fixture(root, installed):
    if installed:
        root.mkdir()
        # Installed package files remain read-only; use throwaway copies.
        (root / "borgs").mkdir()
        for name in ("gg4e08-0807", "gg4e08-0106"):
            copytree(installed / name, root / "borgs" / name)
        ids = ("gg4e08:0807", "gg4e08:0106")
    else:
        prepare(root)
        borgs = root / "borgs"
        copytree(borgs / "flight-stick", borgs / "reserve-stick")
        (borgs / "flight-stick/gameplay.txt").write_text(melee(24, 90, "opening-slash"))
        manifest = borgs / "reserve-stick/borg.manifest"
        manifest.write_text(manifest.read_text().replace("example:flight-stick", "example:reserve-stick")
                            .replace("Flight Stick", "Reserve Stick"))
        (borgs / "reserve-stick/gameplay.txt").write_text(melee(36, 220, "reserve-strike"))
        ids = ("example:flight-stick", "example:reserve-stick")
    stage = prepare_stage(root) / "stage.manifest"
    stage.write_text(stage.read_text().replace("spawn=west|-240|20|300", "spawn=west|0|0|-200")
                     .replace("spawn=east|240|-10|-300", "spawn=east|0|0|-300"))
    return ids


def smoke(binary, installed=None):
    binary = binary.resolve(strict=True)
    if installed:
        installed = installed.resolve(strict=True)
    with TemporaryDirectory(prefix="gf-authored-reserve-", dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as tmp:
        root = Path(tmp) / "content"
        incumbent, reserve = fixture(root, installed)
        preset = root / "match.roster"
        base = (f"GFROSTER 1\nstage=example:workshop\n"
                f"fighter=0|{incumbent}|normal|west\nfighter=1|{incumbent}|normal|east\n")
        reserve_row = f"reserve=p2|{reserve}|normal|neutral-attack-v1\n"
        plan = base + "ko-force=180,180\n" + reserve_row

        def host(*args):
            return run([binary, *args], cwd=root, capture_output=True, text=True, timeout=45)

        for seat in (0, 1):
            text = plan.replace("reserve=p2", f"reserve=p{seat+1}")
            preset.write_text(text)
            preflight = host("--check-battle-roster", preset)
            assert preflight.returncode == 0, preflight.stderr
            assert "slots=2 locals=2 ticks=0" in preflight.stdout, preflight.stdout
            assert f"reserve=p{seat+1} id={reserve} variant=normal policy=neutral-attack-v1 force=180,180 (detached)" in preflight.stdout
            assert preflight.stdout.count("body-draws=") == 2 and "borg-reserve:" not in preflight.stderr

            cmd = ("--battle-roster", preset, "--headless", "--no-audio", "--demo-package-battle", "--trace-package-battle")
            trial = host(*cmd, "--frames", "810" if installed else "280")
            assert trial.returncode == 0, trial.stderr
            log = trial.stderr
            rows = re.findall(r"borg-reserve: frame=(\d+) tick=(\d+) seat=(\d) generation=(\d) phase=([\w-]+) receiver=(\d)", log)
            assert [r[4:] for r in rows] == [
                ("await-neutral", "0"), ("await-attack", "0"), ("input-accepted", "0"),
                ("receiver-ready", "1"), ("resumed", "1"),
            ], rows
            frames, ticks = [[int(r[i]) for r in rows] for i in (0, 1)]
            assert frames[1] - frames[0] >= 3 and frames[1:] == list(range(frames[1], frames[1] + 4)), rows
            assert ticks == [ticks[0]] * 4 + [ticks[0] + 1] and all(r[2:4] == (str(seat), "2") for r in rows), rows
            move = "opening-slash" if installed else "reserve-strike"
            assert f"tick={ticks[-1]} actor={seat} move={move} event=start" in log, log
            assert len(re.findall(rf"actor={seat} move={move} event=start ", log)) == 1, log
            assert re.search(rf"receiver={seat} source={1-seat} team={seat} cost=90 debit=90 before=180 after=90", log), log
            assert re.search(rf"receiver={seat} source={1-seat} team={seat} cost=220 debit=90 before=90 after=0", log), log
            assert f"result=team{1-seat}" in log and "restarts=0" in log and preset.read_text() == text
            if installed:
                assert f"actor={seat} draws=" in "\n".join(l for l in log.splitlines() if "borg-parts:" in l)

            frozen = host(*cmd, "--frames", str(frames[0] + 3))
            assert frozen.returncode == 0 and "phase=await-neutral" in frozen.stderr, frozen.stderr
            assert "phase=await-attack" not in frozen.stderr and "phase=resumed" not in frozen.stderr, frozen.stderr

        preset.write_text(plan.replace("180,180", "180,90"))
        exhausted = host(*cmd, "--frames", "220")
        assert exhausted.returncode == 0 and "result=team0" in exhausted.stderr and "borg-reserve:" not in exhausted.stderr
        preset.write_text(plan.replace(reserve_row, "reserve=p2|example:missing|normal|neutral-attack-v1\n"))
        missing = host("--check-battle-roster", preset)
        assert missing.returncode == 2 and "reserve example:missing" in missing.stderr and not missing.stdout
        preset.write_text(plan)
        conflict = host("--battle-roster", preset, "--package-ko-force", "180,180", "--headless", "--frames", "1")
        assert conflict.returncode == 2 and "reserve Force and damage rules belong to the preset" in conflict.stderr
        if not installed:
            browser = host("--browse-battle-rosters", root, "--demo-roster-select", preset.name,
                           "--headless", "--no-audio", "--frames", "12")
            assert browser.returncode == 0 and f"selected {preset.name}" in browser.stderr, browser.stderr
            bad_cost = root / "borgs/reserve-stick/gameplay.txt"
            valid = bad_cost.read_text()
            bad_cost.write_text(valid.replace("ko-force-cost=220\n", ""))
            no_cost = host("--check-battle-roster", preset)
            assert no_cost.returncode == 2 and "exact normal reserve with KO cost" in no_cost.stderr and not no_cost.stdout
            bad_cost.write_text(valid)
            bank = root / "borgs/reserve-stick/body.motions"
            bank.write_bytes(b"not a motion bank")
            bad_body = host("--check-battle-roster", preset)
            assert bad_body.returncode == 2 and "reserve admission refused" in bad_body.stderr and not bad_body.stdout


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--installed", type=Path)
    args = parser.parse_args()
    smoke(args.binary, args.installed)
    print("Authored reserve: exact preset admission, both seat orientations, fresh input, shared KO and refusals PASS")
