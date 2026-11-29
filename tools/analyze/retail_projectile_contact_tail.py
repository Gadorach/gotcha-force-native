"""Scope the portable slot-hold policy to reviewed normal single type-0 releases."""
from dataclasses import dataclass
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze.retail_action_links import direct_branch
from tools.analyze.retail_code_atlas import read_bounded
from tools.extract.battle_initial_target import SOURCE_SHA256


@dataclass(frozen=True)
class Route:
    key: int
    release: int
    debit: int
    amount: int
    member: str
    debit_word: int = 0x38C00001


ORIGINAL_ROUTES = {
    0x0800: Route(12, 0x80076C10, 0x80076BFC, 0x802D6270,
                  "a46ff3f12c1ceffc0c8ee51981060b1df35ac1b151a5f3384caa4972051c449b"),
    0x0801: Route(125, 0x800A403C, 0x800A4028, 0x802F7C30,
                  "8f1b062abff2cbee164545b04f0334b9f124801cd624251f36aec1457b66bcd1"),
    0x0802: Route(45, 0x8013D77C, 0x8013D74C, 0x80339E18,
                  "60cdc85a8b4b3f09da6b669cce05a315e0946140bea1023391a96d1f3159f57d"),
}
COHORT_ROUTES = {
    0x0103: Route(38, 0x80131508, 0x801314F4, 0x80336340,
                  "fec6a01dd2e5427aa77644b7c9ae7d8a7d873d7f42f0e9d051388cbc510f19ee"),
    0x0900: Route(24, 0x80079CC8, 0x80079C8C, 0x802D6930,
                  "4c6e3c73caf7640ca7b119644c96dd8fcc44304717dcaf1509d367e8f5902f16", 0x981F0540),
    0x0901: Route(101, 0x8014DA24, 0x8014DA10, 0x80340B78,
                  "a72d7c20af124e63981db20d91dcb68d36589597427bfac2f8db9c3b50fcbb38", 0x981F0540),
    0x0902: Route(102, 0x8015DE50, 0x8015DE20, 0x80348910,
                  "d04b4df7ea1be145b31d2c2fa5ea84dd49742646293c4c7ee49a5ac4283780b3", 0x981F0540),
    0x0903: Route(104, 0x80151F54, 0x80151F24, 0x80341C00,
                  "ab4a9f4c710920eb04c584e5f388f9787d2bb97f367d1a98f58285a9c05e3dea", 0x981F0540),
    0x0906: Route(106, 0x801A1B48, 0x801A1B18, 0x803785E8,
                  "351bd1f02219b0e68eb1c674c6a3c6763f847dfe9ad727aa02b1470ccf4d5208", 0x980306EF),
    0x0907: Route(108, 0x801B4448, 0x801B4418, 0x80381448,
                  "a178b441d228d0410b106ec8cae06a30f7aef376d07b1d5a3cdf7f28c7765f80", 0x981F0540),
    0x0908: Route(99, 0x80079CD8, 0x80079C8C, 0x802D6930,
                  "796171e881e077397262dbe6448487f9d8c5372d86bfb9582e375d279073cb03", 0x981F0540),
    0x0909: Route(103, 0x8015DE60, 0x8015DE20, 0x80348910,
                  "fd340635aa8b6c449dab375e67d5e4d73216f7efc748348973b4ed0c456a71a8", 0x981F0540),
    0x090A: Route(105, 0x80151F64, 0x80151F24, 0x80341C00,
                  "c07ade6fecbaf3cc750c42ec5e8b6dd3dc6887b81f35f3a1044121107f13c0ec", 0x981F0540),
    0x090C: Route(109, 0x801B4458, 0x801B4418, 0x80381448,
                  "5befd7a76ca76dde6da445d900695ce9c35660c38ed1000a1b90cadc9e4c393f", 0x981F0540),
    0x090D: Route(100, 0x80079CE8, 0x80079C8C, 0x802D6930,
                  "2db5f9a71a12d767fe72dfb085b41de8a674b09ca3c2903276c42f08392dff86", 0x981F0540),
}
ROUTES = {**ORIGINAL_ROUTES, **COHORT_ROUTES}
EVIDENCE = "docs/api-map/gg4e08-type0-contact.json"
EVIDENCE_SHA256 = "062a675dcf556775f610789cade7069fd0a355a9eab7828891c5fec0e0d3d337"
COHORT = "docs/api-map/gg4e08-type0-contact-cohort.json"
COHORT_SHA256 = "64a93a1058988c4e3d20162354f9752c94d98edd9f1d00beb7f54931d09df83e"
POLICY = b"actor-contact=shot|stop-and-hold-slot|3\n"


def _receipt(path, default, digest, kind, limit):
    raw = read_bounded(path if path is not None else Path(__file__).resolve().parents[2]/default, limit)
    if sha256(raw).hexdigest() != digest:
        raise ValueError("unqualified type-0 contact-tail evidence or source")
    receipt = json.loads(raw)
    if (receipt["kind"], receipt["revision"], receipt["source_dol_sha256"]) != (kind, 1, SOURCE_SHA256):
        raise ValueError("unexpected type-0 contact-tail evidence identity")
    return receipt


