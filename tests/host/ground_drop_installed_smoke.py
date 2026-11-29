"""Check exact extraction scope and drive the generated packages over st42."""
from argparse import ArgumentParser
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_ground_drop_binding as binding, retail_natural_ledge as ledge
from tools.analyze import retail_ledge_thresholds as short
from tools.analyze import retail_ledge_p076 as p076
from tools.analyze import retail_ledge_p125 as p125


def paths(root):
    if len(list(root.glob("gg4e08-*/borg.manifest"))) != 206:
        raise ValueError("ground drop comparison needs both 206-package extractions")
    files = {}
    for path in root.rglob("*"):
        if path.is_symlink():
            raise ValueError("ground drop comparison needs regular extraction outputs")
        if path.is_file():
            with path.open("rb") as stream:
                digest = sha256()
                for block in iter(lambda: stream.read(1 << 20), b""):
                    digest.update(block)
                files[path.relative_to(root).as_posix()] = digest.hexdigest()
    return files


def compare_extracts(base, enabled):
    before, after = map(paths, (base, enabled))
    scope = {**binding.BINDINGS, **binding.P076_BINDINGS}
    expected = {"roster-extraction.json"} | {
        f"gg4e08-{model:04x}/{role}" for model in scope for role in ("gameplay.txt", "source-index.json")}
    if before.keys() != after.keys() or {name for name in before if before[name] != after[name]} != expected:
        raise ValueError("ground drop flag changed a file outside the selected scope")
    for model, value in scope.items():
        folder = f"gg4e08-{model:04x}"
        row = f"ground-drop-limit={value}\n".encode("ascii")
        if (enabled/folder/"gameplay.txt").read_bytes() != (base/folder/"gameplay.txt").read_bytes()+row:
            raise ValueError("ground drop binding changed gameplay beyond the one declared row")
    return len(before)


def compare_play(binary, base, enabled, art, afs):
    stage = ledge.stage_payload(ledge.departure.payloads(afs)[0])
    reply = run([binary.resolve(strict=True), base.resolve(strict=True), enabled.resolve(strict=True),
                 art.resolve(strict=True)], input=stage[:ledge.st42.GRIDS[0][0]], capture_output=True, timeout=55)
    if reply.returncode or reply.stderr or not reply.stdout.isascii() or len(reply.stdout)>512:
        raise ValueError("installed ground drop failed: "+reply.stderr.decode("utf-8", "replace").strip())
    result = []
    for line, (model, limit) in zip(reply.stdout.decode("ascii").splitlines(), binding.BINDINGS.items(), strict=True):
        m = re.fullmatch(r"installed-ground-drop: gg4e08:([0-9a-f]{4}) (\d{1,3}) (\d{1,3}) (\d{1,3}) 110 ([01]) (10|110)", line)
        if not m:
            raise ValueError("unrecognized installed ground drop row")
        raw, *fields = m.groups()
        crossing, base_lower, opted_lower, grounded, y = map(int, fields)
        expected = (base_lower, 0, 110) if limit==40 else (crossing, 1, 10)
        if int(raw, 16)!=model or not 1<=crossing<base_lower<=100 or (opted_lower, grounded, y)!=expected:
            raise ValueError("installed ground drop comparison escaped its intended verdict")
        result.append({"borg": f"gg4e08:{raw}", "crossing": crossing, "baseline_ground_contact": base_lower,
                       "opted_ground_contact": opted_lower, "opted_crossing_y": y})
    return result


