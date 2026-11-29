"""Bind two natural-ledge operands and index the other standalone candidates."""
import argparse
from collections import Counter, defaultdict
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze.retail_code_atlas import read_bounded
from tools.extract.battle_initial_target import SOURCE_SHA256
from tools.extract.source_image import DolImage

TEST_KEY = "ground_drop_limit_test"
LEDGE = "gg4e08-natural-ledge.json"
LEDGE_SHA256 = "3c2e7cd58c113abe5b2068876c77b7e82d9128c21a518e086d0b82820093730b"
ATLAS = "gg4e08-code-atlas.json"
ATLAS_SHA256 = "1bfb0ac7d8885156336b7de2e40e0019daca170b25b4afd762bf172662f36eae"
INSTALLERS = "gg4e08-standalone-installers.json"
INSTALLERS_SHA256 = "afc01c017966b0646bba7654f052d8d2fe5fef6989bb217524e71c831608906b"
MAPS = Path(__file__).resolve().parents[2]/"docs/api-map"
BINDINGS = {0x0102: 40, 0x0600: 140}


def metadata(name, digest, limit=32 << 10):
    raw = read_bounded(MAPS/name, limit)
    if sha256(raw).hexdigest() != digest:
        raise ValueError(f"unqualified ground drop evidence: {name}")
    return json.loads(raw)


def verify_writer(image):
    # Class-config pointer, B4 scale, table +54 load, product, 674 write.
    if (image.sha256 != SOURCE_SHA256
            or image.read(0x80055DEC, 8, "text") != bytes.fromhex("808304B0C02300B4")
            or image.read(0x80055E18, 12, "text") != bytes.fromhex("C0040054EC000072D0030674")):
        raise ValueError("ground step dimension producer changed")


def census(image):
    verify_writer(image)
    atlas = metadata(ATLAS, ATLAS_SHA256, 8 << 20)
    installers = metadata(INSTALLERS, INSTALLERS_SHA256, 128 << 10)
    seen, types, by_limit, selected = set(), Counter(), defaultdict(list), {}
    if atlas["source_dol_sha256"] != SOURCE_SHA256 or installers["source_dol_sha256"] != SOURCE_SHA256:
        raise ValueError("ground step census source identity")
    for row in installers["borgs"]:
        borg, profile = row["id"], row["profile"]
        if borg in seen:
            raise ValueError("duplicate normal class in ground step census")
        seen.add(borg)
        config = int(atlas["profiles"][profile]["config"], 16)
        typ = image.read(config+1, 1, "data")[0]
        types[typ] += 1
        if typ == 0:
            raw = image.read(config+0x54, 4, "data")
            limit, = struct.unpack(">f", raw)
            if not 0 < limit <= 300 or not limit.is_integer():
                raise ValueError("unqualified type-0 step coefficient domain")
            model = int(borg.split(":")[1], 16)
            limit = int(limit)
            selected[model] = {"config": f"{config:08X}", "class_step_bits": raw.hex().upper(),
                               "unit_scale_limit": limit, "profile": profile}
            by_limit[limit].append(borg)
    if len(seen) != 206 or seen != {r["id"] for r in atlas["borgs"]} or types[0] != len(selected):
        raise ValueError("ground step census did not cover exactly the normal roster")
    return types, by_limit, selected


def qualify(image):
    from tools.analyze import retail_natural_ledge as ledge

    ledge.verify_source(image)
    evidence = metadata(LEDGE, LEDGE_SHA256)
    if (evidence["kind"], evidence["revision"], evidence["source_dol_sha256"], evidence["source_afs_sha256"],
            evidence["source_stage_member"], evidence["upper_y"], evidence["lower_y"]) != (
            "gf-retail-natural-ledge", 1, SOURCE_SHA256, ledge.s.AFS_SHA256, ledge.st42.MEMBER, 110, 10):
        raise ValueError("natural ledge binding scope changed")
    _, _, classes = census(image)
    cases = {r["borg"]: r for r in evidence["cases"]}
    proofs = {}
    for source in ledge.departure.ORDINARY:
        model, member, hp, digest, _ = source
        limit = BINDINGS[model]
        borg = f"gg4e08:{model:04x}"
        matched = cases[borg]
        if (matched["member"], matched["level_one_hp"], matched["member_sha256"], matched["step_limit"],
                classes[model]["unit_scale_limit"]) != (member, hp, digest, limit, limit):
            raise ValueError("natural ledge does not join the exact normal class")
        proofs[model] = {"source_evidence": LEDGE, "source_evidence_sha256": LEDGE_SHA256,
                         "observed_step_limit": limit, "observed_source_crossing": matched["crossing"],
                         "class_step": classes[model], "retail_behavior_verified": False}
    return proofs


def bind(model, digest, spec, gameplay, receipt, proof):
    if model not in BINDINGS:
        return gameplay
    from tools.analyze import retail_support_departure as departure

    _, _, hp, member_sha, roles = next(row for row in departure.ORDINARY if row[0] == model)
    _, size, spec_sha = roles[0]
    lines = gameplay.splitlines()

    def key(name):
        return [line for line in lines if line.startswith(name+b"=")]

    if (digest != member_sha or len(spec) != size or sha256(spec).hexdigest() != spec_sha
            or not receipt or receipt.get("source_level") != 1 or receipt.get("retail_behavior_verified") is not False
            or TEST_KEY in receipt or key(b"variant") != [b"variant=normal"] or key(b"body-record") != [b"body-record=0"]
            or not gameplay.endswith(b"\n") or key(b"health") != [f"health={hp}".encode("ascii")]
            or len(key(b"movement")) != 1 or not key(b"movement")[0].startswith(b"movement=grounded-v1|")
            or any(key(name) for name in (b"body-motion", b"cruise-boost", b"cruise-entry", b"ground-drop-limit"))
            or len(key(b"walk")) != 1 or proof.get("observed_step_limit") != BINDINGS[model]):
        raise ValueError("ground drop opt-in requires the exact normal authored walking profile")
    receipt[TEST_KEY] = dict(proof)
    return gameplay+f"ground-drop-limit={BINDINGS[model]}\n".encode("ascii")


def export(dol, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("ground step census output already exists")
    from tools.analyze.retail_projectile_census import encode

    image = DolImage(read_bounded(dol, 8 << 20), SOURCE_SHA256)
    types, by_limit, _ = census(image)
    buckets = [{"unit_scale_limit": limit, "count": len(borgs), "strict_100_unit_drop_at_unit_scale": limit<100,
                "members": borgs} for limit, borgs in sorted(by_limit.items())]
    with output.open("xb") as stream:
        stream.write(encode({"kind": "gf-retail-ground-step-census", "revision": 1, "source_dol_sha256": SOURCE_SHA256,
                             "prior_receipts": {ATLAS: ATLAS_SHA256, INSTALLERS: INSTALLERS_SHA256},
                             "standalone_normal_count": sum(types.values()), "selected_movement_types": dict(sorted(types.items())),
                             "type_0_unit_scale_candidates": buckets, "runtime_scale_verified_for_census": False,
                             "floor_and_landing_not_inferred": True}, expanded=("type_0_unit_scale_candidates",)))
    print(f"Ground step census: {sum(types.values())} standalone selections, {types[0]} type-0 coefficient candidates")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dol", type=Path)
    parser.add_argument("output", type=Path)
    export(**vars(parser.parse_args()))
