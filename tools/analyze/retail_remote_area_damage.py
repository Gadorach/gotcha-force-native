"""Join the loaded key-20 amount operands to their original HP writes."""
import argparse
from dataclasses import dataclass, replace
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run

from tools.analyze import damage_amount_model as model
from tools.analyze import retail_remote_area_geometry as geometry
from tools.analyze.retail_remote_receiver_binding import Report

s = geometry.s
GEOMETRY = "gg4e08-remote-area-geometry.json"
SELECTORS = "borg-damage-selectors.json"
AMOUNT = "damage-amount-model.json"
PRIOR = {**geometry.PRIOR,
         GEOMETRY: "d9cf3ce1f4c374ed962aa6143d4ad4b9b22fcb5c49dd6590aa0c12f9722470f5",
         SELECTORS: "5ec36db487d4d82f310e0ef22ca314f5725a5fb85ced31f89f7791833bee35ce",
         AMOUNT: "25368c2e3cb012bab7596cc2e53f55009b0013885bc7bd4275b5a4a8aef0364a"}
TEXT = (
    (0x8003CD5C, 1512, "7c752eea0cdf04fbe970796f80ffe1bd98ea2ef6edebea6e33cd1d3462355792"),
    (0x8002F020, 480, "14f29c7f1a0dc3b196e2991c1eb48e2825fbccfdb904260dac511644f4be0f74"),
)
ROW = 0x802C49E8
CASES = ((2, 1, 4), (3, 2, 4), (5, 3, 4), (8, 0, 17))
MODELS = ("000A", "0107", "0807")
ARMS = ("retained-inlet", "quarter-exemption", "carrier-relative-two", "receiver-tier-two",
        "tier-two-exempt", "half-receiver-hp-mirror", "zero-raw-power", "receiver-relative-two",
        "receiver-team-setting-sixteen")
ONE, TWO = "3F800000", "40000000"
f32, rounded, bits = geometry.f32, geometry.rounded, geometry.bits


def uint(word):
    if re.fullmatch(r"[0-9]{1,6}", word) is None:
        raise ValueError("invalid damage observation integer")
    return int(word)


def word_hex(word, size):
    if re.fullmatch(rf"[0-9A-F]{{{size}}}", word) is None:
        raise ValueError("invalid damage observation word")
    return int(word, 16)


@dataclass(frozen=True)
class Actor:
    team: int
    slot: int
    model: str
    bank: int
    rank: int
    setting: int
    hp_cap: int
    live_hp: int
    mirrored_hp: int
    force: int
    force_cap: int
    double_half: int
    tier: int
    selectors: tuple[int, int, int]
    relative: str
    flags: int


@dataclass(frozen=True)
class Hit:
    raw: int
    hp_row: int
    force_row: int
    flags: int
    tier_flags: int
    carrier_relative: str
    mode: int
    actual_kind: int
    quarter_team: int
    actual_flags: int


def verify_source(image):
    geometry.verify_source(image)
    model.recover_finalizer(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x8002F108, 0x8003CD5C), (0x8002F1D8, 0x8003D344),
                         (0x8003CFF4, 0x80066298), (0x8003D008, 0x80066298)):
        s.link(image, site, target)
    row = image.read(ROW, 24, "data")
    if (int.from_bytes(row[:2], "big"), row[6], row[7], row[16:20]) != (20, 0, 0, bytes.fromhex("00600000")):
        raise ValueError("key-20 amount row changed")


def read_actor(rows, visit, role, slot, selectors):
    d = rows.take("remote-damage-actor", (visit, role), 17)
    force_selector = uint(rows.take("remote-damage-force-selector", (visit, role), 1)[0])
    team, actual_slot = map(uint, d[:2])
    section = list(map(uint, d[3:15]))
    bank, rank, setting, cap, hp, hp_mirror, force, force_cap, buff, tier, sel_class, sel_hp = section
    selected = (sel_class, sel_hp, force_selector)
    relative, flags = d[15], word_hex(d[16], 8)
    if (d[2] != MODELS[slot] or actual_slot != slot or team > 1 or bank > 1 or rank > 3 or setting > 31 or
            (not 0 < hp == hp_mirror <= cap <= 300) or not 0 <= force <= force_cap <= 300 or not force_cap or
            buff or tier or selected != tuple(selectors[d[2].lower()]) or relative != ONE):
        raise ValueError("unknown fighter state at the retained amount inlet")
    return Actor(team, actual_slot, d[2], bank, rank, setting, cap, hp, hp_mirror, force, force_cap, buff, tier,
                 selected, relative, flags)


