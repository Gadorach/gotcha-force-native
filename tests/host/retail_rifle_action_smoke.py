"""Compare converted volleys with scheduled p076 controls, using Workshop roots."""
from argparse import ArgumentParser
from hashlib import sha256
import json
from pathlib import Path
import re
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.analyze.retail_rifle_action import LIVE, LIVE_SHA
from tools.extract.demo_borgs import prepare
from tools.extract.portable_stage_example import prepare_stage


def play(native, root, pilot, close, opengl, repeat=False):
    roster = root / ("close" if close else "far")
    roster.write_text("GFROSTER 1\nlocals=2\nstage=example:workshop\n"
                      f"fighter=0|{pilot['borg']}|normal|shooter\n"
                      f"fighter=1|example:flight-stick|normal|{'near' if close else 'far'}-target\n"
                      "fighter=0|example:flight-stick|normal|west-rear\n", encoding="ascii")
    args = [native, "--battle-roster", roster, "--demo-package-battle", "--trace-package-battle",
            "--no-audio", "--frames", "80", "--size", "640", "449"]
    if not opengl:
        args.append("--headless")
    if repeat:
        args.append("--continuous-battle-demo")
    result = run(args, cwd=root, capture_output=True, text=True, timeout=60)
    assert not result.returncode, result.stderr[-2000:]
    events = [dict(re.findall(r"([\w-]+)=(\S+)", line)) for line in result.stderr.splitlines()
              if "borg-api:" in line and "actor=0 move=basic-shot " in line]
    if close:
        assert not events, events
        return events
    assert events, result.stderr[-1400:]
    keys = pilot["cases"][-1]["admitted_keys"]
    names = [e["event"] for e in events]
    expected = ["start", "marker", "debit", "socket-launch", "emit"]
    if len(keys) == 2:
        expected.extend(["socket-launch", "extra-emit"])
    assert names[:len(expected)] == expected and names.count("debit") == 1+repeat, events
    assert int(events[2]["value"]) == 4
    original = pilot["cases"][-1]
    delta = original["paid_visit"] - original["action_cuts"][0]["visit"]
    assert all(int(e["tick"])-int(events[0]["tick"]) == delta for e in events[1:len(expected)])
    # The original trial only covers the first payment. These are native
    # regression checks against the independently tested unit-step VM.
    def offsets(kind):
        return [int(e["tick"])-int(events[0]["tick"]) for e in events if e["event"] == kind]
    assert offsets("repeat") == ([25] if repeat else []), events
    assert offsets("marker") == ([16, 25] if repeat else [16]), events
    assert offsets("debit") == ([16, 26] if repeat else [16]), events
    assert offsets("complete") == ([55] if repeat else [41]), events
    births = [e["object"] for e in events if e["event"] in ("emit", "extra-emit")]
    hits = [e["object"] for e in events if e["event"] == "hit"]
    assert len(set(births)) == len(keys)*(1+repeat) and sorted(births) == sorted(hits), events
    return events


def smoke(native, packages, opengl):
    data = (Path(__file__).resolve().parents[2] / "docs/api-map" / LIVE).read_bytes()
    assert sha256(data).hexdigest() == LIVE_SHA
    native = native.resolve(strict=True)
    with TemporaryDirectory(prefix="gf-rifle-") as tmp:
        root = Path(tmp) / "content"
        prepare(root)
        workshop = prepare_stage(root)
        with (workshop / "stage.manifest").open("a", encoding="ascii") as stream:
            stream.write("spawn=shooter|800|0|-950\nspawn=near-target|800|0|-250\nspawn=far-target|800|0|550\n")
        (root / "borgs/flight-stick/gameplay.txt").write_text(
            "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=500\n"
            "rig-prefix=body.prefix\npose-profile=body.pose\nidle=0:0\nmovement=stationary-v1\n", encoding="ascii")
        for pilot in json.loads(data)["pilots"]:
            name = pilot["borg"].replace(":", "-")
            package = copytree(packages/name, root/"borgs"/name)
            meta = json.loads((package/"source-index.json").read_bytes())["basic_shot_battle_test"]
            assert meta["rifle_action_test"]["ordered_requests"] == pilot["ordered_requests"]
            assert meta["rifle_action_test"]["stand_ins"] and not meta["retail_behavior_verified"]
            assert meta["rifle_action_test"]["speed_gain"] == .5
            assert meta["rifle_action_test"]["active_timer"] == 300
            for close, repeat in ((True, False), (False, False), (False, True)):
                baseline = play(native, root, pilot, close, False, repeat)
                if opengl:
                    assert play(native, root, pilot, close, True, repeat) == baseline
            print(f"{name}: close excluded, ranged debit +16, buffered repeat debit +26, "
                  f"{len(pilot['ordered_requests'])} carrier(s) per debit")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("native", type=Path)
    parser.add_argument("packages", type=Path)
    parser.add_argument("--opengl", action="store_true")
    smoke(**vars(parser.parse_args()))
