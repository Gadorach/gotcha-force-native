"""Bind named natural-ledge operands without promoting the standalone census."""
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
SHORT_TEST_KEY = "ground_drop_short_ledge_test"
LEDGE = "gg4e08-natural-ledge.json"
LEDGE_SHA256 = "3c2e7cd58c113abe5b2068876c77b7e82d9128c21a518e086d0b82820093730b"
SHORT_LEDGE = "gg4e08-ledge-thresholds.json"
SHORT_LEDGE_SHA256 = "141eac346a13cf3f75288314a07948dc906f6e02b2d181d1c08aeddd9eab811f"
ATLAS = "gg4e08-code-atlas.json"
ATLAS_SHA256 = "1bfb0ac7d8885156336b7de2e40e0019daca170b25b4afd762bf172662f36eae"
INSTALLERS = "gg4e08-standalone-installers.json"
INSTALLERS_SHA256 = "afc01c017966b0646bba7654f052d8d2fe5fef6989bb217524e71c831608906b"
MAPS = Path(__file__).resolve().parents[2]/"docs/api-map"
BINDINGS = {0x0102: 40, 0x0600: 140}
P076_LEDGE = "gg4e08-ledge-p076.json"
P076_LEDGE_SHA256 = "1912a5a9cbf419ad13168ab959c642e7afe0be3e2582428ca612ac3eac00c9ef"
P076_BINDINGS = {0x0608: 140, 0x0616: 140, 0x061C: 140}
# Model -> observed limit, stage member, drop, normal actor-role digest.
SHORT_BINDINGS = {
    0x000A: (40, 446, 45, "bd5c6a7611df76737868e6d34580ff4e8dc464e288d23340c753e3f45cfec6c5"),
    0x0004: (50, 446, 50, "7ada930c6b4c3b5341b582b0289e8ac3641785ef9b9a747bbca490818844c08e"),
    0x0501: (70, 444, 70, "05221cb8d1c9ef0a8b71e5a0cfad83afe0fef6a89cf0534cb80d82ed2df86864"),
}
P125_LEDGE = "gg4e08-ledge-p125.json"
P125_LEDGE_SHA256 = "92fdd481660781969414fd0f3d44664433c86236c50848198dbcd98abf06aed0"
P125_SPEC_SHA = {
    0x0900: "409d8ba4bb1c7d8c173f9700350f432a4110c2b12ec410798e615e54d9883c88",
    0x0908: "c48c9ba271d08711bba0a01d5558ac7a7f60703696176e2ee04f946ed157f2e8",
    0x090D: "70e6ba9173fcd6506605b419441fa0d67f4f86c002c7a445350e2e42794a173b",
}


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


def short_witnesses(evidence, classes):
    from tools.analyze import retail_ledge_thresholds as short

    if (evidence["kind"], evidence["revision"], evidence["source_dol_sha256"], evidence["source_afs_sha256"],
            evidence["native_default_limit"], evidence["prior_receipts"]) != (
            "gf-retail-ledge-thresholds", 1, SOURCE_SHA256, short.s.AFS_SHA256, 45, short.PRIOR):
        raise ValueError("short ledge binding scope changed")
    proof = {}
    identities = {source[0]: source for source in short.cohort.CASES}
    for model, (limit, stage, drop, _) in SHORT_BINDINGS.items():
        _, member, hp, _, config, _, digest = identities[model]
        borg = f"gg4e08:{model:04x}"
        matches = [a for row in evidence["routes"] if (row["stage_member"], row["drop_height"]) == (stage, drop)
                   for a in row["actors"] if a["borg"] == borg]
        cls = classes[model]
        if len(matches) != 1:
            raise ValueError("short ledge binding needs exactly one named crossing")
        observed = matches[0]
        edge = observed["crossing"]
        keeps = observed["source_keeps_upper_y"]
        default = observed["native_default_keeps_upper_y"]
        if ((observed["member"], observed["level_one_hp"], observed["member_sha256"], observed["normal_spec_record"],
             observed["observed_unscaled_limit"], observed["live_class_config"], observed["class_profile"],
             cls["unit_scale_limit"], cls["config"], edge["limit_bits"]) != (
                member, hp, digest, 0, limit, config, cls["profile"], limit, config, cls["class_step_bits"])
                or keeps is not (drop > limit) or default is not (drop > 45) or keeps == default
                or not 1 <= edge["visit"] <= 220):
            raise ValueError("short ledge does not distinguish the exact normal limit from default")
        proof[model] = {"source_evidence": SHORT_LEDGE, "source_evidence_sha256": SHORT_LEDGE_SHA256,
                        "source_stage_member": stage, "observed_drop_height": drop, "observed_step_limit": limit,
                        "observed_source_crossing": edge["visit"], "source_keeps_upper_y": keeps,
                        "native_default_keeps_upper_y": default, "class_step": cls, "retail_behavior_verified": False}
    return proof


