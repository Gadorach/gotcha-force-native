"""Check exact extraction scope and drive the generated packages over st42."""
from argparse import ArgumentParser
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_ground_drop_binding as binding, retail_natural_ledge as ledge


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
    expected = {"roster-extraction.json"} | {
        f"gg4e08-{model:04x}/{role}" for model in binding.BINDINGS for role in ("gameplay.txt", "source-index.json")}
    if before.keys() != after.keys() or {name for name in before if before[name] != after[name]} != expected:
        raise ValueError("ground drop flag changed a file outside the selected scope")
    for model, value in binding.BINDINGS.items():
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


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("binary", "base", "enabled", "art", "afs"):
        parser.add_argument(name, type=Path)
    a = parser.parse_args()
    print(json.dumps({"file_pairs": compare_extracts(a.base, a.enabled),
                      "installed": compare_play(a.binary, a.base, a.enabled, a.art, a.afs)}, sort_keys=True))
