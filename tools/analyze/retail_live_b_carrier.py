"""Join normal B input to live type-0 admission, contact and resource return."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_live_b_stock as stock, retail_scene_bomb_area as area

s, d, t = stock.s, stock.d, stock.type0
PRIOR = {
    "gg4e08-live-b-stock.json": "fb4ba1713a53d29cb23d8c762faa26e359a60be7edd0555198ef8331c0b8876c",
    "gg4e08-type0-contact.json": stock.PRIOR["gg4e08-type0-contact.json"],
    "gg4e08-contact-effect-source-art.json": area.SOURCE_ART_SHA256,
    "native-projectile-contact-comparison.json": "42d70570a07ff938c4f6d612336b85f9ea4747e1e4dafa5eb7944746a5acdcf2",
}
WINDOW = 340
CASES = ("carrier-refused", "shape-refused", "admitted-hit")


@dataclass(frozen=True)
class Schedule:
    model: int
    key: int
    debit_site: int
    factory_site: int
    mode: int
    capacity: int
    config: str
    cue: int
    hit: int
    descriptors: int
    group: int
    launch: tuple[str, str, str]


PILOTS = {
    1: Schedule(0x0801, 125, 0x800A4028, 0x800A403C, 1, 5, "802F79B0", 23, 49, 42, 1,
                ("439585B9", "43111EBE", "43687BFA")),
    2: Schedule(0x0802, 45, 0x8013D74C, 0x8013D77C, 0, 10, "80339B80", 21, 68, 28, 0,
                ("439B4444", "42D92BF1", "43A594B6")),
}
ZERO_ROOT = (stock.ZERO,)*3


def verify_source(image):
    stock.verify_source(image)
    area.art.verify_source(image)
    s.verify_text(image, tuple((entry, *t.CONTACT_SLICES[entry]) for entry in t.PAIR_TEXT))
    s.link(image, 0x80082F00, 0x8008AC80)
    s.link(image, 0x8002F1D8, 0x8003D344)
    return t.carrier_rows(image, t.origin_tables(image)["type-0"])


def common_assets(afs):
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        collision = area.area.common_bank(s.RetailArchive(stream))
        if s.archive_stamp(stream) != stamp:
            raise ValueError("live carrier common hit bank changed while reading")
    view = next(raw for slot, raw in area.art.source_blocks(afs) if slot == 1)
    return collision+view


def payloads(image, afs, carrier_rows):
    actors = stock.payloads(afs)
    common = common_assets(afs)
    grid_size = sum(r[0] for r in stock.scene.ledge.st42.GRIDS)
    receiver_size = sum(r[1] for r in stock.scene.PAIR[0][-1])
    out = []
    for index in PILOTS:
        data = actors[index]
        hit_start = receiver_size+stock.FILES[index][2][0]
        source = t.qualify_pilot(image, t.PILOTS[index], data[hit_start:hit_start+7840], carrier_rows)
        if source["group"] != PILOTS[index].group:
            raise ValueError("live B opening shape group changed")
        out.append(data[:-grid_size]+common+data[-grid_size:])
    return out


def decode(text, index, packet):
    return decode_pilot(text, PILOTS[index], packet)


def decode_pilot(text, pilot, packet):
    if not text.isascii() or len(text) > 220_000:
        raise ValueError("live B carrier report extent")
    cue, hit, descriptors, group, launch = pilot.cue, pilot.hit, pilot.descriptors, pilot.group, pilot.launch
    mode, cap, config = pilot.mode, pilot.capacity, pilot.config
    lines = iter(text.splitlines())
    def take(tag, fmt):
        return stock.fields(next(lines, ""), tag, fmt)
    if next(lines, "").split() != ["stock-open:", f"{pilot.model:04X}", "174", str(mode), str(cap), "300", config, "0"]:
        raise ValueError("live B carrier opening scope changed")
    cases, stock_trace = [], []
    for arm, label in enumerate(CASES):
        if take("bullet-arm", "dd") != (arm, descriptors):
            raise ValueError("live B carrier resource offer changed")
        bound, contact = arm == 2, hit if arm == 2 else None
        arm_stock, samples = [], []
        frozen = ZERO_ROOT
        retire = (hit+3 if bound else cue+2) if arm else None
        interesting = {cue, cue+1, cue+2, WINDOW}
        if bound:
            interesting.update(range(hit, hit+4))
        for n in range(1, WINDOW+1):
            visit, pressed, cuts, attacks, *snap = take("stock-visit", "ddddddhddh")
            before, after = tuple(snap[:3]), tuple(snap[3:])
            callers = ((0, "80055D08"),)
            if n == 12:
                callers += ((1, "8006A37C"),)
            if n == cue:
                callers += ((2, f"{pilot.debit_site:08X}"), (3, f"{pilot.factory_site:08X}"))
            if (visit, pressed, cuts) != (n, int(n == 12), len(callers)):
                raise ValueError(f"live B carrier input or stock call extent changed: {label}/{n}")
            packet.append((cuts, *before))
            arm_stock.append((before, after))
            for kind, caller in callers:
                k, site, *state = take("stock-call", "dhddhhdd")
                if (k, site) != (kind, caller) or tuple(state[3:]) != (stock.ONE, 0, 0):
                    raise ValueError(f"live B carrier cue, refill inlet or caller changed: {label}/{n}")
                packet.append((kind, *state))
            packet.append(after)
            if arm and n == cue:
                if take("bullet-call", "dhhd") != (0, "80082F00", "8107B000", group):
                    raise ValueError("live B carrier called the wrong opening group or object")
            if n == contact:
                if take("bullet-call", "dhhd") != (1, "8002F1D8", "81020000", 17):
                    raise ValueError("live B carrier left the exact opponent HP writer")
            row = take("bullet-visit", "d"*13+"hhh")
            active, phase, timer, stopped, flag, carrier_free, shape_free, desc, hp, token, cursor, credit, received, *root = row
            allocated = retire is not None and cue <= n < retire
            published = bound and cue <= n <= hit
            hit_seen = bound and n >= hit
            returned_shape = bound and not published
            if bound and n >= cue:
                exp_phase = 1 if n <= hit else 2 if n == hit+1 else 3
                exp_timer = 300-(min(n, hit+1)-cue)
                exp_stopped = n > hit
            elif arm and n >= cue:
                exp_phase, exp_timer, exp_stopped = (2 if n == cue else 3), 300, n > cue
            else:
                exp_phase, exp_timer, exp_stopped = 0, 0, False
            damage = 17*int(hit_seen)
            if (attacks != int(published) or row[:13] != (
                    int(allocated), exp_phase, exp_timer, int(exp_stopped), 16*int(n == contact),
                    int(bool(arm) and not allocated), int(returned_shape), descriptors-int(allocated),
                    180-damage, int(hit_seen), int(hit_seen), damage, damage)):
                raise ValueError(f"live B carrier publication, HP, credit or custody changed: {label}/{n}")
            root = tuple(root)
            expected_root = None
            if not arm or n < cue:
                expected_root = ZERO_ROOT
            elif n == cue or not bound:
                expected_root = launch
            elif n > hit:
                expected_root = frozen
            if expected_root is not None and root != expected_root:
                raise ValueError(f"live B carrier launch or stopped root changed: {label}/{n}")
            if n == contact:
                frozen = root
            if n in interesting:
                samples.append({"visit": n, "owner_stock": after, "carrier_active": bool(active), "carrier_phase": phase,
                                "published_attacks": attacks, "contact_flag": flag, "receiver_hp": hp,
                                "free_descriptors": desc, "free_carriers": carrier_free, "free_shapes": shape_free})
        if arm:
            if stock_trace != arm_stock:
                raise ValueError("carrier/shape pressure changed the independent stock timeline")
        else:
            stock_trace = arm_stock
        cases.append({"case": label, "paid_visit": cue, "first_publication_visit": cue if bound else None,
                      "accepted_hit_visit": contact, "shape_return_visit": hit+1 if bound else None,
                      "carrier_and_descriptor_return_visit": retire, "hp_requested": 17 if bound else 0,
                      "launch_root": launch if arm else None, "stopped_root": frozen if bound else None,
                      "ending_stock": arm_stock[-1][1], "samples": samples})
    if next(lines, None) is not None:
        raise ValueError("excess live B carrier rows")
    refill = [n for n, (before, after) in enumerate(stock_trace, 1) if after[0] > before[0]]
    if refill != ([cue+300] if mode else []):
        raise ValueError("ordinary B recovered stock outside its independent clock")
    return {"borg": f"gg4e08:{pilot.model:04x}", "key": pilot.key, "group": group,
            "refill_visits": refill, "cases": cases, "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live B carrier output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    rows = verify_source(image)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    packet, outcomes = [], []
    for index, data in zip(PILOTS, payloads(image, afs, rows), strict=True):
        report = s.fixture_report(fixture, dol, module, (f"--live-b-carrier-{index}",), data)
        outcomes.append(decode(report, index, packet))
    tails = [p["cases"][2]["carrier_and_descriptor_return_visit"]-p["cases"][2]["accepted_hit_visit"] for p in outcomes]
    native_tail = next(r["native_slot_return_updates_after_last_hit"]
                       for r in prior["native-projectile-contact-comparison.json"]["native_authored_cases"]
                       if r["case"] == "ordinary-held-slot")
    if tails != [native_tail]*len(PILOTS):
        raise ValueError("live B carrier tail no longer matches the existing authored slot interval")
    result = run([native.resolve(strict=True), "--carrier"], input="".join(" ".join(map(str, row))+"\n" for row in packet),
                 capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "Live B carrier: 2040 visits and six paid requests PASS\n":
        raise ValueError("portable live B stock schedule did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-b-carrier", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "stage": "st42", "receiver": "gg4e08:000a", "press_visit": 12,
            "matched_stock_world_visits": 2040, "paid_requests": 6, "admitted_hits": 2,
            "native_opt_in_slot_return_interval": native_tail, "pilots": outcomes,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