def qualify_short(image):
    from tools.analyze import retail_natural_ledge as ledge

    ledge.verify_source(image)
    _, _, classes = census(image)
    return short_witnesses(metadata(SHORT_LEDGE, SHORT_LEDGE_SHA256), classes)


def p125_witnesses(evidence, classes):
    from tools.analyze import retail_ledge_p125 as p125

    if (evidence["kind"], evidence["revision"], evidence["source_dol_sha256"], evidence["source_afs_sha256"],
            evidence["controller_profile"], evidence["stage_member"], evidence["flat_drop"], evidence["native_default_limit"],
            evidence["native_matched_flat_endpoints"], evidence["prior_receipts"]) != (
            "gf-retail-ledge-p125", 1, SOURCE_SHA256, p125.s.AFS_SHA256, "p125", 446, 45, 45, 4, p125.PRIOR):
        raise ValueError("p125 ledge binding scope changed")
    slope, flat = evidence["cases"]
    if [slope["start"], flat["start"]] != list(map(list, p125.STARTS)):
        raise ValueError("p125 ledge lost its same-edge alignment control")
    proofs = {}
    for pilot, ramp, drop in zip(p125.live.INLETS, slope["cases"][:3], flat["cases"][:3], strict=True):
        model = pilot.model
        cls = classes[model]
        for row in (ramp, drop):
            if ((row["borg"], row["member"], row["member_sha256"], row["normal_spec_record"], row["normal_spec_sha256"],
                 row["live_class_config"], row["class_profile"], row["observed_unscaled_limit"],
                 cls["profile"], cls["config"], cls["unit_scale_limit"], row["crossing"]["limit_bits"]) != (
                    pilot.borg, pilot.member, pilot.member_digest, 0, P125_SPEC_SHA[model],
                    p125.live.CONFIG, "p125", 40, "p125", p125.live.CONFIG, 40, cls["class_step_bits"])):
                raise ValueError("p125 ledge changed its exact normal member or spec")
        within = ramp["crossing"]
        step = drop["crossing"]
        if (ramp["source_keeps_upper_y"] is not False or within["to_floor"] != "423F95E6"
                or drop["source_keeps_upper_y"] is not True or drop["native_default_keeps_upper_y"] is not False
                or (step["from_floor"], step["to_floor"], step["actor_root"][1]) != ("42480000", "40A00000", "42480000")
                or step["next_actor_pass"]["selector"] != 6):
            raise ValueError("p125 ledge lost the slope control or flat-drop verdict")
        proofs[model] = {
            "source_evidence": P125_LEDGE, "source_evidence_sha256": P125_LEDGE_SHA256,
            "source_stage_member": 446, "observed_drop_height": 45, "observed_step_limit": 40,
            "observed_source_crossing": step["visit"], "source_keeps_upper_y": True,
            "native_default_keeps_upper_y": False, "class_step": cls, "retail_behavior_verified": False,
        }
    return proofs


def qualify_short_extended(image):
    earlier = qualify_short(image)
    _, _, classes = census(image)
    return {**earlier, **p125_witnesses(metadata(P125_LEDGE, P125_LEDGE_SHA256), classes)}


def p076_witnesses(evidence, classes):
    from tools.analyze import retail_ledge_p076 as p076

    if (evidence["kind"], evidence["revision"], evidence["source_dol_sha256"], evidence["controller_profile"],
            evidence["source_afs_sha256"], evidence["prior_receipts"], evidence["native_matched_endpoints"]) != (
            "gf-retail-ledge-p076", 1, SOURCE_SHA256, "p076", p076.s.AFS_SHA256, p076.PRIOR, 8):
        raise ValueError("p076 ledge binding scope changed")
    proofs = {}
    for pilot, actor, under, over in zip(p076.rifle.INLETS, evidence["actors"], evidence["routes"][0]["cases"],
                                         evidence["routes"][1]["cases"], strict=True):
        cls = classes[pilot.model]
        if ((actor["borg"], actor["member"], actor["member_sha256"], actor["normal_spec_sha256"],
             actor["normal_spec_record"], actor["live_class_config"], actor["observed_unscaled_limit"],
             cls["profile"], cls["config"], cls["unit_scale_limit"]) != (
                 pilot.borg, pilot.member, pilot.member_sha, pilot.spec_sha, 0, p076.rifle.CONFIG, 140,
                 "p076", p076.rifle.CONFIG, 140)
                 or (under["borg"], over["borg"]) != (pilot.borg, pilot.borg)):
            raise ValueError("p076 ledge changed its exact normal member or spec")
        for route, result, height, expected_fall in zip(evidence["routes"], (under, over), (100, 185), (False, True), strict=True):
            edge = result["crossing"]
            floors = tuple(p076.d.scalar(edge[k]) for k in ("floor_from", "floor_to"))
            root_y = p076.d.scalar(edge["actor_root"][1])
            if (route["drop_height"] != height or route["stage_member"] != (473 if height == 100 else 444)
                    or floors[0]-floors[1] != height or edge["scale_applied_limit"] != cls["class_step_bits"]
                    or root_y != floors[0 if expected_fall else 1] or result["source_falls"] is not expected_fall
                    or result["default_falls"] is not True):
                raise ValueError("p076 ledge lost its within-limit and over-limit controls")
        if pilot.model in P076_BINDINGS:
            proofs[pilot.model] = {
                "source_evidence": P076_LEDGE, "source_evidence_sha256": P076_LEDGE_SHA256,
                "observed_step_limit": 140, "class_step": cls, "retail_behavior_verified": False,
                "observed_crossings": [{"drop_height": route["drop_height"], "stage_member": route["stage_member"],
                                        "source_falls": record["source_falls"], "visit": record["crossing"]["visit"]}
                                       for route, record in zip(evidence["routes"], (under, over), strict=True)],
            }
    return proofs