def _proof(image, model, route, path, digest):
    for site, value, target in ((route.release, 0x38800000 | route.key, 0x80082824),
                                (route.debit, route.debit_word, 0x8006DBE0)):
        operand, branch = struct.unpack(">II", image.read(site-4, 8, "text"))
        if operand != value or branch & 0xFC000003 != 0x48000001 or direct_branch(site, branch) != target:
            raise ValueError(f"type-0 contact-tail release or debit changed: {model:04X}")
    return {
        "scope": "normal authored ordinary B, carrier slot return after accepted contact only",
        "source_factory_family": "type-0", "source_factory_key": route.key, "source_release_site": f"{route.release:08X}",
        "source_debit_site": f"{route.debit:08X}", "source_evidence": path, "source_evidence_sha256": digest,
        "native_policy": "stop-and-hold-slot", "carrier_return_visits": 3, "retail_behavior_verified": False,
    }


def qualify(image, path=None, cohort_path=None):
    if image.sha256 != SOURCE_SHA256:
        raise ValueError("unqualified type-0 contact-tail evidence or source")
    receipt = _receipt(path, EVIDENCE, EVIDENCE_SHA256, "gf-retail-type0-contact", 16 << 10)
    cohort = _receipt(cohort_path, COHORT, COHORT_SHA256, "gf-retail-type0-contact-cohort", 64 << 10)
    out = {}
    for (model, route), pilot in zip(ORIGINAL_ROUTES.items(), receipt["pilots"], strict=True):
        missing, repeat, accepted = pilot["cases"]
        if (pilot["borg"], pilot["key"], pilot["source"]["static_release_site"],
                accepted["case"], accepted["original_amount_record"], accepted["carrier_and_descriptor_return_visit"],
                accepted["first_followup"]["attack_count"], accepted["first_followup"]["phase"]) != (
                f"gg4e08:{model:04x}", route.key, f"{route.release:08X}", "accepted-contact",
                f"{route.amount:08X}", 3, 0, 2) or any(
                    row["hp_writer_reached"] or row["first_followup"]["attack_count"] != 1 for row in (missing, repeat)):
            raise ValueError("type-0 contact-tail evidence lost the stop and separate return")
        out[model] = _proof(image, model, route, EVIDENCE, EVIDENCE_SHA256)
    exact = {(r["borg"], r["key"]): r for r in cohort["cases"]}
    for model, route in COHORT_ROUTES.items():
        pilot = exact[f"gg4e08:{model:04x}", route.key]
        miss, duplicate, accepted = pilot["cases"]
        if (f"{route.release:08X}" not in pilot["static_call_sites"] or f"{route.amount:08X}" != pilot["amount_record"]
                or (miss["case"], duplicate["case"], accepted["case"]) != ("miss", "duplicate-token", "accepted-contact")
                or any(r["damage"] or r["token_cursor"] or r["carrier_return_followup"] is not None for r in (miss, duplicate))
                or not accepted["damage"] or (accepted["token_cursor"], accepted["shape_return_followup"],
                                              accepted["carrier_return_followup"]) != (1, 1, 3)):
            raise ValueError("type-0 cohort lost the exact normal opening or contact tail")
        out[model] = _proof(image, model, route, COHORT, COHORT_SHA256)
    return out


def bind(model, member_digest, gameplay, receipt, evidence):
    if model not in ROUTES:
        return gameplay
    route = ROUTES[model]
    lines = gameplay.splitlines()
    # Gold Hero's normal/model-gated single-shot emitter records the handler
    # entry rather than the exact factory call. Do not accept his other form.
    origin_matches = (receipt.get("source_release_entry") == "8013D600" and
                      receipt.get("source_model_gated_muzzle") == "only model 0802; form 0803 would request 34") if model == 0x0802 else (
                      receipt.get("source_release_site") == f"{route.release:08X}")
    if (member_digest != route.member or not origin_matches
            or (receipt.get("body_binding"), receipt.get("source_level")) != ("strict record zero", 1)
            or (receipt.get("source_normal_factory_family"), receipt.get("source_normal_factory_key"),
                receipt.get("source_debit_site")) != ("type-0", route.key, f"{route.debit:08X}")
            or receipt.get("reaction_releases") != {"basic-shot": [("type-0", route.key)]}
            or receipt.get("ordered_factory_calls")
            or receipt.get("retail_behavior_verified") is not False):
        raise ValueError("type-0 contact-tail test needs the exact normal authored paid release")
    release = f"release=basic-shot|{receipt['native_timing']['release_tick']}|shot-stock|1|shot".encode("ascii")
    if (lines.count(b"variant=normal") != 1 or lines.count(b"body-record=0") != 1
            or [r for r in lines if r.startswith(b"release=")] != [release]
            or sum(r.startswith(b"projectile=shot|") for r in lines) != 1
            or any(r.startswith((b"release-followup=", b"held-fire=", b"actor-contact=shot|")) for r in lines)
            or "projectile_contact_tail_test" in receipt):
        raise ValueError("type-0 contact-tail test cannot replace or widen the ordinary release")
    receipt["projectile_contact_tail_test"] = {**evidence[model], "move": "basic-shot", "projectile": "shot"}
    return gameplay + POLICY
