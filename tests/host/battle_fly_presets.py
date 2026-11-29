"""Compare every exact installed Fly profile to its read-only source package."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct
from subprocess import run

from tools.analyze.retail_code_atlas import read_bounded
from tools.analyze.retail_type2_glide_cohort import PILOTS
from tools.extract import battle_fly_presets as fly


def check(tester, roster, demo):
    bank = roster/"borgs"
    bindings, presets = fly.plan(bank, {p.borg for p in PILOTS})
    packet = []
    for p in PILOTS:
        folder = p.borg.replace(":", "-")
        old = read_bounded(bank/folder/"gameplay.txt", 32 << 10)
        after = read_bounded(demo/"borgs"/folder/"gameplay.txt", 32 << 10)
        index = json.loads(read_bounded(demo/"borgs"/folder/"source-index.json", 2 << 20))
        _, _, row = bindings[p.borg]
        proof = index[fly.KEY]
        if (b"fly-toggle=" in old or after.count(row) != 1 or not after.endswith(row) or
                index["asset_sha256"]["gameplay.txt"] != sha256(after).hexdigest() or
                (proof["source_evidence_sha256"], proof["retail_behavior_verified"]) != (fly.DIGEST, False)):
            raise ValueError(f"invalid installed Fly scope: {p.borg}")
        packet.append(struct.pack(">I", len(after))+after)
    for name, layout in presets.items():
        if read_bounded(demo/"recovery-presets"/(name+".roster"), 4096) != layout.encode("ascii"):
            raise ValueError(f"invalid installed Fly preset: {name}")
    result = run([tester.resolve(strict=True), "--installed"], input=b"".join(packet), capture_output=True, timeout=120)
    if result.returncode or result.stderr or result.stdout != b"native Fly: 19 installed models through exhaustion, toggle and refill PASS\n":
        raise ValueError("installed Fly scheduler comparison: "+result.stderr.decode("utf-8", "replace"))
    print(result.stdout.decode("ascii"), end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("tester", "roster", "demo"):
        parser.add_argument(name, type=Path)
    check(**vars(parser.parse_args()))