def qualify_extended(image):
    earlier = qualify(image)
    _, _, classes = census(image)
    return {**earlier, **p076_witnesses(metadata(P076_LEDGE, P076_LEDGE_SHA256), classes)}


def bind(model, digest, spec, gameplay, receipt, proof):
    if model in BINDINGS:
        from tools.analyze import retail_support_departure as departure

        _, _, hp, member_sha, roles = next(row for row in departure.ORDINARY if row[0] == model)
        _, size, spec_sha = roles[0]
        key_name, limit = TEST_KEY, BINDINGS[model]
    elif model in P076_BINDINGS:
        from tools.analyze import retail_ledge_p076 as p076

        pilot = next(row for row in p076.rifle.INLETS if row.model == model)
        if (proof.get("source_evidence"), proof.get("source_evidence_sha256")) != (P076_LEDGE, P076_LEDGE_SHA256):
            raise ValueError("p076 ledge opt-in requires its pinned crossing evidence")
        hp, size, member_sha, spec_sha = 500, 432, pilot.member_sha, pilot.spec_sha
        key_name, limit = TEST_KEY, P076_BINDINGS[model]
    elif model in SHORT_BINDINGS:
        from tools.analyze import retail_ledge_cohort as cohort

        _, _, hp, _, _, sizes, member_sha = next(row for row in cohort.CASES if row[0] == model)
        limit, stage, drop, spec_sha = SHORT_BINDINGS[model]
        if (proof.get("source_evidence"), proof.get("source_evidence_sha256"),
                proof.get("source_stage_member"), proof.get("observed_drop_height")) != (SHORT_LEDGE, SHORT_LEDGE_SHA256, stage, drop):
            raise ValueError("short ledge opt-in requires its pinned crossing evidence")
        size, key_name = sizes[0], SHORT_TEST_KEY
    elif model in P125_SPEC_SHA:
        from tools.analyze import retail_live_b_p125 as p125

        pilot = next(row for row in p125.INLETS if row.model == model)
        if (proof.get("source_evidence"), proof.get("source_evidence_sha256"),
                proof.get("source_stage_member"), proof.get("observed_drop_height")) != (P125_LEDGE, P125_LEDGE_SHA256, 446, 45):
            raise ValueError("p125 ledge opt-in requires its pinned 45-unit crossing")
        hp, size, member_sha, spec_sha = pilot.hp, 432, pilot.member_digest, P125_SPEC_SHA[model]
        key_name, limit = SHORT_TEST_KEY, 40
    else:
        return gameplay
    lines = gameplay.splitlines()

    def key(name):
        return [line for line in lines if line.startswith(name+b"=")]

    level_one = bool(receipt and receipt.get("source_level") == 1)
    if model == 0x0004 and receipt and "source_level" not in receipt:
        # The authored X stance receipt describes the charge, not its HP
        # level. The pinned member/spec and health row establish it here.
        entry = receipt.get("source_profile") or {}
        level_one = (entry.get("button"), entry.get("entry_leaf"), receipt.get("preview_clip")) == ("x", "80162804", "none")
    if (digest != member_sha or len(spec) != size or sha256(spec).hexdigest() != spec_sha
             or not level_one or receipt.get("retail_behavior_verified") is not False
             or TEST_KEY in receipt or SHORT_TEST_KEY in receipt
             or key(b"variant") != [b"variant=normal"] or key(b"body-record") != [b"body-record=0"]
            or not gameplay.endswith(b"\n") or key(b"health") != [f"health={hp}".encode("ascii")]
            or len(key(b"movement")) != 1 or not key(b"movement")[0].startswith(b"movement=grounded-v1|")
             or any(key(name) for name in (b"body-motion", b"cruise-boost", b"cruise-entry",
                                           b"ground-drop-limit", b"scaled-ground-drop-limit"))
             or len(key(b"walk")) != 1 or proof.get("observed_step_limit") != limit):
        raise ValueError("ground drop opt-in requires the exact normal authored walking profile")
    if key_name == TEST_KEY:
        receipt[key_name] = dict(proof)
    return gameplay+f"ground-drop-limit={limit}\n".encode("ascii")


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
