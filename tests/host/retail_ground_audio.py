"""Compare matching installed pickers before and after --ground-entry-audio."""
from argparse import ArgumentParser
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run


def mechanics(rows):
    return [line for line in rows if not line.startswith((b"#", b"ground-entry-sound="))]


def play(root, ident, mixed):
    args = [root/"show-attacks.sh", ident, "--frames", "150", "--exercise-battle-mobility",
            "--continuous-battle-demo", "--headless"]
    if not mixed:
        args.append("--no-audio")
    result = run(args, capture_output=True, text=True, timeout=45)
    log = result.stderr + result.stdout
    assert result.returncode == 0 and "rejected=0 " in log, (ident, log[-1500:])
    trace = [line for line in log.splitlines() if any(tag in line for tag in
             ("borg-motion:", "borg-api:", "battle-mobility:", "borg-body:", "borg-parts:", "impact-record:"))
             and "event=ground-sound " not in line]
    events = [(int(tick), int(cue)) for tick, cue in re.findall(
        r"borg-api: round=0 tick=(\d+) actor=0 move=- event=ground-sound frame=0 object=0 recipient=255 value=(\d+)", log)]
    if mixed:
        meter = re.search(r"borg-ground-audio: starts=(\d+) blocks=(\d+) nonzero=(\d+)", log)
        assert meter and int(meter[1]) == len(events), (ident, events, log[-900:])
        assert bool(int(meter[2])) == bool(int(meter[3])) == bool(events), ident
    else:
        assert not re.search(r"borg-ground-audio: starts=[1-9]", log), ident
    return trace, events


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("baseline", type=Path)
    parser.add_argument("enabled", type=Path)
    args = parser.parse_args()
    totals = Counter()
    for path in sorted((args.enabled/"borgs").glob("gg4e08-*/gameplay.txt")):
        old = args.baseline/"borgs"/path.parent.name/"gameplay.txt"
        rules = path.read_bytes().splitlines()
        assert mechanics(old.read_bytes().splitlines()) == mechanics(rules), path
        declarations = [line for line in rules if line.startswith(b"ground-entry-sound=")]
        if not declarations:
            continue
        info = json.loads((path.parent/"source-index.json").read_bytes())
        ident = info["id"]
        proof = info["sfx_bindings"]["ground_entries"]
        requests = proof["requests"]
        assert proof["movement_type"] == 0 and not proof["retail_behavior_verified"]
        assert (not proof["operand_041"]) == ("jump" in requests)
        assert len(declarations) == len(requests)
        for name, request in requests.items():
            sample = request["path"]
            assert f"ground-entry-sound={name}|{sample}".encode() in declarations
            assert sha256((path.parent/sample).read_bytes()).hexdigest() == info["asset_sha256"][sample]
            assert request["cue"] == (info["sfx_bindings"]["landing_candidate"]["tone"] if name == "landing" else 30)
        prior, empty = play(args.baseline, ident, False)
        trace, events = play(args.enabled, ident, True)
        assert prior == trace and not empty, ident
        assert play(args.enabled, ident, False) == (trace, events), ident
        phases = [re.search(r" phase=(\S+)", line)[1] for line in trace if "borg-motion:" in line]
        assert len(phases) == 150, ident
        if "landing" in requests:
            entries = [i+1 for i, phase in enumerate(phases) if phase == "landing" and phases[i-1] != phase]
            assert [tick for tick, kind in events if kind == 2] == entries, (ident, entries, events)
        for tick, kind in events:
            name = ("jump", "dash", "landing")[kind]
            assert name in requests, (ident, events)
            totals[name] += 1
        if ident == "gg4e08:000a":
            assert events == [(47, 1), (57, 0), (128, 2)], events
        totals["profiles"] += 1
        totals["mixed"] += bool(events)
    print("Ordinary entry requests, identical muted, mixed and prior gameplay:", dict(totals))
    assert totals == Counter(profiles=138, mixed=138, jump=81, dash=79, landing=137), totals


if __name__ == "__main__":
    main()