def compare_short_extracts(base, enabled):
    before, after = map(paths, (base, enabled))
    scope = {m: (value, stage, drop, binding.SHORT_LEDGE_SHA256) for m, (value, stage, drop, _) in binding.SHORT_BINDINGS.items()}
    scope.update({m: (40, 446, 45, binding.P125_LEDGE_SHA256) for m in binding.P125_SPEC_SHA})
    expected = {"roster-extraction.json"} | {
        f"gg4e08-{model:04x}/{role}" for model in scope for role in ("gameplay.txt", "source-index.json")}
    if before.keys() != after.keys() or {name for name in before if before[name] != after[name]} != expected:
        raise ValueError("short ledge opt-in changed a file outside its named packages")
    old = json.loads((base/"roster-extraction.json").read_bytes())
    new = json.loads((enabled/"roster-extraction.json").read_bytes())
    declared = new.pop(binding.SHORT_TEST_KEY)
    byte_delta = sum((enabled/name).stat().st_size-(base/name).stat().st_size
                     for name in expected if name != "roster-extraction.json")
    if (new.pop("package_bytes")-old.pop("package_bytes") != byte_delta or new != old
            or set(declared) != {f"gg4e08:{m:04x}" for m in scope}):
        raise ValueError("short ledge opt-in changed unrelated roster evidence")
    for model, (value, stage, drop, digest) in scope.items():
        folder = f"gg4e08-{model:04x}"
        name = f"gg4e08:{model:04x}"
        game = (enabled/folder/"gameplay.txt").read_bytes()
        if game != (base/folder/"gameplay.txt").read_bytes()+f"ground-drop-limit={value}\n".encode("ascii"):
            raise ValueError("short ledge opt-in changed more than the declared gameplay row")
        old = json.loads((base/folder/"source-index.json").read_bytes())
        new = json.loads((enabled/folder/"source-index.json").read_bytes())
        proof = new.pop(binding.SHORT_TEST_KEY)
        if (proof != declared[name] or (proof["observed_step_limit"], proof["source_stage_member"], proof["observed_drop_height"],
                                       proof["source_evidence_sha256"], proof["retail_behavior_verified"]) !=
                                        (value, stage, drop, digest, False)
                or new["asset_sha256"]["gameplay.txt"] != sha256(game).hexdigest()):
            raise ValueError("short ledge proof or gameplay digest changed")
        new["asset_sha256"]["gameplay.txt"] = old["asset_sha256"]["gameplay.txt"]
        if new != old:
            raise ValueError("short ledge changed another source-index field")
    return len(before)


def compare_short_play(binary, base, enabled, art, afs):
    grids = short.stage_inputs(afs)
    reply = run([binary.resolve(strict=True), "--short-ledges", base.resolve(strict=True), enabled.resolve(strict=True),
                 art.resolve(strict=True)], input=grids[446][0]+grids[444][0], capture_output=True, timeout=75)
    if reply.returncode or reply.stderr or not reply.stdout.isascii() or len(reply.stdout)>512:
        raise ValueError("installed short ledge failed: "+reply.stderr.decode("utf-8", "replace").strip())
    result = []
    for line, model in zip(reply.stdout.decode("ascii").splitlines(), binding.SHORT_BINDINGS, strict=True):
        match = re.fullmatch(r"installed-short-ledge: gg4e08:([0-9a-f]{4}) (\d{1,3}) (\d{1,3}) (\d{1,3})"
                             r" ([0-9A-F]{8}) ([0-9A-F]{8}) ([0-9A-F]{8})", line)
        if not match or int(match[1], 16) != model:
            raise ValueError("unrecognized installed short ledge row")
        cross, base_contact, opted_contact = map(int, match.groups()[1:4])
        entering, base_y, opted_y = map(short.d.scalar, match.groups()[4:])
        narrow = model == 0x000A
        lower = 5 if narrow else 0
        limit = binding.SHORT_BINDINGS[model][0]
        drop = entering-lower
        if (not 1 <= cross < (opted_contact if narrow else base_contact) <= 160
                or (base_contact if narrow else opted_contact) != cross
                or (base_y, opted_y) != ((lower, entering) if narrow else (entering, lower))
                or not (limit < drop <= 45 if narrow else 45 < drop <= limit)
                or (model == 0x0501 and drop != limit)):
            raise ValueError("installed short ledge no longer distinguishes the accepted native step")
        result.append({"borg": f"gg4e08:{model:04x}", "crossing": cross, "native_entering_y": match[5],
                       "baseline_ground_contact": base_contact, "opted_ground_contact": opted_contact,
                       "baseline_crossing_y": match[6], "opted_crossing_y": match[7]})
    return result


