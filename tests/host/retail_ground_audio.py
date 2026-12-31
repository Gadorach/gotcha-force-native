"""Compare matching installed pickers before and after --ground-entry-audio."""
from argparse import ArgumentParser
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run


# Independent raw output from tools/extract/borg_movement_pcm.cpp. This
# also checks that a receipt and its file didn't both select the wrong tone.
PCM = {
    15: "4c612718f46e256fda7fbc0360a8ada8553c415d71228e28145de87245411cdb",
    18: "e40dea7dba79b339b8634a791c798193a68a3f0ee560df389344fc1f024808d9",
    22: "b8dac96aa2e7eca511b694fd9502839dc894b8c78736e3b06610a8d22e946ddb",
    30: "d7bd44d72badb02d7ff7dfa250d23f83ea6e0ec189a7c5e9601ad9a7cb01eb0f",
    37: "436bb64264b573904fab89a65c3cebb90c5658f4bf75807d3d2b94072b65c34f",
}


def mechanics(rows):
    return [line for line in rows if not line.startswith((b"#", b"ground-entry-sound=", b"air-dash-sound="))]


def play(root, ident, mixed, air=False):
    args = [root/"show-attacks.sh", ident, "--frames", "150", "--exercise-battle-mobility",
            "--continuous-battle-demo", "--headless"]
    if not mixed:
        args.append("--no-audio")
    result = run(args, capture_output=True, text=True, timeout=45)
    log = result.stderr + result.stdout
    assert result.returncode == 0 and "rejected=0 " in log, (ident, log[-1500:])
    trace = [line for line in log.splitlines() if any(tag in line for tag in
             ("borg-motion:", "borg-api:", "battle-mobility:", "borg-body:", "borg-parts:", "impact-record:"))
             and "event=ground-sound " not in line and "event=air-dash-sound " not in line]
    bursts = re.findall(r"borg-api: round=0 tick=(\d+) actor=0 move=- event=air-dash-sound ", log)
    assert bursts == (["78"] if air else []), (ident, bursts)
    if air:
        assert f"borg-air-dash-audio: starts={int(mixed)} blocks={33 if mixed else 0} nonzero={int(mixed)}" in log, ident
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
    parser.add_argument("baseline", type=Path, help="matching picker without --ground-entry-audio")
    parser.add_argument("enabled", type=Path)
    parser.add_argument("--v34", action="store_true", help="expect the initial type-zero conversion")
    parser.add_argument("--air-dash", action="store_true", help="also check ordinary air dash entry sounds")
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
        movement = proof["movement_type"]
        assert movement in (0, 1, 2, 4) and not proof["retail_behavior_verified"]
        assert (not proof["operand_041"] and movement != 4) == ("jump" in requests)
        if not args.v34:
            assert ("dash" in requests) == ("jump" in requests) and "landing" in requests
        assert len(declarations) == len(requests)
        for name, request in requests.items():
            sample = request["path"]
            assert f"ground-entry-sound={name}|{sample}".encode() in declarations
            digest = sha256((path.parent/sample).read_bytes()).hexdigest()
            assert digest == info["asset_sha256"][sample] == PCM[request["cue"]], (ident, sample)
            assert request["cue"] == (info["sfx_bindings"]["landing_candidate"]["tone"] if name == "landing" else 30)
            if request["cue"] == 22:
                assert request["dispatch"] == "800F061C" and not request["spatialized"]
                assert request["position_factor_bits"] == "3e4ccccd"
        air = args.air_dash and movement in (0, 1) and b"dash-policy=disabled" not in rules
        assert air == ("air_dash" in info["sfx_bindings"]) == (b"air-dash-sound=audio/air-dash.pcm" in rules), ident
        if air:
            row = info["sfx_bindings"]["air_dash"]
            assert row["cue"] == 37 and row["site"] == "80061460" and row["selector"] == 15
            assert row["trigger"] == ("windup" if any(r.startswith(b"air-dash-windup=") for r in rules)
                                     else "native burst entry")
            assert sha256((path.parent/row["path"]).read_bytes()).hexdigest() == info["asset_sha256"][row["path"]] == PCM[37]
            totals["air_dash"] += 1
        prior, empty = play(args.baseline, ident, False)
        trace, events = play(args.enabled, ident, True, air)
        assert prior == trace and not empty, ident
        assert play(args.enabled, ident, False, air) == (trace, events), ident
        phases = [re.search(r" phase=(\S+)", line)[1] for line in trace if "borg-motion:" in line]
        assert len(phases) == 150, ident
        if "landing" in requests:
            entries = [i+1 for i, phase in enumerate(phases) if phase == "landing" and (not i or phases[i-1] != phase)]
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
    expected = (Counter(profiles=138, mixed=138, jump=81, dash=79, landing=137) if args.v34 else
                Counter(profiles=179, mixed=179, jump=100, dash=100, landing=179))
    if args.air_dash:
        expected["air_dash"] = 145
    assert totals == expected, totals


if __name__ == "__main__":
    main()
