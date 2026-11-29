"""Trace normal p076 live B arbitration, paid type-2 fanout and carrier custody."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_b_carrier as carrier, retail_rifle_lifetime as lifetime
from tools.analyze import retail_rifle_bucket as bucket, retail_type2_roster as rifle

s, t = carrier.s, carrier.t
PRIOR = {
    "gg4e08-code-atlas.json": rifle.ATLAS_SHA256,
    "gg4e08-standalone-installers.json": rifle.INSTALLERS_SHA256,
    "gg4e08-type2-roster.json": "060278740ca523ef6eede5e34cf2ea0db1bce28e61ecd8f291d529f0888e47ff",
    "gg4e08-rifle-lifetime.json": "44cf0a18d7e9728761e195b3d2b76db90055d2ca22e8e42b02b234fa4a5ccce3",
    "gg4e08-rifle-next-receiver.json": "6ebd399d481675d5f367d719dda04a3aea3c401a96f655c6845072c7ef5f35de",
}
PROFILE, CONFIG, DEBIT = "p076", "8030A130", 0x800C9F78
SINGLE_MOTION = (350016, "bbaeaba76e322bce48e307c7695bb43c026d008a4fa3102369ad010c1addc78f")
PAIRED_MOTION = (351456, "51345c4ff6d0ace7fdd5b91b3d265aac051e1a3be622c9d17465e365837a7ea9")
WINDOW, CLOSE_WINDOW, PRESS, CUE = 220, 40, 12, 28
ZERO = carrier.stock.ZERO
CARRIER_ADDRESSES = ("8107B000", "8107B800")
CASE_NAMES = ("no-cells", "one-cell", "two-cells")


@dataclass(frozen=True)
class Inlet:
    model: int
    member: int
    member_sha: str
    spec_sha: str
    view: tuple[int, str]
    calls: tuple[tuple[int, int], ...]

    @property
    def borg(self):
        return f"gg4e08:{self.model:04x}"


INLETS = (
    Inlet(0x0600, 575, "1f89a3b6721ab88c4ab8f07630d6eac3aa7ab2daefbb8e56e789fdaf656e734a",
          "c1dc203649224c2e69c5d80fa872b550462aa7742173fa675632786858007393",
          (180648, "2362a75513d8f9748b047d0430a39ca4b5571256e81e7282290ebf988c137b21"), ((0x800C9F98, 21),)),
    Inlet(0x0608, 580, "9dee7fadc5b06c526b8f76d1593a20516c1b65759adaf7cac9dbb93028387079",
          "7ac83fd6704e14c1f0ed2be1c0c2a39acf049b1c1ef8090246aaa87b7cc2df27",
          (189016, "12fb385dfa732917def121ab8e1c0d8823ea54430a1a0ff350b10573213a4b79"), ((0x800C9FB0, 51), (0x800C9FBC, 52))),
    Inlet(0x0616, 588, "16999fecbb4bf275d6e00ea691246f2db9171cee939c9b4dd77898dd016da7dd",
          "f5d703d588761ecb1f0200ade63ecd54e94c1ca22ed7850ed446f395773dc943",
          (172436, "49228806dc113cdadef9633a9ce3fbb434075c16b4027af82a066bbdcfb94fe8"), ((0x800C9FD4, 62),)),
    Inlet(0x061C, 594, "13c50bb0bdb35b7a030bd0e05a1bfbcc3304c16e1e6fc9117f491a500bd36fda",
          "264c1b32a0b9d6b3697b8dff645231d7c6cb398923cfb86c28d9d76b299d42dd",
          (179480, "86c005b3fe4ed93ae59c1f363d73308f6640415618996d40b27992183b4eceb5"), ((0x800C9FEC, 63), (0x800C9FF8, 64))),
)


def verify_source(image, prior):
    carrier.verify_source(image)
    slices = {**bucket.SLICES, **lifetime.SLICES}
    s.verify_text(image, (*((pc, *pair) for pc, pair in slices.items()),
                         (0x800C9F40, 244, "a816e2a9b2a081d3340428d28c39fb94c70f323ffba9fb6106d77bdb9cad1a3d")))
    s.link(image, DEBIT, 0x8006DBE0)
    profiles = prior["gg4e08-code-atlas.json"]["profiles"]
    installed = {x["id"]: x for x in prior["gg4e08-standalone-installers.json"]["borgs"]}
    rows = rifle.carrier_rows(image, t.origin_tables(image)["type-2"])
    static = prior["gg4e08-type2-roster.json"]["candidates"]
    if profiles[PROFILE]["config"] != CONFIG:
        raise ValueError("p076 normal controller config changed")
    for p in INLETS:
        actor = installed[p.borg]
        member_row = carrier.stock.scene.source_table(image, 0x802D0584, p.model)
        if ((actor["profile"], actor["spec_record"]) != (PROFILE, 0) or
                image.read(member_row, 4) != struct.pack(">I", p.member) or t.levels(image, p.model)[0][:5] != (500, 5, 5, 0, 300)):
            raise ValueError("p076 normal role or stock inlet changed")
        for pc, key in p.calls:
            s.link(image, pc, rifle.FACTORY)
            expected = (80., .5, 160.) if len(p.calls) == 1 else (50., .5, 120.)
            row = rows[key]
            cases = [x for x in static if (x["borg"], x["key"], x["site"], x["spec_record"]) ==
                     (p.borg, key, f"{pc:08X}", 0)]
            if (image.read(pc-4, 4, "text") != struct.pack(">I", 0x38800000 | key)
                    or row["collision_group_selector"] != 0 or
                    (row["initial_speed"], row["speed_add_per_active_visit"], row["speed_cap"]) != expected
                    or len(cases) != 1 or cases[0]["queue"] != {"status": "uniform-positive-power", "steps": [
                        {"descriptor": 15, "raw_power": 10, "reaction_index": 0}]}):
                raise ValueError(f"p076 normal rifle selection changed: {p.borg}/{key}")
    return rows


def payloads(afs):
    scene = carrier.stock.scene
    base = scene.payload(afs)
    receiver = base[:sum(r[1] for r in scene.PAIR[0][-1])]
    grid = base[-sum(r[0] for r in scene.ledge.st42.GRIDS):]
    common = carrier.common_assets(afs)
    out = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        a = s.RetailArchive(stream)
        for p in INLETS:
            actor, digest = a.member(p.member, p.model)
            if digest != p.member_sha or actor.entries[1]["size"]:
                raise ValueError("p076 normal archive member changed")
            body = []
            motion = SINGLE_MOTION if len(p.calls) == 1 else PAIRED_MOTION
            for role, (size, expected) in zip((0, 2, 3, 4), ((432, p.spec_sha), (7840, bucket.HIT_BLOCK_SHA256), motion, p.view), strict=True):
                chunk = actor.read(role, size)[0]
                if len(chunk) != size or sha256(chunk).hexdigest() != expected:
                    raise ValueError(f"p076 archive role changed: {p.borg}/{role}")
                body.append(chunk)
            bucket.source_shape(body[1])
            out.append(receiver+b"".join(body)+common+grid)
        if s.archive_stamp(stream) != stamp:
            raise ValueError("p076 normal archive changed while reading")
    return out


def action_observation(take, visit, close):
    n, group, state, phase, selector, cue, held, pressed, request, cursor = take("rifle-action", "ddddddhhhh")
    fresh = "00000200" if visit == PRESS else ZERO
    if n != visit or (held, pressed, request) != (fresh, fresh, "00000060" if visit == PRESS else ZERO):
        raise ValueError("p076 original conditioned B packet changed")
    expected = {
        PRESS: (1, 1, 1, 61, 0, "803090F2") if close else (0, 0, 1, 61, 0, "80309056"),
        24: (1, 1, 2, 61, 1, "803090FE") if close else (0, 0, 1, 61, 0, "8030905E"),
        CUE: (1, 1, 2, 61, 1, "803090FE") if close else (0, 0, 2, 61, 1, "8030907E"),
    }
    observed = (group, state, phase, selector, cue, cursor)
    if visit in expected and observed != expected[visit]:
        raise ValueError(f"p076 close or ranged action/VM cut changed on {visit}")
    if visit in expected:
        return {"visit": visit, "group": group, "state": state, "phase": phase, "upper_slot": selector,
                "cue_byte": cue, "upper_vm_cursor": cursor}
    return None


def decode(report, inlet, close, packet):
    if not report.isascii() or len(report) > 220_000:
        raise ValueError("p076 B report extent")
    lines = iter(report.splitlines())

    def take(tag, fmt):
        return carrier.stock.fields(next(lines, ""), tag, fmt)

    if next(lines, "").split() != ["stock-open:", f"{inlet.model:04X}", "174", "0", "5", "300", CONFIG, "0"]:
        raise ValueError("p076 B loaded normal opening changed")
    paired = len(inlet.calls) == 2
    descriptors, hit, off, retired, initial_speed = (34, 68, 134, 162, 50.) if paired else (32, 55, 109, 144, 80.)
    horizon = CLOSE_WINDOW if close else WINDOW
    cases, stock_control = [], None
    for arm in range(1 if close else 3):
        if take("rifle-arm", "dd") != (arm, descriptors):
            raise ValueError("p076 B offered pool changed")
        funded = min(arm, len(inlet.calls))
        samples, actions, hits, stock_trace = [], [], [], []
        roots = [{}, {}]
        for n in range(1, horizon+1):
            visit, held, count, attacks, *stock_state = take("stock-visit", "ddddddhddh")
            stock_trace.append(tuple(stock_state))
            sites = [(0, "80055D08")]
            if n == PRESS and not close:
                sites.append((1, "8006A37C"))
            if n == CUE and not close:
                sites.extend(((2, f"{DEBIT:08X}"), *((3, f"{pc:08X}") for pc, _ in inlet.calls)))
            if (visit, held, count) != (n, int(n == PRESS), len(sites)):
                raise ValueError("p076 B world visit or paid fanout changed")
            packet.append((count, *stock_state[:3]))
            for kind, site in sites:
                k, pc, *sample = take("stock-call", "dhddhhdd")
                if (k, pc) != (kind, site) or tuple(sample[3:]) != (carrier.stock.ONE, 0, 0):
                    raise ValueError("p076 B stock helper or unit-rate inlet changed")
                packet.append((k, *sample))
            packet.append(tuple(stock_state[3:]))
            if n == hit:
                arrived = []
                for j in range(funded):
                    order, writer, receiver, amount, source = take("rifle-hp", "dhhdh")
                    if (order, writer, receiver, amount) != (j, "8002F1D8", "81020000", 8):
                        raise ValueError("p076 B HP writer changed")
                    arrived.append(source)
                if set(arrived) != set(CARRIER_ADDRESSES[:funded]) or len(arrived) != len(set(arrived)):
                    raise ValueError("each original HP call must name a distinct live carrier")
                hits.extend({"visit": n, "cell_slot": CARRIER_ADDRESSES.index(source), "requested_hp": 8}
                            for source in arrived)
            row = take("rifle-visit", "d"*9+2*("d"*7+"h"*4))
            mask, cells, shapes, desc, hp, token, cursor, credit, received, *carrier_rows = row
            active = funded if CUE <= n < retired else 0
            published = funded if CUE <= n < off else 0
            accepted = funded if n >= hit else 0
            if (attacks, mask, cells, shapes, desc, hp, token, cursor, credit, received) != (
                    published, (1 << published)-1, arm-active, arm-published, descriptors-active,
                    180-8*accepted, int(bool(accepted)), accepted, 8*accepted, 8*accepted):
                raise ValueError(f"p076 B contact, HP, or pool custody changed: {inlet.borg}/{arm}/{n}")
            for j in range(2):
                shot = carrier_rows[j*11:(j+1)*11]
                if j >= funded or n < CUE:
                    if shot != [0]*7+[ZERO]*4:
                        raise ValueError("p076 B inactive cell has unexplained state")
                    continue
                phase = 1 if n < off else 2 if n < retired-1 else 3
                timer = 300-(min(n, off-1)-CUE)
                if shot[:7] != [int(n < retired), phase, 2 if n >= off else 0, timer, 16*int(n == hit), j+1, inlet.calls[j][1]]:
                    raise ValueError(f"p076 B phase, timer, token or key changed: {inlet.borg}/{arm}/{n}")
                if shot[10] != carrier.d.bits(initial_speed+.5*(min(n, retired-1)-CUE)):
                    raise ValueError("p076 B live type-2 speed scalar changed")
                root = shot[7:10]
                if n in (CUE, hit, hit+1, off, retired-1):
                    roots[j][n] = root
                if (n == hit+1 and root == roots[j][hit]) or (n >= retired and root != roots[j][retired-1]):
                    raise ValueError("p076 B motion did not stay live after hit or freeze after retirement")
            if n <= CLOSE_WINDOW:
                action = action_observation(take, n, close)
                if action is not None:
                    actions.append(action)
            if n in (PRESS, CUE, hit, hit+1, off, retired, horizon):
                samples.append({"visit": n, "published_attacks": attacks, "receiver_hp": hp, "damage_credit": credit,
                                "free_shapes": shapes, "free_carriers": cells, "free_descriptors": desc,
                                "stock": stock_state[3:]})
        if stock_control is not None and stock_trace != stock_control:
            raise ValueError("p076 B stock schedule changed under pool pressure")
        stock_control = stock_trace
        cases.append({
            "case": "close-b-no-rifle" if close else CASE_NAMES[arm], "visits": horizon, "paid_visit": None if close else CUE,
            "admitted_keys": [key for _, key in inlet.calls[:funded]], "hits": hits, "action_cuts": actions,
            "shape_return_visit": off if funded else None, "carrier_and_descriptor_return_visit": retired if funded else None,
            "carrier_root_cuts": roots[:funded], "samples": samples,
        })
    if next(lines, None) is not None:
        raise ValueError("excess p076 B report rows")
    return cases


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live p076 B output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    rows = verify_source(image, prior)
    packet, pilots = [], []
    for i, (inlet, data) in enumerate(zip(INLETS, payloads(afs), strict=True)):
        reports = [s.fixture_report(fixture, dol, module, (option,), data)
                   for option in (f"--live-b-p076-close-{i}", f"--live-b-p076-{i}")]
        cases = decode(reports[0], inlet, True, packet)+decode(reports[1], inlet, False, packet)
        pilots.append({"borg": inlet.borg, "cases": cases,
                       "ordered_requests": [{"key": key, "site": f"{pc:08X}",
                                             "initial_speed": rows[key]["initial_speed"], "speed_cap": rows[key]["speed_cap"]}
                                            for pc, key in inlet.calls],
                       "source_report_sha256": [sha256(text.encode("ascii")).hexdigest() for text in reports]})
    result = run([native.resolve(strict=True), "--rifle"], input="".join(" ".join(map(str, row))+"\n" for row in packet),
                 capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "Live p076 B: 2800 visits, 12 debits and 18 requests PASS\n":
        raise ValueError("portable p076 B stock schedule did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-b-p076", "revision": 1, "controller_profile": PROFILE,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
            "stage": "st42", "receiver": "gg4e08:000a", "press_visit": PRESS, "debit_site": f"{DEBIT:08X}",
            "matched_stock_world_visits": 4*(3*WINDOW+CLOSE_WINDOW), "paid_debits": 12, "factory_requests": 18,
            "pilots": pilots,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