def compare_p076_play(binary, base, enabled, art, afs):
    low, high = p076.stage_inputs(afs)
    packet = low[:ledge.st42.GRIDS[0][0]]+high[:short.STAGES[444][2][0][0]]
    reply = run([binary.resolve(strict=True), "--p076-ledges", base.resolve(strict=True), enabled.resolve(strict=True),
                 art.resolve(strict=True)], input=packet, capture_output=True, timeout=110)
    if reply.returncode or reply.stderr or not reply.stdout.isascii() or len(reply.stdout)>1500:
        raise ValueError("installed p076 ledge failed: "+reply.stderr.decode("utf-8", "replace").strip())
    expected = [(route, p.model) for route in p076.ROUTES for p in p076.rifle.INLETS]
    out = []
    for line, (route, model) in zip(reply.stdout.decode("ascii").splitlines(), expected, strict=True):
        match = re.fullmatch(r"installed-p076-ledge: gg4e08:([0-9a-f]{4}) (\d{3}) (\d{1,3}) (\d{1,3}) (\d{1,3})"
                             r" ([0-9A-F]{8}) ([0-9A-F]{8})", line)
        if not match or (int(match[1], 16), int(match[2])) != (model, route.height):
            raise ValueError("installed p076 ledge route identity changed")
        cross, base_lower, opted_lower = map(int, match.groups()[2:5])
        base_y, opted_y = map(p076.d.scalar, match.groups()[5:])
        falls = route.height > 140
        if (not 1<=cross<base_lower<=160 or opted_lower != (base_lower if falls else cross)
                or (base_y, opted_y) != (route.start[1], route.start[1] if falls else route.lower)):
            raise ValueError("installed p076 limit changed another part of the approach or verdict")
        out.append({"borg": f"gg4e08:{model:04x}", "stage": route.stage, "drop_height": route.height,
                    "crossing": cross, "baseline_ground_contact": base_lower, "opted_ground_contact": opted_lower})
    return out


def compare_p125_play(binary, base, enabled, art, afs):
    grid = short.stage_inputs(afs)[p125.STAGE][0]
    reply = run([binary.resolve(strict=True), "--p125-ledge", base.resolve(strict=True), enabled.resolve(strict=True),
                 art.resolve(strict=True)], input=grid, capture_output=True, timeout=85)
    if reply.returncode or reply.stderr or not reply.stdout.isascii() or len(reply.stdout)>512:
        raise ValueError("installed p125 ledge failed: "+reply.stderr.decode("utf-8", "replace").strip())
    out = []
    for line, p in zip(reply.stdout.decode("ascii").splitlines(), p125.live.INLETS, strict=True):
        row = re.fullmatch(r"installed-p125-ledge: (gg4e08:[0-9a-f]{4}) (\d{1,3}) (\d{1,3}) (\d{1,3})"
                           r" ([0-9A-F]{8}) ([0-9A-F]{8}) ([0-9A-F]{8})", line)
        if row is None or row[1] != p.borg:
            raise ValueError("installed p125 route identity changed")
        crossing, base_contact, opted_contact = map(int, row.groups()[1:4])
        entering, base_y, opted_y = map(p125.d.scalar, row.groups()[4:])
        if (not 1<=crossing==base_contact<opted_contact<=160 or (base_y, opted_y) != (5, entering)
                or not 40<entering-5<=45):
            raise ValueError("installed p125 step did not distinguish the fixed limit from default")
        out.append({"borg": p.borg, "crossing": crossing, "entering_y": row[5],
                    "baseline_ground_contact": base_contact, "opted_ground_contact": opted_contact})
    return out


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("binary", "base", "enabled", "art", "afs"):
        parser.add_argument(name, type=Path)
    variant = parser.add_mutually_exclusive_group()
    variant.add_argument("--short-ledges", action="store_true")
    variant.add_argument("--p076-ledges", action="store_true")
    variant.add_argument("--p125-ledge", action="store_true")
    a = parser.parse_args()
    compare_files = compare_short_extracts if a.short_ledges or a.p125_ledge else compare_extracts
    compare_worlds = (compare_p125_play if a.p125_ledge else compare_short_play if a.short_ledges else
                      compare_p076_play if a.p076_ledges else compare_play)
    print(json.dumps({"file_pairs": compare_files(a.base, a.enabled),
                      "installed": compare_worlds(a.binary, a.base, a.enabled, a.art, a.afs)}, sort_keys=True))
