"""Exercise the emitted size presets through the desktop Package Battle Test."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
from subprocess import run
from tempfile import TemporaryDirectory

from tools.extract import demo_borgs, native_size_duels as presets

cohort = presets.cohort
s, posed = cohort.s, cohort.posed
STAGE = b"""GFSTAGE 1
id=lab:size-flat
name=Authored size floor
arena-half=1800
model=stage.hsd
floor=floor.stih
spawn=caster|250|0|40
spawn=receiver|0|0|0
"""
ROWS = (*posed.ROLES.items(), ("borg.manifest", 4096), ("catalog.txt", 64 << 10), ("preview.txt", 64 << 10))
EVENT = re.compile(r"\[info\] borg-api: round=0 tick=(\d+) actor=(\d+) move=duel-size-cast "
                   r"event=([a-z-]+) frame=(\d+) object=(\d+) recipient=(\d+) value=(\d+)")
EXPECTED = {
    "debit": (30, 0, 18, 0, 255, 1), "socket-launch": (30, 0, 18, 1, 255, 7),
    "emit": (30, 0, 18, 1, 255, 1), "projectile-contact": (36, 0, 0, 1, 1, 0),
    "projectile-contact-closed": (36, 0, 0, 1, 1, 3), "retire": (39, 0, 0, 1, 255, 1),
}


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("xb") as stream:
        stream.write(data)


def stage_packages(source, work, proof):
    hashes = {}
    for identity in proof["normal_actors"]:
        model = identity["borg"][7:]
        role_hashes = identity["installed_role_sha256"]
        if posed.installed_actor(source, model, {k: v for k, v in identity.items() if k!="installed_role_sha256"},
                                 list(role_hashes[r] for r in posed.ROLES), None if model=="000a" else [4, 1, 178208])!=identity:
            raise ValueError("size duel smoke requires the exact normal cohort")
        folder = f"gg4e08-{model}"
        for role, budget in ROWS:
            data = s.read_bounded(source/folder/role, budget)
            key = Path("borgs")/folder/role
            write(work/key, data)
            hashes[key] = sha256(data).hexdigest()
    return hashes


def shell_battle(exe, work, caster, *extra, frames=75):
    result = run([exe, "--battle-borg", caster, "--borg-variant", "normal", "--against-borg", "gg4e08:000a",
                  "--against-variant", "normal", "--battle-stage", "lab:size-flat", "--stage-spawns", "caster", "receiver",
                  "--headless", "--no-audio", "--frames", str(frames), "--trace-package-battle", *extra],
                 cwd=work, capture_output=True, timeout=25)
    if len(result.stdout)+len(result.stderr)>65_536:
        raise ValueError("desktop size duel report extent")
    return result.returncode, (result.stdout+result.stderr).decode("utf-8")


def decode(text):
    found = {}
    for line in text.splitlines():
        match = EVENT.fullmatch(line)
        if match is None:
            continue
        tick, actor, event, frame, obj, recipient, value = match.groups()
        if event in ("start", "marker", "complete"):
            continue
        if event in found or event not in EXPECTED:
            raise ValueError("unexpected desktop size cast event: "+event)
        found[event] = tuple(map(int, (tick, actor, frame, obj, recipient, value)))
    if (found!=EXPECTED or list(found)!=list(EXPECTED)
            or "frames=75 actors=2 restarts=0 moved=0 airborne=0 shots=1 hits=0 reactions=0" not in text):
        raise ValueError("desktop size duel did not keep the paid zero-HP contact and return boundaries")
    return [{"event": event, "tick": data[0], "frame": data[2], "object": data[3], "recipient": data[4], "value": data[5]}
            for event, data in found.items()]


def export(root, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("desktop size duel output already exists")
    repo = Path(__file__).resolve().parents[2]
    destination = output.resolve()
    if destination.is_relative_to(repo) and not destination.is_relative_to(repo/"local"):
        raise ValueError("temporary size duel mount must stay under local/")
    proof = s.read_metadata(s.MAPS/presets.RECEIPT, presets.SHA256)
    exe = native.resolve(strict=True)
    data = {"stage.manifest": STAGE, **demo_borgs.arena()}
    with TemporaryDirectory(prefix="size-duels-", dir=output.parent) as sandbox:
        work = Path(sandbox).resolve(strict=True)
        base = stage_packages(root, work, proof)
        for name, raw in data.items():
            write(work/"stages"/"size-flat"/name, raw)
        presets.prepare(work/"duels")
        cases = []
        for model, _, delta in cohort.MODELS:
            filename = f"duels/{model}-vs-sasuke.gfsd"
            status, text = shell_battle(exe, work, f"gg4e08:{model}", "--size-duel", filename, "--demo-package-battle")
            if status:
                raise ValueError(f"desktop size duel {model} refused: "+text.strip())
            cases.append({"caster": "gg4e08:"+model, "steps": delta, "preset_sha256": sha256((work/filename).read_bytes()).hexdigest(),
                          "events": decode(text)})
        wrong, text = shell_battle(exe, work, "gg4e08:0907", "--size-duel", "duels/0902-vs-sasuke.gfsd")
        if wrong!=2 or "size duel does not match the exact ordered caster and receiver" not in text or "backend=headless" in text:
            raise ValueError("mismatched preset escaped pre-battle refusal")
        picker, text = shell_battle(exe, work, "gg4e08:0902", "--size-duel", "duels/0902-vs-sasuke.gfsd", "--battle-picker")
        if picker!=2 or "backend=headless" in text:
            raise ValueError("preset escaped the standalone-mode boundary")
        status, text = shell_battle(exe, work, "gg4e08:0907", frames=8)
        if status or "frames=8 actors=2 restarts=0 moved=0 airborne=0 shots=0 hits=0 reactions=0" not in text or "duel-size-cast" in text:
            raise ValueError("the unmodified receiver matchup no longer works without the preset")
        for path, digest in base.items():
            if sha256((work/path).read_bytes()).hexdigest()!=digest:
                raise ValueError("desktop preset altered a mounted package")
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-native-size-duel-presets", "revision": 1, "prior_cohort_sha256": presets.SHA256,
            "stage": "lab:size-flat", "authored_stage_files": {name: sha256(raw).hexdigest() for name, raw in data.items()},
            "mismatched_pair_refused_before_host": True, "picker_refused_before_host": True,
            "plain_receiver_match_started": True, "base_package_bytes_unchanged": True,
            "cases": cases,
        }, expanded=("cases",)))
    print("Four desktop size duels completed paid X, contact and return; unmatched and default controls passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("root", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
