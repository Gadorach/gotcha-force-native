"""Opt three exact normal p125 packages into separate air-point accounting."""
from hashlib import sha256
import json
from pathlib import Path

from tools.analyze import retail_sasuke_air_point_policy as shared
from tools.analyze.retail_code_atlas import read_bounded

KEY = "p125_air_points_test"
MODELS = (0x0900, 0x0908, 0x090D)
EVIDENCE = "docs/api-map/gg4e08-p125-air-points.json"
EVIDENCE_SHA256 = "2d52f7f55236d7ed9953efbdda1a4415d5add74d6f937b719e5bbfe9d31f86ff"


def qualify(image, path=None):
    from tools.analyze import retail_p125_air as p125
    from tools.analyze import retail_live_b_p125 as normal

    raw = read_bounded(path if path is not None else Path(__file__).resolve().parents[2]/EVIDENCE, 32 << 10)
    if sha256(raw).hexdigest() != EVIDENCE_SHA256 or image.sha256 != shared.SOURCE_SHA256:
        raise ValueError("unqualified p125 air-point evidence or source")
    shared.verify_count_stores(image)
    data = json.loads(raw)
    if (data["kind"], data["revision"], data["source_dol_sha256"], data["source_afs_sha256"], data["prior_receipts"],
            data["controller_profile"], data["air_point_limit"], data["bounded_branch_observations"],
            data["returning_world_visits"]) != (
            "gf-retail-p125-air-points", 1, shared.SOURCE_SHA256, p125.s.AFS_SHA256, p125.PRIOR,
            "p125", 3, 201, 324):
        raise ValueError("p125 air-point receipt escaped its measured scope")
    edges, world = data["original_edges"], data["live_jump"]
    landing = {row["visit"]: row for row in world["samples"]}
    if ([(r["used_at_request"], r["accepted_with_flick"], r["used_after_windup_entry"])
          for r in edges["dash_gates_and_entries"]] != [(0, True, 1), (1, True, 1), (2, True, 2), (3, True, 3)]
            or [(r["at_landing_entry"], r["at_next_grounded_resource_visit"]) for r in edges["landing_and_reset"]] !=
            [(1, 0), (3, 0)]
            or (world["landing_entry"], world["first_grounded_reset"], landing[78]["points_used"], landing[79]["points_used"]) !=
            (78, 79, 1, 0)):
        raise ValueError("p125 air-point seed or live landing reset changed")
    out = {}
    for model, actor, pilot in zip(MODELS, data["pilots"], normal.INLETS, strict=True):
        if (actor["borg"], actor["member"], actor["normal_member_sha256"], actor["normal_spec_record"],
                actor["class_profile"], actor["live_class_config"]) != (
                pilot.borg, pilot.member, pilot.member_digest, 0, "p125", normal.CONFIG) or pilot.model != model:
            raise ValueError("p125 air-point proof lost the exact normal installer")
        out[model] = {
            "scope": "exact normal p125 authored movement; separate point accounting only",
            "source_evidence": EVIDENCE, "source_evidence_sha256": EVIDENCE_SHA256,
            "normal_member_sha256": pilot.member_digest, "normal_spec_sha256": actor["normal_spec_sha256"],
            "point_limit": 3, "dash_policy": "seed-if-zero", "reset_policy": "next-grounded-update",
            "retail_behavior_verified": False,
        }
    return out


def bind(model, digest, spec, gameplay, receipt, proof):
    if model not in MODELS:
        return gameplay
    if ((proof.get("source_evidence"), proof.get("source_evidence_sha256"), proof.get("point_limit")) !=
        (EVIDENCE, EVIDENCE_SHA256, 3) or digest != proof["normal_member_sha256"]
            or len(spec) != 432 or spec[0x9F] != 3 or sha256(spec).hexdigest() != proof["normal_spec_sha256"]
            or not receipt or receipt.get("body_binding") != "strict record zero"):
        raise ValueError("p125 air-point opt-in needs the exact normal member and actor record")
    return shared.bind_rows(gameplay, receipt, proof, KEY)
