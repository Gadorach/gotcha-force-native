"""Bind only normal Time Bomber's verified entry operands for the reserve trial."""
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze import retail_ko_force_cost as cost, retail_stock_operands as stock


MODEL, MEMBER, COST, HP = 0x0106, 504, 220, 220
MEMBER_SHA256 = "115a623e6f06c7edb5b9e03004247e3f6abc43af2f44b66742c01f4fff80caab"
EVIDENCE = "docs/api-map/gg4e08-world-funded-handoff.json"
EVIDENCE_SHA256 = "3c0fdde847ed1fd66784b0d28f45193b7723011f462d195707570a6655e5c521"
ROWS = b"ko-force-cost=220\nstock=dormant-b|10|on-return\nstock=dormant-x|3|on-return\n"


def qualify(image):
    from tools.analyze.retail_type32_roster import link, verify_text
    from tools.extract.retail_borg_roster import levels, source_table

    if image.sha256 != cost.SOURCE_SHA256:
        raise ValueError("unqualified Time Bomber reserve source")
    verify_text(image, cost.TEXT)
    link(image, 0x8005601C, 0x80066168)
    stock.stock_schema(image)
    root, = struct.unpack(">I", image.read(0x802DD3B4+4*(MODEL >> 8), 4, "data"))
    address = root+12*(MODEL & 255)
    if (address != 0x802DC9F4 or struct.unpack(">h", image.read(address, 2, "data")) != (COST,)
            or struct.unpack(">I", image.read(source_table(image, 0x802D0584, MODEL), 4, "data")) != (MEMBER,)
            or levels(image, MODEL)[0] != (HP, 10, 10, 2, 0, 3, 3, 1, 300)):
        raise ValueError("normal Time Bomber reserve operands changed")
    raw = cost.read_bounded(Path(__file__).resolve().parents[2]/EVIDENCE, 64 << 10)
    if sha256(raw).hexdigest() != EVIDENCE_SHA256:
        raise ValueError("funded Time Bomber entry receipt changed")
    witness = json.loads(raw)
    entry = witness["original_declared_delivery"]
    if (witness["source_dol_sha256"], witness["time_bomber_member_sha256"], entry["incoming_hp"],
            entry["incoming_cached_future_ko_cost"], entry["incoming_stock"]) != (
                cost.SOURCE_SHA256, MEMBER_SHA256, HP, COST, [10, 3]):
        raise ValueError("Time Bomber entry receipt scope disagrees")
    return {"model": "0106", "variant": 0, "member_sha256": MEMBER_SHA256, "cost": COST,
            "receipt": EVIDENCE, "receipt_sha256": EVIDENCE_SHA256, "level": 1,
            "initial_stock": [10, 3], "source_stock_channels": [0, 2],
            "scope": "dormant stock and KO-cost operands only; no native bomb or refill binding"}


def bind(model, member_index, member_digest, gameplay, battle_receipt, source):
    if model != MODEL or source is None:
        return gameplay
    rows = gameplay.splitlines()
    if (member_index != MEMBER or member_digest != MEMBER_SHA256 or source.get("member_sha256") != MEMBER_SHA256
            or source.get("receipt_sha256") != EVIDENCE_SHA256 or source.get("cost") != COST
            or source.get("variant") != 0 or source.get("initial_stock") != [10, 3]
            or not isinstance(battle_receipt, dict) or not gameplay.endswith(b"\n")
            or b"variant=normal" not in rows or b"health=220" not in rows
            or b"part-record=right-hand|7|1" not in rows or b"part-record=left-hand|11|2" not in rows
            or len([row for row in rows if row.startswith(b"melee=opening-slash|")]) != 1
            or any(row.startswith((b"ko-force-cost=", b"stock=", b"projectile=", b"release=")) for row in rows)
            or "time_bomber_reserve_test" in battle_receipt):
        raise ValueError("reserve operands need the exact normal Time Bomber melee package")
    battle_receipt["time_bomber_reserve_test"] = source
    return gameplay+ROWS
