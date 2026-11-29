"""Exercise actual Dragon meter calls under the two normal type-4 profiles."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import re
import struct
from subprocess import run

from tools.analyze import retail_live_type60 as scene, retail_natural_ledge as ledge
from tools.analyze.retail_projectile_census import ATLAS_SHA256, INSTALLERS_SHA256
from tools.extract.retail_borg_roster import levels, source_table

s, d = scene.s, scene.d
PRIOR = {
    "gg4e08-code-atlas.json": ATLAS_SHA256,
    "gg4e08-standalone-installers.json": INSTALLERS_SHA256,
    "gg4e08-p125-air-points.json": "2d52f7f55236d7ed9953efbdda1a4415d5add74d6f937b719e5bbfe9d31f86ff",
}
TEXT = (
    (0x800664A0, 144, "0c6f2d5c5eefca037394bae294df3ae24761eebb49e8d19b6bf71f3e75dd34aa"),
    (0x80059068, 208, "ea22383e1d48094534b9c882b22400b794423bdea5657be04bcfab050da3716c"),
    (0x8005568C, 1856, "0f964164be0f7581e45a26f8acd1113b414d13ecdbefeb94be72acde53c156ac"),
    (0x80055DCC, 280, "7f60ab140ba8c7261c2ad34d87e1f41962e0c870e435a5c0efc12f216e6fb4a2"),
    (0x80061338, 440, "b1312388c8c5df27c09b2080217e0340511632a332c27ebb2eb565d35b599966"),
    (0x80061560, 556, "38362458c2adfd2c750e5aa411794cf0b7edc450d0d00709dd27e129fc561497"),
    (0x80061F50, 820, "a0303164f9ff36232171cdf0142b752dcc55379c058bbad7c1363d8065853083"),
)
MOVEMENT = {
    "p060": (1000, "802D5828", "45f2abd2ba689bfede284db2d04749505739bd3a778f7bc93e141f9ea7f9af6e"),
    "p061": (500, "802D5940", "c281589611ceffeac341c0bb5a7abd10d87f202ce38611eb174e4c728b1f7466"),
}
MOTION = (247392, "7caf421dadc4f174bcb077550d38bf6a4e5d57efc9bc1123db1f868a8a100e94")
WINDOW, WARM = 260, 64
CAP, REFILL, COSTS = 10000, 2000, (100, 25, 200, 15)
CALLS = (0x80061FD0, 0x80062114, 0x800614B4, 0x8006170C)
LIFT_CONTINUE = 0x80062158
RATE, FLOOR, ZERO = d.bits(1), d.bits(10), d.bits(0)
LABELS = ("ground-flick", "jump-and-fall", "jump-and-air-dash")
TOKEN = {key: re.compile(rx) for key, rx in {"d": r"\d{1,5}", "h": "[0-9A-F]{8}", "s": "[0-9A-F]{4}"}.items()}


@dataclass(frozen=True)
class Pilot:
    model: int
    member: int
    profile: str
    member_sha256: str
    spec_sha256: str
    view: tuple[int, str]

    @property
    def borg(self):
        return f"gg4e08:{self.model:04x}"


PILOTS = (
    Pilot(0x0500, 553, "p060", "0639a38718e69f28bf60a16fcb3fd109b94d14468c1fb1d8e1c7e0e613ed80db",
          "2e6b23d8c3530d5bf68b9fcc0d0523a1762036c06289f559be1bf8e66bd3b1fe",
          (213120, "10e891e4ff22e51cadbaf748f8d57e976b7ad3ed6b5b741cc1201cb2c89e1a24")),
    Pilot(0x0509, 561, "p060", "c989d4c057f427a6ce4c26417b2955bf75add779fbc5dd064fedc52a26855b93",
          "b7de88e3afcf28b76b9f999b429ea79cf91601cd22aa07ecb4b0ff0111207c38",
          (198112, "484ee46863c1acb2964c2cecdada49c459e0b01693b8c664f33c556779220af2")),
    Pilot(0x050A, 562, "p060", "855af99af3152cf31beda1bc6a76b38dfc30ffeb386bfba8afa2e793ea303edd",
          "cf35de143586bb8bd83f33145d34d7bcf75f21fa9ff794b790c00172a3ddcdb7",
          (199116, "37f7018f5879dd2461b55a83264906ffdd8839cd67e5b90f42f198dcb789e761")),
    Pilot(0x050C, 564, "p061", "d783c78bdf8526c4fc53b529a1e16298418e312fa2d193c1e239926d266c9613",
          "9e916335ba6ca54b3f119addc60128857bc75a0361fc1575ea5edb225bb2b738",
          (213120, "23ae117b5f9a01070d06dc54c0bab6da9e0df154165dbebad4c23cb446916f15")),
    Pilot(0x0515, 572, "p061", "c6e7c63cb641df4925635ff966f59fee3bfaa75b6114fe34e2b98b6d01aec40c",
          "d99ecb678df5cc91f2644bc7d21cf721c1bae3a2b713c8094f5c7fc05cb409b0",
          (198112, "64e0eb3f1fb7d8a59629a305f03b1be203beb020a9a55689e411bca74a44b069")),
    Pilot(0x0516, 573, "p061", "710753b7aaec678994f2c9f5e3f4f8fd6630a7f423d3040f66bd51e1febc7e55",
          "07f287042c287e902de4fcfa03a6148957c9676cad16e1b642cac4be945414f7",
          (199116, "94796b6ef960bb368e9aea29267996db57f2889a76e796fe19c0a1b3b5606735")),
)


def verify_source(image, prior):
    ledge.verify_source(image)
    s.verify_text(image, TEXT)
    for pc in (*CALLS, LIFT_CONTINUE):
        s.link(image, pc, 0x800664A0)
    s.link(image, 0x80055590, 0x8005568C)
    s.link(image, 0x80055598, 0x80059068)
    verify_pilots(image, prior, PILOTS, MOVEMENT)


def verify_pilots(image, prior, pilots, movement):
    profiles = prior["gg4e08-code-atlas.json"]["profiles"]
    actors = {r["id"]: r for r in prior["gg4e08-standalone-installers.json"]["borgs"]}
    for p in pilots:
        row = actors[p.borg]
        hp, config, _ = movement[p.profile]
        at = source_table(image, 0x802D0584, p.model)
        if ((row["profile"], row["spec_record"]) != (p.profile, 0) or profiles[p.profile]["config"] != config
                or image.read(int(config, 16)+1, 1, "data") != b"\x04"
                or struct.unpack(">I", image.read(at, 4)) != (p.member,) or levels(image, p.model)[0][0] != hp):
            raise ValueError("normal Dragon member, profile or movement type changed")


def checked_payloads(afs, pilots, archive_roles, costs):
    grids = ledge.stage_payload(ledge.st42.source_inputs(afs))
    model, member, _, digest, roles = scene.PAIR[0]
    out = []
    with s.open_regular(afs) as f:
        stamp = s.archive_stamp(f)
        s.verify_archive(f)
        archive = s.RetailArchive(f)

        def read(model, member, expected_digest, roles):
            body, found = archive.member(member, model)
            if found != expected_digest or body.entries[1]["size"]:
                raise ValueError("live Dragon normal archive member changed")
            result = []
            for slot, length, fingerprint in roles:
                data = body.read(slot, length)[0]
                if len(data) != length or sha256(data).hexdigest() != fingerprint:
                    raise ValueError(f"live Dragon archive role changed: {model:04x}/{slot}")
                result.append(data)
            return result

        receiver = b"".join(read(model, member, digest, roles))
        for p in pilots:
            body = read(p.model, p.member, p.member_sha256, archive_roles(p))
            if struct.unpack_from(">7h", body[0], 4) != (CAP, 0, REFILL, *costs(p)) or body[0][0x9F] != 5:
                raise ValueError("live Dragon archived resource inputs changed")
            out.append(receiver+b"".join(body)+grids)
        if s.archive_stamp(f) != stamp:
            raise ValueError("live Dragon archive changed during reading")
    return out


def payloads(afs):
    return checked_payloads(afs, PILOTS, lambda p: ((0, 432, p.spec_sha256), (2, 7840, MOVEMENT[p.profile][2]),
                                                   (3, *MOTION), (4, *p.view)), lambda p: COSTS)


def fields(line, tag, shape):
    words = line.split()
    if words[:1] != [tag+":"] or len(words) != 1+len(shape) or any(
            not TOKEN[style].fullmatch(word) for style, word in zip(shape, words[1:], strict=True)):
        raise ValueError(f"malformed {tag} row")
    return tuple(int(word) if style == "d" else word for style, word in zip(shape, words[1:], strict=True))


def cost_slot(arm, n):
    if arm and n == 52:
        return 0
    if (arm == 1 and 53 <= n <= 110) or (arm == 2 and 53 <= n <= 55):
        return 1
    if arm == 2 and n == 88:
        return 2
    if arm == 2 and 89 <= n <= 119:
        return 3
    return 4


def decode(text, pilot, packet):
    if not text.isascii() or len(text) > 140_000:
        raise ValueError("Dragon live air report extent")
    lines = iter(text.splitlines())
    hp, config, _ = MOVEMENT[pilot.profile]
    opened = fields(next(lines, ""), "dragon-air-open", "sddhdddhdd")
    if opened != (f"{pilot.model:04X}", 174, hp, config, 4, 1, 5, FLOOR, 0, CAP) or next(lines, "") != "dragon-air-warm: 64":
        raise ValueError("Dragon normal meter-policy opening changed")
    cases, clock = [], []
    for arm, label in enumerate(LABELS):
        samples, costs = [], [0]*4
        touch, land, refill, idle = (194, 195, 196, None) if arm == 1 else (151, 152, 153, None) if arm == 2 else (0, 0, 0, None)
        roots = []
        for n in range(1, WINDOW+1):
            slot = cost_slot(arm, n)
            multiplier = RATE
            if slot < 4:
                caller = LIFT_CONTINUE if slot == 1 and n > 53 else CALLS[slot]
                if fields(next(lines, ""), "dragon-air-cost", "ddhh") != (n, slot, f"{caller:08X}", multiplier):
                    raise ValueError("Dragon original cost index, caller or rate changed")
                costs[slot] += 1
            row = fields(next(lines, ""), "dragon-air-visit", "d"*9+"h"+"d"*7+"shhhh")
            a, visit, jump, right, prev_cache, recovery_cache, before, delay, points, bucket, meter, end_delay, end_points, selector, lower, cache, attacks, flick, actual_rate, x, y, pose = row
            if ((a, visit, jump, right) != (arm, n, int(bool(arm) and n <= 110),
                                           int((arm == 0 and 8 <= n <= 20) or (arm == 2 and 56 <= n <= 73)))
                    or prev_cache != recovery_cache or max(cache, prev_cache) > 1
                    or delay or points or end_delay or end_points or actual_rate != RATE
                    or not all(abs(d.scalar(word)) < 7500 for word in (x, y, pose))):
                raise ValueError(f"Dragon input, meter rate, or count lane changed: {pilot.borg}/{arm}/{n}")
            recovered = int(bucket, 16)
            packet.append((recovery_cache, before, delay, points, recovered>>16, recovered>>8&255, recovered&255,
                           slot, multiplier, meter, end_delay, end_points))
            if attacks != (2 if arm == 1 and 141 <= n <= touch else 0):
                raise ValueError("Dragon movement-owned publication changed")
            if arm == 0 and (selector not in (0, 1, 2, 3) or cache or meter != CAP or y != FLOOR):
                raise ValueError("grounded Dragon flick did not remain grounded with no dash charge")
            if arm and n in (1, 51, 52, touch, land, refill):
                expected = {
                    1: (4, 56, 0, CAP, CAP), 51: (5, 22, 0, CAP, CAP), 52: (5, 22, 1, CAP, 9900),
                    touch: (7, 8, 1, 8450 if arm == 1 else 9160, 8450 if arm == 1 else 9160),
                    land: (7, 8, 0, 8450 if arm == 1 else 9160, 8450 if arm == 1 else 9160),
                    refill: (7, 8, 0, 8450 if arm == 1 else 9160, CAP),
                }
                if (selector, lower, cache, before, meter) != expected[n] or (n >= touch and (y, pose) != (FLOOR, ZERO)):
                    raise ValueError("Dragon startup, ascent or delayed landing refill changed")
            if arm == 2 and n in (56, 88, 120) and (selector, meter) != {56: (15, 9825), 88: (16, 9625), 120: (17, 9160)}[n]:
                raise ValueError("Dragon air dash request, handoff or recovery changed")
            if n > (20 if arm == 0 else land) and not selector and not cache and y == FLOOR and idle is None:
                idle = n
            if n in {1, 8, 20, 21, 51, 52, 55, 56, 87, 88, 89, 110, 111, 119, 120, 141, touch, land, refill, idle, WINDOW}:
                samples.append({"visit": n, "selector": selector, "lower_slot": lower, "previous_cache": bool(recovery_cache),
                                "airborne_cache": bool(cache), "meter_before": before, "meter_after": meter,
                                "owned_attack_shapes": attacks, "root_x": x, "root_y": y, "pose_clearance": pose})
            if n in (1, WINDOW):
                roots.append((x, y))
            clock.append(row[:19])  # Raw input, resource and dispatch fields; exclude only root and pose words.
        if ((meter, selector, cache, y) != (CAP, 7 if arm else 0, 0, FLOOR)
                or (idle is None) != bool(arm) or (arm == 0 and roots[0] == roots[1])):
            raise ValueError("Dragon ground return or post-landing refill boundary changed")
        if costs != ([0, 0, 0, 0] if not arm else [1, 58, 0, 0] if arm == 1 else [1, 3, 1, 31]):
            raise ValueError("Dragon charged outside the expected movement visits")
        cases.append({"case": label, "cost_calls_by_index": costs, "first_static_contact": touch or None,
                      "first_grounded_refill": refill or None, "returned_idle": idle, "samples": samples})
    if next(lines, None) is not None:
        raise ValueError("excess Dragon movement report rows")
    activity = "\n".join(" ".join(map(str, row)) for row in clock).encode("ascii")
    return {"borg": pilot.borg, "profile": pilot.profile, "cases": cases,
            "resource_and_phase_sha256": sha256(activity).hexdigest(), "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live Dragon air output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    verify_source(image, prior)
    packet, pilots = [], []
    for i, (p, data) in enumerate(zip(PILOTS, payloads(afs), strict=True)):
        text = s.fixture_report(fixture, dol, module, ("--dragon-air", str(i)), data)
        pilots.append(decode(text, p, packet))
    if len({p["resource_and_phase_sha256"] for p in pilots}) != 1:
        raise ValueError("the live type-4 Dragon resource and phase schedules diverged")
    if pilots[0]["cases"][1]["samples"] == pilots[3]["cases"][1]["samples"]:
        raise ValueError("the two normal type-4 profiles lost their distinct source movement observations")
    result = run([native.resolve(strict=True), "--source"], input="".join(" ".join(map(str, row))+"\n" for row in packet),
                 capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "Dragon air meter: 4680 visits, 570 observed charges PASS\n":
        raise ValueError("portable Dragon meter states did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-dragon-air", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
            "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "stage": "st42", "normal_warm_visits": WARM,
            "movement_type": 4, "resource_policy": 1, "meter_capacity": CAP, "grounded_meter_increment": REFILL,
            "meter_costs": COSTS, "matched_resource_visits": len(packet), "actual_debit_calls": len(PILOTS)*95,
            "pilots": pilots,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
