"""Run the exact baseline and opted-in installed p125 movement rows."""
from argparse import ArgumentParser
from hashlib import sha256
import json
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_p125_air_point_policy as p125, retail_sasuke_air_point_policy as shared
from tools.analyze.retail_code_atlas import read_bounded


def compare(native, baseline, opted):
    payload = []
    for model in p125.MODELS:
        name = f"gg4e08-{model:04x}"
        before, after = [read_bounded(root/name/"gameplay.txt", 16 << 10) for root in (baseline, opted)]
        indices = [json.loads(read_bounded(root/name/"source-index.json", 256 << 10)) for root in (baseline, opted)]
        if before.count(shared.OLD+b"\n") != 1 or after != before.replace(
                shared.OLD+b"\n", b"\n".join(shared.POINT_ROWS)+b"\n", 1):
            raise ValueError("p125 point policy changed unrelated gameplay")
        old, new = indices
        entry = new["basic_shot_battle_test"][p125.KEY]
        if (old["id"], new["id"], old["variant"], new["variant"], new["member_sha256"], entry["source_evidence_sha256"],
                entry["retail_behavior_verified"]) != (
                f"gg4e08:{model:04x}", f"gg4e08:{model:04x}", 0, 0, entry["normal_member_sha256"], p125.EVIDENCE_SHA256, False):
            raise ValueError("p125 installed proof escaped the normal actor")
        if (old["member_sha256"] != new["member_sha256"]
                or any(idx["asset_sha256"]["gameplay.txt"] != sha256(text).hexdigest()
                       for idx, text in zip(indices, (before, after), strict=True))):
            raise ValueError("p125 installed member or gameplay hash changed")
        for rules in (before, after):
            payload.append(struct.pack(">I", len(rules))+rules)
    proc = run([native.resolve(strict=True), "--p125-installed"], input=b"".join(payload), capture_output=True, timeout=80)
    expected = "".join(f"native-p125-profile: {i} 0\nnative-air-jump: 0 1 2 3 3 0 0 0 1\n"
                       f"native-p125-profile: {i} 1\nnative-air-jump: 1 1 2 3 3 1 3 0 1\n"
                       for i in range(len(p125.MODELS)))
    if proc.returncode or proc.stderr or proc.stdout != expected.encode("ascii"):
        raise ValueError("installed p125 native count comparison failed: "+proc.stderr.decode("utf-8", "replace").strip())
    return proc.stdout.decode("ascii")


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("native", "baseline", "opted"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(compare(**vars(args)), end="")
