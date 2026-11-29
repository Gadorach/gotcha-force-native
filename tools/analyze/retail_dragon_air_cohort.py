"""Compare the other six normal type-4 Dragons in the same scheduled air fixture."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_live_dragon_air as air

s, d = air.s, air.d
PRIOR = {**air.PRIOR, "gg4e08-live-dragon-air.json": "123b53b820b5d527094615f91f3831b72d11214eb1f86b6c4ea90e507125d9d3"}
MACHINE_COSTS = (150, 50, 200, 25)
CYBER_MOTION = (314624, "e2044dbe0e09e65beebfc6a21e8b81cb2872f8c2d2260e3c02e9d65146b06492")
SPACE_MOTION = (339744, "ac2ddbe09e54e49bd6356d7044ab93293d6c8f27fbeb9149616092d529909af9")
VISIT_ROW = "d"*9+"h"+"d"*7+"shhhh"


@dataclass(frozen=True)
class Pilot(air.Pilot):
    hp: int
    config: str
    hit: str
    motion: tuple[int, str]
    costs: tuple[int, int, int, int]
    first_fall_shape: int
    dash_recovery: int
    dash_to_fall: int | None
    dash_contact: int


PILOTS = (
    Pilot(0x0503, 556, "p068", "441a3395c1e4478c365a664a34b61a3ecd17a99381493ae722574b3a22527b0a",
          "1d9fd3cad8cfba0d07f17008791ebe6e068cdb357f09ae0ac22136f3547d366a",
          (218504, "111ec791e05c58f663fe221947f811c05ba50d80164d33d77f1afec45e2f26df"),
          2500, "802FE360", "f9a5873a18409ae72f784668d5897b1545ea881316a9b4875a56e10ad412365c",
          CYBER_MOTION, air.COSTS, 151, 113, None, 141),
    Pilot(0x0504, 557, "p069", "219354db7ad7f1b270392fce790ccab346677086c87c392c805cccf6fd52121f",
          "93fdd0157d6f8aa83460bc7a61dd0d64d0e0e1ed2567799ca43ca99e92ce4b94",
          (179188, "78665f16818057215275c946eaf2c93feef4cb4c42c7492ee0e0e21d44fcf91a"),
          1300, "80325498", "e10a29e00c343509d870236af8b79bd0a5a64adb56e5cb99c6749721120b6635",
          SPACE_MOTION, air.COSTS, 159, 113, 134, 142),
    Pilot(0x0506, 559, "p073", "ece957d8e729fc5f1a1f78fa01735028a126802231848041858c7beeab3ef71b",
          "93b431fb5e0a713e1add0aec3b8b96e8ffa519f9e4cbcc9774c8f3ef6f5a4e42",
          (169956, "5e8b7fcb506aad146d9c170302e8c04fad16e97d49191029220eb5cb686c718f"),
          2000, "802FE478", "d3c335c3a453b257896c960d223d892695bfc3442e526e9455361f18f69d03d1",
          CYBER_MOTION, air.COSTS, 151, 113, None, 141),
    Pilot(0x050F, 567, "p074", "83e1b3c437bc6f3558073ef2136195c3312140252688c1fcaa39fa17c001e2f8",
          "cfb0a9daab30a3e1ef508bfb9929410cd1ca4ec487d18d12fd6787e13666ebc1",
          (218504, "ed78e45f6bd16ebc3db7b25cf5b88735f206bd2f7dfdae9dbf56c0b1ad486c26"),
          1250, "802FE7C0", "330650654c5168a5dbfa9d04388648c2021646aefca24524b0c31aa243d33e2c",
          CYBER_MOTION, MACHINE_COSTS, 151, 113, None, 141),
    Pilot(0x0510, 568, "p070", "16530e8e7f748e9feda808ea29ef617c349c8a78d29ceccedcb3b2373b614a62",
          "177bcfda806c148dddb7796a957ef7ec6a256354cdb9fe9e47593086c77cc9d3",
          (179188, "02e65db06a8afe702e911e962a4e376d904aadd62f2b4ccb082f7bf056e7f4d0"),
          650, "803255B0", "7be93a5bbb68789b4bc741954eaecba3ea3921c0171d82d873d7a7dd288a2b70",
          SPACE_MOTION, air.COSTS, 159, 98, 119, 127),
    Pilot(0x0512, 570, "p075", "74d8f29e05cb63e221e808eb1329a3c739d82dd0c81382f511148e3e46c8ab95",
          "33b54611af651852d2c31224d1796500ef49592faf9c5ad93e2fccccb5a64c46",
          (169956, "5fb9e865dece504a1654981d751b71e2d54eb32327d6ffdf9509b4b310b2cb58"),
          1000, "802FE8D8", "172b8b71a627f1f0ae3974d3d8ae50a6074c10e66cbd149079cdf1cdadde0421",
          CYBER_MOTION, MACHINE_COSTS, 151, 113, None, 141),
)


def slot_at(arm, visit, pilot):
    if arm < 2:
        return air.cost_slot(arm, visit)
    if 52 <= visit <= 55:
        return air.cost_slot(1, visit)
    if visit == 81:
        return 2
    return 3 if 82 <= visit < pilot.dash_recovery else 4


def phase_schedule(arm, pilot):
    if arm == 0:
        return [(1, 0, 1), (8, 1, 2), (21, 3, 4), (111, 0, 1)]
    start = [(1, 4, 56), (51, 5, 22)]
    if arm == 1:
        return start+[(111, 6, 7), (194, 7, 8)]
    mid = [(56, 15, 16), (81, 16, 17), (pilot.dash_recovery, 17, 18)]
    if pilot.dash_to_fall:
        mid.append((pilot.dash_to_fall, 6, 7))
    return start+mid+[(pilot.dash_contact, 7, 8), (pilot.dash_contact+112, 0, 1)]


def decode(text, pilot, packet):
    if not text.isascii() or len(text) > 140_000:
        raise ValueError("normal type-4 Dragon report extent")
    lines = iter(text.splitlines())

    def take(tag, shape):
        return air.fields(next(lines, ""), tag, shape)

    if (take("dragon-air-open", "sddhdddhdd") != (f"{pilot.model:04X}", 174, pilot.hp, pilot.config, 4, 1, 5, air.FLOOR, 0, air.CAP)
            or next(lines, "") != f"dragon-air-warm: {air.WARM}"):
        raise ValueError("normal type-4 Dragon opening changed")
    packet.append(pilot.costs)
    cases = []
    for arm, label in enumerate(air.LABELS):
        phases = phase_schedule(arm, pilot)
        contact = 194 if arm == 1 else pilot.dash_contact if arm == 2 else None
        idle = 111 if arm == 0 else pilot.dash_contact+112 if arm == 2 else None
        first_shape = pilot.first_fall_shape if arm == 1 else None
        calls = [0]*4
        refills, samples = [], []
        want = {n for n, _, _ in phases} | {52, 55, 82, air.WINDOW}
        if contact:
            want.update(range(contact-1, contact+4))
        if first_shape:
            want.update((first_shape-1, first_shape))
        for n in range(1, air.WINDOW+1):
            slot = slot_at(arm, n, pilot)
            rate = air.RATE
            if slot < 4:
                visit, index, caller, rate = take("dragon-air-cost", "ddhh")
                expected = air.LIFT_CONTINUE if slot == 1 and n > 53 else air.CALLS[slot]
                if (visit, index, caller, rate) != (n, slot, f"{expected:08X}", air.RATE):
                    raise ValueError("normal type-4 Dragon cost inlet changed")
                calls[slot] += 1
            a, visit, jump, right, previous, cache, before, delay, points, recovered, meter, end_delay, end_points, selector, lower, airborne, attacks, _, _, x, y, pose = take(
                "dragon-air-visit", VISIT_ROW)
            phase = next((state, lower_slot) for at, state, lower_slot in reversed(phases) if n >= at)
            if ((a, visit, jump, right) != (arm, n, int(bool(arm) and n <= 110),
                                           int((arm == 0 and 8 <= n <= 20) or (arm == 2 and 56 <= n <= 73)))
                    or (selector, lower) != phase or previous != cache
                    or airborne != int(bool(arm) and 52 <= n <= contact)
                    or cache != int(bool(arm) and 53 <= n <= contact+1)
                    or delay or points or end_delay or end_points or pose != air.ZERO
                    or not all(abs(d.scalar(word)) < 7500 for word in (x, y))
                    or ((arm == 0 or n in (contact, contact+1 if contact else None)) and y != air.FLOOR)):
                raise ValueError(f"normal type-4 Dragon phase, cache or floor changed: {pilot.borg}/{arm}/{n}")
            if attacks != (2 if first_shape and first_shape <= n <= contact else 0):
                raise ValueError(f"normal type-4 Dragon publication changed: {pilot.borg}/{arm}/{n}")
            bucket = int(recovered, 16)
            packet.append((cache, before, delay, points, bucket>>16, (bucket>>8)&255, bucket&255,
                           slot, rate, meter, end_delay, end_points))
            if meter > before:
                refills.append((n, before, meter))
            if n in want:
                samples.append({"visit": n, "selector": selector, "root_x": x, "root_y": y,
                                "previous_cache": cache, "airborne_cache": airborne, "meter_after": meter,
                                "owned_attack_shapes": attacks})
        if meter != air.CAP or (contact and (not refills or refills[0][0] != contact+2)) or (not contact and refills):
            raise ValueError(f"normal type-4 Dragon refill changed: {pilot.borg}/{arm}")
        cases.append({"case": label, "phases": phases, "cost_calls_by_index": calls, "first_static_contact": contact,
                      "first_owned_attack_publication": first_shape, "returned_idle": idle, "refills": refills, "samples": samples})
    if next(lines, None) is not None:
        raise ValueError("excess normal type-4 Dragon report rows")
    return {"borg": pilot.borg, "profile": pilot.profile, "meter_costs": pilot.costs,
            "cases": cases, "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def verify_source(image, prior):
    air.verify_source(image, prior)
    air.verify_pilots(image, prior, PILOTS, {p.profile: (p.hp, p.config, p.hit) for p in PILOTS})


def payloads(afs):
    return air.checked_payloads(afs, PILOTS, lambda p: ((0, 432, p.spec_sha256), (2, 7840, p.hit),
                                                      (3, *p.motion), (4, *p.view)), lambda p: p.costs)


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-4 Dragon cohort output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    verify_source(image, prior)
    packet = []
    pilots = [decode(s.fixture_report(fixture, dol, module, ("--dragon-air-heavy", str(i)), payload), p, packet)
              for i, (p, payload) in enumerate(zip(PILOTS, payloads(afs), strict=True))]
    result = run([native.resolve(strict=True), "--source-archived-costs"],
                 input="".join(" ".join(map(str, row))+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "Dragon air meter: 4680 visits, 555 observed charges PASS\n":
        raise ValueError("portable type-4 Dragon cohort resource comparison did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-dragon-air-cohort", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "prior_receipts": PRIOR, "stage": "st42", "normal_warm_visits": air.WARM, "movement_type": 4, "resource_policy": 1,
            "meter_capacity": air.CAP, "grounded_meter_increment": air.REFILL, "matched_resource_visits": 4680,
            "actual_debit_calls": 555, "pilots": pilots,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