def table_cell(image, name, bank, index, selector=None):
    root, _, _ = model.ROOTS[name]
    row = model._u32(image, root+4*bank)
    if selector is not None:
        row = model._u32(image, row+4*selector)
    return model._f32(image, row+4*index)


def hp_cell(hp, cap, projection=0):
    remain = max(0, hp-projection)
    return None if remain > 200 else min(31, 32-remain*32//min(cap, 200))


def force_cell(actor):
    return min(31, 32-actor.force*32//actor.force_cap)


def evaluate(image, hit, attacker, receiver):
    """Scoped amount math, using the already observed credit and defender banks."""
    if hit.raw == 0:
        return 0, geometry.ZERO, geometry.ZERO, {}, None
    selected = {}
    stages = {}
    # The carrier term is base + base*delta, not one rounded multiplier.
    delta = rounded(.5*rounded(f32(hit.carrier_relative)-1))
    value = rounded(hit.raw+rounded(hit.raw*delta))
    carrier_result = bits(value)

    def apply(name, factor):
        nonlocal value
        value = rounded(value*factor)
        stages[name] = bits(factor)

    def select(name, actor, index, selector=None):
        selected[name] = index
        if index is not None:
            apply(name, table_cell(image, name, actor.bank, index, selector))

    if attacker.double_half:
        apply("attacker_1788", 2)
    select("credit_difficulty", attacker, attacker.setting)
    if hit.mode in (0, 1) and attacker.bank and attacker.team == 0:
        apply("attacker_conditional_half", .5)
    select("attacker_hp_row", attacker, hp_cell(attacker.mirrored_hp, attacker.hp_cap), hit.hp_row)
    select("team_force_row", attacker, force_cell(attacker), hit.force_row)
    select("attacker_rank", attacker, attacker.rank)
    prefix = geometry.ZERO if hit.actual_kind else bits(value)
    if not hit.actual_kind:
        apply("matchup", model.matchup_cell(image, int(attacker.model, 16), int(receiver.model, 16)))
    if receiver.double_half:
        apply("defender_1788", .5)
    sel_class, sel_hp, sel_force = receiver.selectors
    select("defender_class_row", receiver, receiver.setting, sel_class)
    if hit.mode in (0, 1) and receiver.bank and receiver.team == 0:
        apply("defender_conditional_half", .5)
    relative = rounded(1/rounded(1+rounded(.5*rounded(f32(receiver.relative)-1))))
    apply("relative", relative)
    select("defender_hp_row_157", receiver, hp_cell(receiver.mirrored_hp, receiver.hp_cap, hit.raw), sel_hp)
    select("defender_force_row_158", receiver, force_cell(receiver), sel_force)
    select("receiver_rank", receiver, receiver.rank)
    if not hit.tier_flags & 0x4000:
        apply("tier", model._f32(image, 0x802C7CA0+4*receiver.tier))
    if receiver.flags & 0x04000000:
        apply("defender_1504_half", .5)
    if attacker.team == hit.quarter_team and not hit.flags & 0x1000:
        apply("same_player_quarter", .25)
    if not hit.actual_kind and hit.flags & hit.actual_flags & 0x1000:
        value = rounded(value/40)
        stages["scale_divisor_40"] = bits(40)
    return int(max(1, value)), prefix, bits(value), stages, {"cells": selected, "post_carrier_bits": carrier_result}


def with_control(arm, hit, credit, receiver):
    if arm == 1:
        hit = replace(hit, flags=hit.flags ^ 0x1000)
    elif arm == 2:
        hit = replace(hit, carrier_relative=TWO)
    elif arm in (3, 4):
        receiver = replace(receiver, tier=2)
        if arm == 4:
            hit = replace(hit, tier_flags=hit.tier_flags | 0x4000)
    elif arm == 5:
        receiver = replace(receiver, mirrored_hp=receiver.hp_cap//2)
        if credit.slot == receiver.slot:
            credit = replace(credit, mirrored_hp=receiver.mirrored_hp)
    elif arm == 6:
        hit = replace(hit, raw=0)
    elif arm == 7:
        receiver = replace(receiver, relative=TWO)
    elif arm == 8:
        receiver = replace(receiver, setting=16)
        if credit.team == receiver.team:
            credit = replace(credit, setting=16)
    return hit, credit, receiver


def read_writer(rows, visit, arm, hp, hit, mirror, enemy=0, ally=0, received=0):
    parsed = list(map(uint, rows.take("remote-damage-write", (visit, arm), 8)))
    if parsed != [hp, hit, max(0, hp-hit), enemy, ally, received, 3, mirror]:
        raise ValueError("requested damage, HP clamp and ledgers no longer join")
    return {"hp_before": hp, "requested": hit, "hp_after": parsed[2], "removed": hp-parsed[2],
            "opponent_credit": enemy, "ally_credit": ally, "body_received": received,
            "writer_history_token": parsed[6], "defender_hp_mirror": mirror}


def probe_bank(image, actor, setting_name, rank_name, hp_name, hp_selector, force_name, force_selector,
               setting_selector=None):
    return [
        str(actor.mirrored_hp), str(actor.hp_cap), str(actor.force), str(actor.force_cap),
        bits(table_cell(image, setting_name, actor.bank, actor.setting, setting_selector)),
        bits(table_cell(image, rank_name, actor.bank, actor.rank)),
        *(bits(table_cell(image, hp_name, actor.bank, i, hp_selector)) for i in range(32)),
        *(bits(table_cell(image, force_name, actor.bank, i, force_selector)) for i in range(32)),
    ]


def probe_row(image, hit, credit, defender, requested, prefix, before_minimum, selection):
    if (credit.double_half or defender.double_half or defender.flags & 0x04000000 or
            (hit.mode in (0, 1) and ((credit.bank and credit.team == 0) or
                                    (defender.bank and defender.team == 0))) or
            (not hit.actual_kind and hit.flags & hit.actual_flags & 0x1000)):
        raise ValueError("amount inlet left the portable ordinary branch")
    matchup = bits(model.matchup_cell(image, int(credit.model, 16), int(defender.model, 16))) if not hit.actual_kind else geometry.ZERO
    cells = selection["cells"] if selection else {}
    indices = (cells.get(key) for key in ("attacker_hp_row", "team_force_row",
                                          "defender_hp_row_157", "defender_force_row_158"))
    class_index, hp_index, force_index = defender.selectors
    return [str(hit.raw), str(int(bool(hit.actual_kind))), str(int(credit.team == hit.quarter_team)),
            str(int(bool(hit.tier_flags & 0x4000))), str(int(bool(hit.flags & 0x1000))),
            hit.carrier_relative, defender.relative, matchup, bits(model._f32(image, 0x802C7CA0+4*defender.tier)),
            *probe_bank(image, credit, "credit_difficulty", "attacker_rank", "attacker_hp_row",
                        hit.hp_row, "team_force_row", hit.force_row),
            *probe_bank(image, defender, "defender_class_row", "receiver_rank", "defender_hp_row_157",
                        hp_index, "defender_force_row_158", force_index, setting_selector=class_index),
            str(requested), prefix, before_minimum, *(str(32 if i is None else i) for i in indices)]


def decoder_probe(path, packet):
    executable = Path(path).resolve(strict=True)
    text = "\n".join(" ".join(row) for row in packet)+"\n"
    ret = run([executable, "--source-area-amount"], input=text, capture_output=True, text=True, timeout=20)
    if (ret.returncode or ret.stderr or
            ret.stdout != "Area amount: 4 retained and 32 discarded input matches PASS\n"):
        raise ValueError("portable area amount probe failed: "+ret.stderr.strip())


def decode(text, prior, descriptors, image, *, packet=None):
    if not text.isascii() or len(text) > 65_000:
        raise ValueError("Remote damage report extent")
    prior_rows, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith("remote-damage-") else prior_rows).append(line)
    published = geometry.decode("\n".join(prior_rows), prior, descriptors)
    old = prior[GEOMETRY]
    if json.loads(json.dumps(published)) != {k: old[k] for k in published}:
        raise ValueError("Remote amount observations changed the retained geometry receipt")
    rows = Report("\n".join(extra), 10_000)
    body_hits = {record["visit_from_x"]: record for record in old["body_hits"]}
    result = []
    for visit, seat, expected in CASES:
        sibling = seat == 3
        body_ordinal = None if sibling else body_hits[visit]["registry_ordinal"]
        # The geometry receipt numbers bodies only; the live registry for
        # these earlier visits has the separate sibling in slot 9.
        ordinal = 9 if sibling else body_ordinal+int(visit<=5 and body_ordinal>=9)
        d = rows.take("remote-damage-inlet", (visit, seat, ordinal, 20+int(visit<=5)), 11)
        raw, attack_hp, attack_force = map(uint, d[:3])
        flags, tier = (word_hex(value, 4) for value in d[3:5])
        relative = d[5]
        mode, actual_kind = map(uint, d[6:8])
        immunity, immunity_slot, actual_flags = word_hex(d[8], 8), uint(d[9]), word_hex(d[10], 4)
        if (raw, attack_hp, attack_force, flags, tier, relative, mode, actual_kind, immunity, actual_flags) != (
                20, 0, 0, 0x60, 0, ONE, 0, 16 if sibling else 0, 0, 0) or immunity_slot > 31:
            raise ValueError("Remote amount uses an unqualified raw row or receiver gate")
        effective = 1 if sibling else seat
        credit_slot, linked, bank_slot, actual_team, hp, previous_token = map(uint, rows.take("remote-damage-links", (visit,), 6))
        if (credit_slot, linked, bank_slot, actual_team, hp, previous_token) != (
                1, effective, effective, int(seat != 0), {0: 180, 1: 220, 2: 60, 3: 1}[seat], 0):
            raise ValueError("Remote area changed its credit, actual target, linked receiver or token inlet")
        credit = read_actor(rows, visit, 0, 1, prior[SELECTORS]["models"])
        receiver = read_actor(rows, visit, 1, effective, prior[SELECTORS]["models"])
        if credit.team != 1 or receiver.team != actual_team or (not sibling and hp != receiver.live_hp):
            raise ValueError("Remote area lost its exact loaded team banks")
        hit = Hit(raw, attack_hp, attack_force, flags, tier, relative, mode, actual_kind, receiver.team, actual_flags)
        controls = []
        retained = None
        for arm, name in enumerate(ARMS):
            requested, prefix = rows.take("remote-damage-amount", (visit, arm), 2)
            current = with_control(arm, hit, credit, receiver)
            calc, partial, exact, factors, selection = evaluate(image, *current)
            if uint(requested) != calc or prefix != partial or (arm == 0 and calc != expected):
                raise ValueError(f"binary32 amount mismatch at visit {visit} in {name}: got {requested}/{prefix}, expected {calc}/{partial}")
            if packet is not None:
                packet.append(probe_row(image, *current, uint(requested), prefix, exact, selection))
            amount = {"requested": calc, "observed_pre_matchup_bits": None if prefix == geometry.ZERO else prefix,
                      "calculated_pre_truncation_bits": None if not calc else exact}
            if arm == 0:
                retained = {**amount, "factor_bits": factors, **selection}
            else:
                controls.append({"control": name, **amount})
        write = read_writer(rows, visit, 0, hp, expected, receiver.mirrored_hp,
                            17 if seat == 0 else 0, 4 if seat == 2 else 0, 0 if sibling else expected)
        low = read_writer(rows, visit, 1, 1, expected, receiver.mirrored_hp, 17, 0, 17) if seat == 0 else None
        result.append({"visit_from_x": visit, "area_token": 3, "actual_seat": None if sibling else seat,
                       "receiver": "paid-sibling" if sibling else "fighter", "receiver_registry_ordinal": ordinal,
                       "body_only_registry_ordinal": body_ordinal,
                       "raw_power": raw, "row_flags": f"{flags:04X}", "credit_seat": credit_slot, "defender_bank_seat": bank_slot,
                       "credit_actor": vars(credit), "defender_actor": vars(receiver),
                       "amount": retained, "discarded_amount_controls": controls, "write": write, "discarded_low_hp_write": low})
    rows.done()
    return result


def export(dol, afs, fixture, module, output, *, amount_probe=None):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote amount output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    text = s.fixture_report(fixture, dol, module, ("--world-remote-area-damage",), payload)
    packet = [] if amount_probe is not None else None
    result = decode(text, prior, descriptors, image, packet=packet)
    if packet is not None:
        decoder_probe(amount_probe, packet)
    raw = s.encode({
        "kind": "gf-retail-remote-area-damage", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "qualified_amount_row": f"{ROW:08X}", "cases": result,
        "notes": [
            "Four original accepted pair inlets; no variation of live hit admission or new key-19 result.",
            "Credit actor, actual recipient, and effective defender bank are distinct. The paid sibling skips model matchup but reads its linked owner's defense.",
            "Prefix bits are observed at the model-index calls; later products are calculated. All amounts and the writer boundary are measured.",
            "The low-live-HP fork keeps the current HP mirror intact. Requested damage and body credit need not equal removed HP.",
            "Unedited geometry, recipient selection, clocks and stock are reproduced from the prior receipt; no gameplay data is installed.",
        ],
    }, expanded=("cases",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    summary = {"sha256": sha256(raw).hexdigest(), "retained_amounts": len(result),
               "discarded_amount_controls": len(result)*(len(ARMS)-1), "discarded_writer_controls": 1}
    if packet is not None:
        summary["portable_amount_matches"] = len(packet)
    return summary


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--amount-probe", type=Path, help="verify the full selected ladder rows with the portable probe")
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output, amount_probe=args.amount_probe), sort_keys=True))
