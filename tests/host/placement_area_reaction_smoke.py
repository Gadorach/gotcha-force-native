"""Exercise an authored terminal-area reaction through the desktop scheduler."""
from argparse import ArgumentParser
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.extract.portable_stage_example import prepare_stage


def amount_rows(credit):
    rows = []
    for role in ("receive", "credit") if credit else ("receive",):
        for bank in (0, 1):
            rows.append(f"damage-{role}={bank}|1|1")
            for suffix, count in (("setting", 32), ("rank", 8), ("hp", 32), ("force", 32)):
                values = ["1"]*count
                if (role, bank, suffix) == ("credit", 1, "setting"):
                    values[5] = "1.25"
                rows.append(f"damage-{role}-{suffix}={bank}|"+"|".join(values))
    return ("\n".join(rows)+"\n").encode("ascii")


def smoke(binary, packages):
    binary, packages = (p.resolve(strict=True) for p in (binary, packages))
    with TemporaryDirectory(prefix="gf-area-reaction-", dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        root = Path(scratch)
        for model in ("gg4e08-0107", "gg4e08-0807", "gg4e08-000a"):
            copytree(packages / model, root / "borgs" / model)
        (root / "borgs/gg4e08-000a/gameplay.txt").write_text(
            "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=180\nmovement=stationary-v1\n"
            "rig-prefix=visual/body.prefix\npose-profile=visual/body.pose\nidle=0:0\n")
        stage = prepare_stage(root)
        with (stage / "stage.manifest").open("a") as manifest:
            manifest.write("spawn=reaction-source|0|20|600\nspawn=reaction-target|200|20|600\n"
                           "spawn=reaction-witness|-1200|0|-1200\n")
        roster = root / "reaction.roster"
        roster.write_text("GFROSTER 1\nstage=example:workshop\n"
                          "fighter=0|gg4e08:0107|normal|reaction-source\n"
                          "fighter=1|gg4e08:0807|normal|reaction-target\n"
                          "fighter=0|gg4e08:000a|normal|reaction-witness\n")
        gameplay = root / "borgs/gg4e08-0107/gameplay.txt"
        original = gameplay.read_bytes()
        assert b"|20|600|30|ignore-floor\n" in original and b"placement-terminal-area=" not in original
        authored = b"".join(line for line in original.splitlines(keepends=True) if not line.startswith(b"placement-command="))
        authored = authored.replace(b"|20|600|30|ignore-floor\n", b"|20|9|30|ignore-floor\n")
        authored += b"placement-terminal-area=parent|expiry|500|2|510|2|11\n"
        comparison = []
        flight_events = []
        target = root / "borgs/gg4e08-0807/gameplay.txt"
        target_base = target.read_bytes()
        landing = b"area-reaction-landing=flat-pose-v1|12|16|19|0|0|0.05\n"
        recovery = b"area-reaction-recovery=flat-program-v1|0:0|5|9|0:0|10|15|0:0|20|30|23|25\n"
        args = [binary, "--battle-roster", roster, "--headless", "--no-audio",
                "--demo-package-battle", "--trace-package-battle", "--frames"]
        for mode in ("legacy", "flight", "retention", "pose-floor", "recovery", "origin", "origin-refused"):
            reaction = b"placement-terminal-area-reaction=parent|above-floor-v1|20|45|1|2|30\n"
            retention = b"placement-terminal-area-reaction-pose=parent|retained-local-v1|4\n"
            use_landing = mode in ("pose-floor", "recovery")
            target.write_bytes(target_base+(landing if use_landing else b"")+(recovery if mode == "recovery" else b""))
            if mode == "recovery":
                reaction = reaction.replace(b"|1|2|30\n", b"|0.25|2|40\n")
            if mode in ("origin", "origin-refused"):
                offsets = b"0|32" if mode == "origin" else b"0|-32"
                reaction = b"placement-terminal-area-reaction=parent|above-floor-origin-v1|20|"+offsets+b"|1|2|30\n"
            gameplay.write_bytes(authored+(reaction if mode != "legacy" else b"")+(retention if mode == "retention" else b""))
            proc = run([*args, "70" if mode == "recovery" else "52"],
                       cwd=root, capture_output=True, text=True, timeout=45)
            assert proc.returncode == 0, proc.stderr
            events = [(int(t), event, int(obj), int(recipient), int(value)) for t, event, obj, recipient, value in re.findall(
                r"borg-api: round=0 tick=(\d+) actor=0 move=\S+ event=([\w-]+) frame=\d+ object=(\d+) recipient=(\d+) value=(\d+)",
                proc.stderr)]
            hits = [row for row in events if row[1] == "hit"]
            assert len(hits) == 1 and hits[0][-2:] == (1, 11), events
            tick, _, obj, _, _ = hits[0]
            matched = [e for e in events if e[1].startswith("placement-area-reaction-")]
            if mode == "origin-refused":
                assert matched == [(tick, "placement-area-reaction-refused", obj, 1, 1)], events
            elif mode != "legacy":
                assert len(matched) == 3, events
                assert matched[:2] == [(tick, "placement-area-reaction-queued", obj, 1, 0),
                                       (tick+1, "placement-area-reaction-started", obj, 1, 0)], events
                why = 8 if use_landing else 0
                assert matched[2][0] > tick+2 and matched[2][1:] == ("placement-area-reaction-handoff", obj, 1, why), events
                flight_events.append(matched)
            else:
                assert not matched, events
            program = [(int(t), event, int(frame), int(token), int(seat), int(value))
                       for t, event, frame, token, seat, value in re.findall(
                r"borg-api: round=0 tick=(\d+) actor=0 move=\S+ event=placement-area-recovery-([\w-]+)"
                r" frame=(\d+) object=(\d+) recipient=(\d+) value=(\d+)", proc.stderr)]
            if mode == "recovery":
                handoff_tick = matched[-1][0]
                assert all(row[3:5] == (obj, 1) for row in program), program
                assert [(t-handoff_tick, frame, value) for t, kind, frame, _, _, value in program if kind == "phase"] == [
                    (0, 5, 0), (1, 5, 1), (4, 9, 2), (5, 10, 3), (10, 15, 4), (11, 20, 5), (19, 30, 6)], program
                assert [(t-handoff_tick, frame, value) for t, kind, frame, _, _, value in program if kind == "pose"] == [
                    (13, 24, 1), (14, 25, 2)], program
                assert not any(row[1] == "handoff" for row in program), program
            else:
                assert not program, program
            comparison.append([e for e in events if e not in matched])
        assert comparison[0] == comparison[1] == comparison[2], comparison
        assert comparison[0] == comparison[-2] == comparison[-1], comparison
        assert flight_events[0] == flight_events[1], flight_events
        for bad, reason in ((recovery.replace(b"|0:0|5|9|", b"|0:127|5|9|"), "exact clip required"),
                            (recovery.replace(b"|20|30|", b"|20|600|"), "window exceeds the exact clip")):
            target.write_bytes(target_base+landing+bad)
            proc = run([*args, "1"], cwd=root, capture_output=True, text=True, timeout=45)
            assert proc.returncode and reason in proc.stderr, proc.stderr
        power = authored.replace(b"placement-terminal-area=parent|expiry|500|2|510|2|11\n",
                                 b"placement-terminal-area=parent|expiry|500|2|510|2|20\n")
        if b"ko-force-cost=" not in power:
            power += b"ko-force-cost=220\n"
        gameplay.write_bytes(power+amount_rows(True)+
                             b"placement-terminal-area-amount=parent|ordered-v1|1|tier-exempt|quarter\n")
        target.write_bytes(target_base+amount_rows(False))
        witness = root / "borgs/gg4e08-000a/gameplay.txt"
        witness.write_bytes(witness.read_bytes()+amount_rows(False)+b"ko-force-cost=90\n")
        damage_args = [*args, "52", "--package-ko-force", "300,300", "--package-damage-indices"]
        refused = run([*damage_args, "5,11:0,0,0"], cwd=root, capture_output=True, text=True, timeout=45)
        assert refused.returncode and "ordered area amount refused" in refused.stderr, refused.stderr
        admitted = run([*damage_args, "5,11:0,0,0:1,0,1"], cwd=root, capture_output=True, text=True, timeout=45)
        assert admitted.returncode == 0, admitted.stderr
        amounts = re.findall(
            r"tick=(\d+) actor=0 move=\S+ event=(placement-area-amount-requested|hit) frame=\d+"
            r" object=(\d+) recipient=(\d+) value=(\d+)", admitted.stderr)
        assert len(amounts) == 2 and amounts[0][1] == "placement-area-amount-requested" and amounts[1][1] == "hit", amounts
        assert amounts[0][0] == amounts[1][0] and amounts[0][2:] == amounts[1][2:] and amounts[0][3:] == ("1", "25"), amounts


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("packages", type=Path)
    opts = parser.parse_args()
    smoke(opts.binary, opts.packages)
    print("Area smoke: origin flight/refusal, phase and pose recovery, ordered damage and explicit bank refusal PASS")
