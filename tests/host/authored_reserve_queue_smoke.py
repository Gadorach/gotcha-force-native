"""Check ordered reserve selection, two generations of retirement, and terminal cases."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from authored_reserve_smoke import fixture, melee
from tools.extract.demo_borgs import prepare


def smoke(binary, installed=None):
    binary = binary.resolve(strict=True)
    if installed:
        installed = installed.resolve(strict=True)
    with TemporaryDirectory(prefix="gf-reserve-queue-", dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as tmp:
        root = Path(tmp) / "content"
        opening, final = fixture(root, installed)
        if installed:
            prepare(Path(tmp) / "art")
            donor = Path(tmp) / "art/borgs/flight-stick"
        else:
            donor = root / "borgs/flight-stick"
        middle = "example:queue-middle"
        last_cost, last_move = 220, "opening-slash"

        def add_fighter(identity, hp, cost, move):
            target = root / "borgs" / identity.partition(":")[2]
            copytree(donor, target)
            manifest = target / "borg.manifest"
            manifest.write_text(manifest.read_text().replace("example:flight-stick", identity))
            (target / "gameplay.txt").write_text(melee(hp, cost, move, damage=3))

        add_fighter(middle, 36, 220, "middle-slash")
        if not installed:
            final, last_cost, last_move = "example:queue-final", 110, "final-slash"
            add_fighter(final, 24, last_cost, last_move)

        file = root / "queue.roster"
        base = (f"GFROSTER 1\nstage=example:workshop\n"
                f"fighter=0|{opening}|normal|west\nfighter=1|{opening}|normal|east\n")

        def write(seat, force, entries=(middle, final)):
            pools = [350, 350]
            pools[seat] = force
            file.write_text(base + f"ko-force={pools[0]},{pools[1]}\n" + "".join(
                f"reserve=p{seat+1}|{entry}|normal|neutral-attack-v1\n" for entry in entries))

        def host(*args):
            return run([binary, *args], cwd=root, capture_output=True, text=True, timeout=60)

        row = re.compile(r"borg-reserve: frame=(\d+) tick=(\d+) seat=(\d) generation=(\d+) "
                         r"phase=([\w-]+) receiver=(\d) entry=(\d) id=([^\s]+)")
        phases = [("await-neutral", "0"), ("await-attack", "0"), ("input-accepted", "0"),
                  ("receiver-ready", "1"), ("resumed", "1")]
        cmd = ("--battle-roster", file, "--headless", "--no-audio", "--demo-package-battle", "--trace-package-battle")

        for seat in (0, 1):
            write(seat, 350)
            admitted = host("--check-battle-roster", file)
            assert admitted.returncode == 0, admitted.stderr
            assert admitted.stdout.count("body-draws=") == 2 and "ticks=0" in admitted.stdout
            detached = re.findall(r"reserve=p\d id=([^\s]+).* \(detached\)", admitted.stdout)
            assert detached == [middle, final], admitted.stdout

            match = host(*cmd, "--frames", "910" if installed else "310")
            log = match.stderr
            assert match.returncode == 0, log[-4000:]
            rows = row.findall(log)
            assert len(rows) == 10, rows
            for index, (entry, move) in enumerate(((middle, "middle-slash"), (final, last_move)), 1):
                stage = rows[5*(index-1):5*index]
                assert [r[4:6] for r in stage] == phases, stage
                assert all(r[2:4] == (str(seat), str(index+1)) and r[6:] == (str(index), entry) for r in stage), stage
                frames, ticks = [[int(r[i]) for r in stage] for i in (0, 1)]
                assert frames[1]-frames[0] == 3 and ticks == [ticks[0]]*4+[ticks[0]+1], stage
                assert f"tick={ticks[-1]} actor={seat} move={move} event=start" in log, stage
                assert len(re.findall(rf"actor={seat} move={move} event=start ", log)) == 1, stage
            assert int(rows[4][1]) < int(rows[5][1]), rows
            if installed:
                assert re.search(rf"borg-parts: round=0 tick={rows[9][1]} actor={seat} draws=[1-9]", log)
            debits = re.findall(rf"receiver={seat} source={1-seat} team={seat} "
                                r"cost=(\d+) debit=(\d+) before=(\d+) after=(\d+)", log)
            assert debits == [("90", "90", "350", "260"), ("220", "220", "260", "40"),
                              (str(last_cost), "40", "40", "0")], debits
            retired = re.findall(rf"borg-reserve-history: seat={seat} generation=(\d+) tick=(\d+) "
                                 r"hp=\d+ cost=(\d+) before=(\d+) after=(\d+)", log)
            assert retired == [("1", rows[0][1], "90", "350", "260"),
                               ("2", rows[5][1], "220", "260", "40")], retired
            assert f"result=team{1-seat}" in log and "restarts=0" in log

        # A funded future entry is never used once the current KO exhausts Force.
        write(1, 300)
        stop = host(*cmd, "--frames", "255")
        assert stop.returncode == 0, stop.stderr[-4000:]
        assert len(row.findall(stop.stderr)) == 5 and "result=team0" in stop.stderr
        assert "cost=220 debit=210 before=210 after=0" in stop.stderr

        if installed:
            write(1, 350, (final, middle))
            unsupported = host("--check-battle-roster", file)
            assert unsupported.returncode == 2 and "intermediate reserve must have a body-only retirement path" in unsupported.stderr
        else:
            # This higher balance outlasts the authored declarations, not vice versa.
            write(1, 450)
            emptied = host(*cmd, "--frames", "310")
            records = row.findall(emptied.stderr)
            assert emptied.returncode == 0 and len(records) == 11 and records[-1][3:7] == ("3", "blocked", "0", "2"), records
            assert "declared reserve queue exhausted" in emptied.stderr and "result=continuation-required" in emptied.stderr
            assert "remaining=350,30" in emptied.stderr and "generation=4" not in emptied.stderr

            # Let the middle entry knock out the other seat while the last
            # row is still queued for P2. It cannot be redirected to P1.
            write(1, 350)
            middle_file = root / "borgs/queue-middle/gameplay.txt"
            valid = middle_file.read_text()
            middle_file.write_text(melee(36, 220, "middle-slash", damage=30))
            wrong_seat = host(*cmd, "--frames", "100")
            middle_file.write_text(valid)
            records = row.findall(wrong_seat.stderr)
            assert wrong_seat.returncode == 0 and len(records) == 6 and records[-1][2:] == (
                "1", "2", "blocked", "1", "1", middle), records
            assert "no declared reserve for this KO" in wrong_seat.stderr and "generation=3" not in wrong_seat.stderr
            assert "result=continuation-required" in wrong_seat.stderr and "remaining=260,260" in wrong_seat.stderr

            write(1, 350, (middle, "example:missing"))
            missing = host("--check-battle-roster", file)
            assert missing.returncode == 2 and "reserve example:missing" in missing.stderr and not missing.stdout


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--installed", type=Path)
    args = parser.parse_args()
    smoke(args.binary, args.installed)
    print("Reserve queue: FIFO selection, both seats, independent lifetimes, and terminal gates PASS")
