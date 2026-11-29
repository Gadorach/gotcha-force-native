"""Replay exact normal type-2 movement and separate bounded meter controls."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_dragon_air as shared
from tools.extract.retail_borg_roster import levels, source_table

s, ledge, d = shared.s, shared.ledge, shared.d
PRIOR = {name: digest for name, digest in shared.PRIOR.items() if name != "gg4e08-p125-air-points.json"}
CAP, REFILL, COSTS, WINDOW = 10000, 2000, (150, 50, 450, 80), 300
VISIT = "d"*7+"hh"+"d"*6+"h"*5
LABELS = ("jump-and-land", "relaunch-and-glide", "relaunch-glide-and-flick")
TEXT = (*shared.TEXT[:3],
        (0x8006952C, 64, "d1f087e738f37835bedb00b8513c1265a9a4c12c2de44f3fbd81505ba6d3ee44"),
        (0x80065E64, 64, "043ce7e9738ab057a4e676250f0c7b9f01a393b8a32aa9d9375fa5364b1a482f"),
        (0x80060228, 64, "7f70267346ff1564ddeb1ae2730660ce50caf5071a3c7699c53f658a95daf5b6"),
        (0x80055AA8, 64, "84eb8fe0b2625c57ddc2f5276e8b7843e620a5f4c7fbee115f874a6c53a0f0b2"))


@dataclass(frozen=True)
class Pilot:
    model: int
    profile: str
    config: str
    hp: int
    motion: int
    view: int
    jump_contact: int
    jump_idle: int
    glide: int
    dash_recovery: int
    dash_return: int

    @property
    def borg(self):
        return f"gg4e08:{self.model:04x}"


PILOTS = (
    Pilot(0x0A00, "p133", "802DB0F8", 150, 398528, 214868, 71, 116, 67, 101, 132),
    Pilot(0x0A01, "p134", "80320180", 160, 363616, 221228, 104, 129, 69, 103, 125),
    Pilot(0x0A02, "p135", "8033F9D8", 210, 332384, 290032, 71, 122, 67, 101, 132),
    Pilot(0x0A03, "p137", "8031D4A0", 200, 422272, 196080, 103, 138, 67, 101, 123),
    Pilot(0x0A04, "p138", "8031C7B0", 400, 413280, 239484, 104, 144, 67, 101, 122),
    Pilot(0x0A05, "p139", "80373E50", 50, 398528, 50940, 71, 116, 67, 101, 132),
    Pilot(0x0A06, "p137", "8031D4A0", 200, 422272, 200392, 103, 138, 67, 101, 123),
    Pilot(0x0A07, "p136", "8033FAF0", 200, 332384, 210804, 71, 122, 67, 101, 132),
    Pilot(0x0A08, "p138", "8031C7B0", 400, 413280, 241436, 104, 144, 67, 101, 122),
    Pilot(0x0A09, "p138", "8031C7B0", 450, 413280, 244652, 104, 144, 67, 101, 122),
    Pilot(0x0A0A, "p139", "80373E50", 50, 398528, 59656, 71, 116, 67, 101, 132),
    Pilot(0x0B00, "p140", "803134C0", 120, 421440, 231356, 71, 115, 67, 100, 131),
    Pilot(0x0B01, "p141", "80346A38", 120, 392512, 177056, 71, 115, 67, 100, 131),
    Pilot(0x0B02, "p142", "80348D30", 130, 391616, 184844, 71, 115, 67, 100, 131),
    Pilot(0x0B03, "p143", "80349110", 130, 422400, 240820, 71, 115, 67, 100, 131),
    Pilot(0x0B04, "p144", "803494D8", 180, 394688, 226424, 71, 115, 67, 100, 131),
    Pilot(0x0B05, "p145", "80375128", 50, 421440, 47832, 71, 115, 67, 100, 131),
    Pilot(0x0B06, "p146", "80379448", 120, 421088, 226016, 71, 115, 67, 100, 131),
    Pilot(0x0B07, "p145", "80375128", 50, 421440, 59508, 71, 115, 67, 100, 131),
)
SECOND_CONTACTS = (
    (177, 189), (197, 202), (177, 189), (195, 197), (196, 197), (177, 189), (195, 197),
    (177, 189), (196, 197), (196, 197), (177, 189), *((177, 188),)*8,
)


def verify_source(image, prior):
    ledge.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x80055590, 0x8005568C), (0x80055598, 0x80059068)):
        s.link(image, site, target)
    profiles = prior["gg4e08-code-atlas.json"]["profiles"]
    actors = {r["id"]: r for r in prior["gg4e08-standalone-installers.json"]["borgs"]}
    for i, p in enumerate(PILOTS):
        row = actors[p.borg]
        addr = source_table(image, 0x802D0584, p.model)
        if ((row["profile"], row["spec_record"], profiles[p.profile]["config"]) != (p.profile, 0, p.config)
                or image.read(int(p.config, 16)+1, 1, "data") != b"\x02"
                or struct.unpack(">I", image.read(addr, 4)) != (647+i,) or levels(image, p.model)[0][0] != p.hp):
            raise ValueError(f"type-2 normal selected actor changed: {p.borg}")


def payloads(afs):
    grids = ledge.stage_payload(ledge.st42.source_inputs(afs))
    model, member, _, digest, roles = shared.scene.PAIR[0]
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        peer, fingerprint = archive.member(member, model)
        if fingerprint != digest or peer.entries[1]["size"]:
            raise ValueError("type-2 comparison lost the normal receiver archive")
        peer_bytes = []
        for slot, length, digest in roles:
            data = peer.read(slot, length)[0]
            if len(data) != length or sha256(data).hexdigest() != digest:
                raise ValueError("type-2 comparison lost a normal receiver role")
            peer_bytes.append(data)
        inputs = []
        for i, pilot in enumerate(PILOTS):
            member = 647+i
            actor, fingerprint = archive.member(member, pilot.model)
            if actor.entries[1]["size"]:
                raise ValueError("type-2 comparison must not skip a real slot-1 role")
            assets, recorded = [], {}
            for slot, name, length in ((0, "spec", 432), (2, "hit", 7840), (3, "motion", pilot.motion), (4, "view", pilot.view)):
                data = actor.read(slot, length)[0]
                if len(data) != length:
                    raise ValueError(f"type-2 archive role changed: {pilot.borg}/{slot}")
                assets.append(data)
                recorded[name] = {"bytes": length, "sha256": sha256(data).hexdigest()}
            if assets[0][0x9F] != 6 or struct.unpack_from(">7h", assets[0], 4) != (CAP, 0, REFILL, *COSTS):
                raise ValueError("type-2 archived resource operands changed")
            inputs.append((b"".join((*peer_bytes, *assets, grids)),
                           {"member": member, "member_sha256": fingerprint, "roles": recorded}))
        if s.archive_stamp(stream) != stamp:
            raise ValueError("type-2 archive changed during extraction")
    return inputs


def schedule(pilot, arm, contacts):
    contact = (pilot.jump_contact, *contacts)[arm]
    idle = contact+(pilot.jump_idle-pilot.jump_contact)
    edges = [(1, 4, 5), (16, 5, 6), (46, 6, 7)]
    if arm:
        edges += [(51, 8, 9), (pilot.glide-1, 6, 7), (pilot.glide, 18, 24)]
        if arm == 1:
            edges.append((116, 6, 7))
        else:
            edges += [(pilot.glide+4, 23, 29), (pilot.dash_recovery, 24, 30),
                      (pilot.dash_return, 18, 24), (pilot.dash_return+1, 6, 7)]
    return contact, idle, edges+[(contact, 7, 8), (idle, 0, 1)]


def decode(text, i, packet):
    if not text.isascii() or len(text) > 140_000:
        raise ValueError("type-2 report extent")
    pilot = PILOTS[i]
    lines = iter(text.splitlines())

    def take(tag, shape):
        return shared.fields(next(lines, ""), tag, shape)

    if take("type2-open", "sddhddd") != (f"{pilot.model:04X}", 174, pilot.hp, pilot.config, 2, 2, 6):
        raise ValueError("type-2 report must start from the exact selected normal actor")
    cases, controls = [], []
    for arm, label in enumerate(LABELS):
        touch, idle, edges = schedule(pilot, arm, SECOND_CONTACTS[i])
        keep = {n for n, _, _ in edges} | {17, touch+1, touch+2, WINDOW}
        samples = []
        for n in range(1, WINDOW+1):
            if n == touch and take("type2-touch", "dhh") != (n, "800679A8", shared.FLOOR):
                raise ValueError("type-2 exact floor continuation changed")
            a, visit, jump, right, before, delay, points, inlet_flags, recovered, meter, end_delay, count, selector, lower, cache, flags, y, offset, callback, x = take(
                "type2-visit", VISIT)
            phase = next((sel, lane) for at, sel, lane in reversed(edges) if n >= at)
            # Type 2 uses the count on takeoff/relaunch, but leaves it through
            # ordinary contact, landing, and its grounded recovery visits.
            expected_count = int(n >= 17)+int(bool(arm) and n >= 51)
            prev_count = int(n > 17)+int(bool(arm) and n > 51)
            if ((a, visit, jump, right) != (arm, n, int(n <= 18 or bool(arm) and 51 <= n <= 115),
                                           int(arm == 2 and pilot.glide+4 <= n <= pilot.glide+6))
                    or (selector, lower) != phase or (before, meter, delay, end_delay) != (CAP, CAP, 0, 0)
                    or int(inlet_flags, 16)&0x80 or int(recovered, 16) != (CAP<<16)|prev_count
                    or (points, count) != (prev_count, expected_count)
                    or cache != int(17 <= n <= touch) or bool(int(flags, 16)&0x40) != bool(cache)
                    or offset != shared.ZERO or not all(abs(d.scalar(word)) < 7500 for word in (x, y))
                    or (n >= touch and y != shared.FLOOR)):
                raise ValueError(f"type-2 phases, count or landing changed: {pilot.borg}/{arm}/{n}")
            if ((n in (touch, touch+1) or selector in (23, 24) or (arm == 2 and n == pilot.dash_return)) and callback != shared.ZERO
                    or (arm and n == pilot.glide and callback != "80065E64")):
                raise ValueError("type-2 installed floor continuation escaped the qualified route")
            if n in keep:
                samples.append({"visit": n, "selector": selector, "lower_slot": lower, "airborne_cache": cache,
                                "air_count": count, "root_y": y, "root_x": x, "landing_callback": callback})
            if arm == 0 and n in (17, touch+1):
                for inhibit in (0, 1):
                    for incoming_delay in (0, 1):
                        inlet, grounded_cache, prior_flags, value, wait, used, meter_out, delay_out, count_out = take("type2-refill", "ddhdddddd")
                        if ((inlet, grounded_cache, int(prior_flags, 16), value, wait, used) !=
                                (n, cache, (int(flags, 16)&~0x80)|(inhibit<<7), 4000, incoming_delay, count)):
                            raise ValueError("type-2 bounded refill cut lost the sampled actor or selected fork")
                        control = (int(prior_flags, 16), cache, value, wait, used, meter_out, delay_out, count_out)
                        packet.append(control)
                        controls.append({"visit": n, "airborne_cache": cache, "flags": prior_flags,
                                         "before": (value, wait, used), "after": (meter_out, delay_out, count_out)})
        cases.append({"case": label, "phases": edges, "floor_contact": touch, "airborne_cache_cleared": touch+1,
                      "returned_idle": idle, "samples": samples, "ending_air_count": count})
    if next(lines, None) is not None or len(controls) != 8:
        raise ValueError("excess type-2 report rows or missing refill controls")
    return {"borg": pilot.borg, "profile": pilot.profile, "cases": cases, "refill_controls": controls,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-2 glide cohort output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    verify_source(image, prior)
    packet, pilots = [], []
    for i, (payload, evidence) in enumerate(payloads(afs)):
        text = s.fixture_report(fixture, dol, module, ("--type2-glide", f"{i:02}"), payload)
        pilots.append({**decode(text, i, packet), "archive": evidence})
    result = run([native.resolve(strict=True), "--source-refill"],
                 input="".join(" ".join(map(str, row))+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "type-2 resource: 152 bounded refill controls PASS\n":
        raise ValueError("portable type-2 refill disagreed with the source cuts: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type2-glide-cohort", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "prior_receipts": PRIOR, "stage": "st42", "movement_type": 2, "resource_policy": 2, "meter_capacity": CAP,
            "archived_costs": COSTS, "grounded_or_airborne_refill_increment": REFILL, "observed_world_visits": len(pilots)*3*WINDOW,
            "matched_bounded_refill_controls": len(packet), "scheduled_meter_debit_calls": 0, "pilots": pilots,
        }, expanded=("pilots",)))
    print(f"Type-2 glide: {len(pilots)} normal models, {len(pilots)*3*WINDOW} world visits, {len(packet)} refill controls")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
