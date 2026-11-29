"""Opt exact installed normal actors into the authored Fly Battle Test."""
from hashlib import sha256
import json
import re

from tools.analyze.retail_code_atlas import read_bounded
from tools.analyze import retail_type2_fly_cohort as fly
from tools.extract.battle_recovery_presets import _layout

RECEIPT = "gg4e08-type2-fly-cohort.json"
DIGEST = "c776ffbde15bdcf3ae56883df7dc7205d2888bdf791e925aa9630b125ce928c0"
GLIDE = "gg4e08-type2-glide-cohort.json"
KEY = "native_fly_toggle_test"


def plan(bank, ids):
    s = fly.s
    live = s.read_metadata(s.MAPS/RECEIPT, DIGEST)
    glide = s.read_metadata(s.MAPS/GLIDE, fly.PRIOR[GLIDE])
    if (live["source_dol_sha256"], live["movement_type"], live["resource_policy"], live["prior_receipts"][GLIDE]) != (
            s.SOURCE_SHA256, 2, 2, fly.PRIOR[GLIDE]):
        raise ValueError("unqualified normal Fly source evidence")
    cap, increment = glide["meter_capacity"], glide["grounded_or_airborne_refill_increment"]
    _, _, handoff, active = glide["archived_costs"]
    bindings, presets = {}, {}
    for l, g in zip(live["pilots"], glide["pilots"], strict=True):
        borg, profile = l["borg"], l["profile"]
        if (g["borg"], g["profile"]) != (borg, profile) or borg in bindings:
            raise ValueError("Fly receipt lost its exact normal installation")
        if borg not in ids:
            continue
        package = bank/borg.replace(":", "-")
        filenames = ("gameplay.txt", "borg.manifest", "source-index.json")
        if package.is_symlink() or any((package/name).is_symlink() for name in filenames):
            raise ValueError(f"linked Fly input package: {borg}")
        rules, manifest, raw = (read_bounded(package/name, limit) for name, limit in zip(filenames, (32 << 10, 16 << 10, 2 << 20)))
        index = json.loads(raw)
        if (not isinstance(index, dict) or not isinstance(index.get("asset_sha256"), dict)
                or (index.get("id"), index.get("variant"), index.get("member_sha256"),
                                           index.get("asset_sha256", {}).get("gameplay.txt")) != (
                borg, 0, g["archive"]["member_sha256"], sha256(rules).hexdigest())):
            raise ValueError(f"Fly needs the exact unedited normal extraction: {borg}")
        lines = rules.splitlines()
        if (not rules.endswith(b"\n") or manifest.splitlines().count(f"id={borg}".encode("ascii")) != 1 or
                lines.count(b"variant=normal") != 1 or lines.count(b"body-record=0") != 1 or
                lines.count(b"air-action-budget=6") != 1 or
                sum(row.startswith(b"movement=grounded-v1|") for row in lines) != 1 or
                any(row.startswith((b"fly-toggle=", b"powered-flight=", b"cruise-boost=", b"charge=")) or
                    row.startswith(b"move=") and row.split(b"|")[1:2] != [b"b"] for row in lines)):
            raise ValueError(f"Fly cannot replace another X move or mobility rule: {borg}")
        cases = [c for c in l["cases"] if c["x_start"] is not None]
        windup = {c["handoff"]-c["x_start"] for c in cases}
        recovery = {next(n for n, phase, _ in c["phases"] if n > c["recovery"] and phase == 6)-c["recovery"] for c in cases}
        if len(cases) != 4 or windup != {4} or len(recovery) != 1 or not recovery <= {23, 31, 41, 51}:
            raise ValueError(f"Fly timing is not shared by the declared routes: {borg}")
        cooldown, = recovery
        row = f"fly-toggle={cap}|{increment}|{handoff}|{active}|4|{cooldown}|3\n".encode("ascii")
        bindings[borg] = (sha256(rules).hexdigest(), sha256(raw).hexdigest(), row)
        name = next((row[5:].decode("ascii", "ignore") for row in manifest.splitlines() if row.startswith(b"name=")), "")
        label = re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")[:36]
        preset = f"opt-fly-{borg[7:]}" + (f"-{label}" if label else "")
        presets[preset] = _layout("example:workshop", borg, 1, opponent="jump-first", other="jump-second")
    if not bindings:
        raise ValueError("no qualified normal Fly packages in this roster")
    return bindings, presets


def annotate(raw, original_hash, new_gameplay, row):
    if sha256(raw).hexdigest() != original_hash:
        raise ValueError("Fly source index changed during the demo copy")
    index = json.loads(raw)
    if KEY in index:
        raise ValueError("Fly cannot overwrite another opt-in proof")
    index["asset_sha256"]["gameplay.txt"] = sha256(new_gameplay).hexdigest()
    index[KEY] = {"source_evidence": RECEIPT, "source_evidence_sha256": DIGEST,
                  "native_rule": row.decode("ascii").strip(), "retail_behavior_verified": False,
                  "scope": "meter and toggle timing; authored motion; no Fly combat"}
    return (json.dumps(index, ensure_ascii=True, sort_keys=True, indent=2)+"\n").encode("ascii")
