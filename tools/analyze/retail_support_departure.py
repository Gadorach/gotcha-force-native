"""Observe ordinary and alternate support departures on the same static floor."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import struct
from subprocess import run

from tools.analyze import retail_hover_floor as old
from tools.extract.retail_borg_roster import levels, source_table

s, st42 = old.s, old.st42
PRIOR = {"gg4e08-dual-scene-entry.json": old.DUAL_SHA256,
         "gg4e08-pose-offset-contact.json": "26d36361bce267db3434a3953c1ddb8d572c6a87768fefd091f06d38d017bbf3"}
ORDINARY = (
    (0x0102, 500, 250, "e46ecb42599c8fafe923f6de1dbcd0a86fe5df1c03ec92b12890334e31466808", (
        (0, 432, "70622090ddfb3e0207beb42621ff8c863ab86dd88de9d343d762996c26523c8a"),
        (2, 7840, "865b653ddfdc4fee6c452a6e0660e9fd3369bd842b9d6f8c22b48a6d1a6a2f7d"),
        (3, 407232, "223919b47c92fdc47bb5c109acc01b5274117c23c9fe7563d6d03049fbef0318"),
        (4, 215948, "934c604eff7337c48b6a9e8794a8ae4257cc61d64dc26e614e28b38c3f57c7dc"),
    )),
    (0x0600, 575, 500, "1f89a3b6721ab88c4ab8f07630d6eac3aa7ab2daefbb8e56e789fdaf656e734a", (
        (0, 432, "c1dc203649224c2e69c5d80fa872b550462aa7742173fa675632786858007393"),
        (2, 7840, "89e4a919e5989aad5b2fb36985d55859b8cfdf9387bec0149265cbf716b9aec3"),
        (3, 350016, "bbaeaba76e322bce48e307c7695bb43c026d008a4fa3102369ad010c1addc78f"),
        (4, 180648, "2362a75513d8f9748b047d0430a39ca4b5571256e81e7282290ebf988c137b21"),
    )),
)
AIRCRAFT = (
    (0x0D02, 674, 200, "4149981bdc88a493bd5554c7ff1c13cceb15c01dd830a9a1b045108187a6e39a", (
        (0, 432, "58a71dd618a45838a4a691cd6091d15bea8c17edce0e24738808516bbfe29271"),
        (2, 7840, "8a1cf28147c75aa970db3d08c08aba0a441ce8717d14cb0d0012e2c7c1401e3d"),
        (4, 141940, "a988fd65b07d857120825d07f160443bce5745e4f148e7e4450c6574ec7fb7d5"),
    )),
    (0x0D03, 675, 250, "ffd2ee7b9a9aec0fe7a31702a5abcb853820cdf3770a234c6ed41d978c62c2a1", (
        (0, 432, "acd4ce064b1311db2f8c456f6e7341b6efc2d77b3e522a526e1d7fed7415b855"),
        (2, 7840, "2eedbece07b7a5ddeecd7b6c8ad3731cc176b8e19666ae42033a2c0054b80cf3"),
        (4, 130044, "8433bc33f2ef29efe2a8f54dade5e691a0cf083b3f415827c33bbe734f595e17"),
    )),
)
TEXT = (
    (0x8005685C, 164, "9ad43b6e8ed1d405fa3c2e0fc0803871f93353c6ebf6f7ae7585d07211bf41a6"),
    (0x8005913C, 180, "ae9d04496b94a8823bda233ea5be5e51b2a7855fe462b83ba29c251cc4e3188b"),
    (0x80068DF8, 420, "975733da691528eb19e1ddc92bef341167d1a60154dad7d79836d26f967267c9"),
    (0x8003D6E4, 640, "3788a13d2282f6b5ae753eb0d7f29c13289f305f35665a0122ce54e8e1fca7b3"),
    (0x8006A5A4, 196, "b8011013126cc469e638dbcc04d788274b48d90f73595016a7d0cb2e7abf091c"),
    (0x8005FECC, 772, "32a4f703f32fac7eae3625b95009e0d9cabddbc9241e68c7d8eee1eb174220ff"),
    (0x80063D58, 352, "3225eb3b29a4913b52bac544e9fe2f00a09c1ca63de77196ceb429c7c123b260"),
    (0x80063EB8, 244, "8ea445338f4ee4e77444e6f869f44b59a601fd94750d82c6078aea8b2e6be3ac"),
    (0x80065E64, 76, "639d986cce7856b16e4cc71c6a88e2b20df50b7561a816f3e90805d96f37281f"),
)
FLOOR = "41200000"
ZERO = "00000000"
scalar = old.scalar


def bits(value):
    return struct.pack(">f", value).hex().upper()


def verify_source(image):
    old.verify_source(image)
    st42.verify_source(image)
    s.verify_text(image, TEXT)
    for site, entry in ((0x80059174, 0x80068DF8), (0x80068E48, 0x8003D6E4),
                        (0x80068F30, 0x8006A5A4), (0x80063E64, 0x800677B0),
                        (0x80063EA0, 0x8006A750), (0x80063F94, 0x800677B0)):
        s.link(image, site, entry)
    for model, member, hp, *_ in ORDINARY+AIRCRAFT:
        if (image.read(source_table(image, 0x802D0584, model), 4) != struct.pack(">I", member)
                or levels(image, model)[0][0] != hp):
            raise ValueError("support departure normal identity")


def payloads(afs):
    grids = st42.source_inputs(afs)[-sum(row[0] for row in st42.GRIDS):]
    result = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for cases in (ORDINARY, AIRCRAFT):
            data = []
            for model, index, _, expected, roles in cases:
                member, digest = archive.member(index, model)
                if (digest != expected or member.entries[1]["size"]
                        or cases is AIRCRAFT and member.entries[3]["size"]):
                    raise ValueError("support departure archive identity")
                for role, size, digest in roles:
                    chunk = member.read(role, size)[0]
                    if len(chunk) != size or sha256(chunk).hexdigest() != digest:
                        raise ValueError("support departure archive role identity")
                    data.append(chunk)
            result.append(b"".join(data)+grids)
        if s.archive_stamp(stream) != stamp:
            raise ValueError("support departure archive changed while reading")
    return result


class Report:
    def __init__(self, text, count):
        self.rows = text.splitlines()
        self.at = 0
        if not text.isascii() or len(text) > 48_000 or len(self.rows) != count:
            raise ValueError("support departure report extent")

    def take(self, tag, identity, fmt):
        prefix = [tag+":", *map(str, identity)]
        if self.at>=len(self.rows):
            raise ValueError("missing support departure observation")
        row = self.rows[self.at].split()
        self.at += 1
        values = row[len(prefix):]
        if row[:len(prefix)] != prefix or len(values) != len(fmt) or any(
                re.fullmatch({"d": r"\d{1,5}", "i": r"-?\d{1,5}", "h": "[0-9A-F]{8}", "s": "[0-9A-F]{4}"}[kind], x) is None
                for kind, x in zip(fmt, values, strict=True)):
            raise ValueError(f"support departure row {self.at} changed: {tag}")
        return tuple(int(x) if kind in ("d", "i") else x for kind, x in zip(fmt, values, strict=True))


def actor(case):
    model, member, hp, digest, _ = case
    return {"borg": f"gg4e08:{model:04x}", "member": member, "member_sha256": digest, "level_one_hp": hp}


def decode_ordinary(text, probe=None):
    report = Report(text, 112)
    outcomes = []
    for seat, (threshold, touch, idle, acceleration) in enumerate(((40, 13, 39, "BF333333"), (140, 15, 41, "BFC00000"))):
        gates = []
        for arm in range(3):
            inlet = bits(10+threshold+arm-1)
            rows = []
            for visit in range((idle+2 if arm==2 else 3)+1):
                if visit == 1:
                    if arm==2:
                        y, previous, floor, limit, falling = report.take("departure-history", (seat,), "hhhhd")
                        if (y, previous, floor, limit, falling) != (inlet, bits(10+threshold), FLOOR, bits(threshold), 0):
                            raise ValueError("ground step did not compare the substituted previous Y")
                        if probe is not None:
                            probe.append((floor, previous, limit, f"{falling:08X}"))
                    y, previous, floor, limit, falling, after, marker, timer = report.take("departure-gate", (seat, arm), "hhhhdhdh")
                    accepted = int(arm==2)
                    if (y, previous, floor, limit, falling, after, marker, timer) != (
                            inlet, inlet, FLOOR, bits(threshold), accepted, inlet if accepted else FLOOR,
                            accepted, bits(30) if accepted else ZERO):
                        raise ValueError("strict ordinary correction verdict changed")
                    gates.append({"drop": threshold+arm-1, "falling": bool(falling), "output_y": scalar(after)})
                    if probe is not None:
                        probe.append((floor, previous, limit, f"{falling:08X}"))
                if arm==2 and visit==touch:
                    snap, offset = report.take("departure-contact", (seat, visit), "hh")
                    if bits(scalar(snap)+scalar(offset)) != FLOOR:
                        raise ValueError("ordinary contact did not satisfy the original offset plane")
                typ, sel, upper, lower, cache, phase, gate, pad, x, y, z, prev, speed, v, delta, limit, timer, callback, owner, off, meter, points = (
                    report.take("departure", (seat, arm, visit), "d"*8+"h"*12+"dd"))
                if (typ, limit, owner, meter, points, pad) != (0, bits(threshold), ZERO, 10000, 0, int(arm==2 and visit>idle)):
                    raise ValueError("ordinary departure changed actor/support/resource/input scope")
                if visit<=idle and (x, z) != (bits(150 if seat==0 else 450), bits(300)):
                    raise ValueError("ordinary neutral drop drifted")
                if visit==0 and (sel, y, prev, v, cache, gate) != (0, inlet, FLOOR, ZERO, 0, 0):
                    raise ValueError("ordinary suspended-root fork inlet changed")
                if visit and arm<2 and (sel, y, prev, v, cache, gate) != (0, FLOOR, inlet if visit==1 else FLOOR, ZERO, 0, 1):
                    raise ValueError("within-limit controls departed instead of sampling a new height")
                if arm==2:
                    if 1<=visit<touch:
                        old_y, old_v = rows[-1]["root_y"], rows[-1]["vertical_speed"]
                        if (sel, lower, cache, prev, speed, delta, timer, callback, y, v) != (
                                6, 7, 1, old_y, ZERO, acceleration, bits(31-visit), "80065E64",
                                bits(scalar(old_y)+scalar(old_v)), bits(scalar(old_v)+scalar(acceleration))):
                            raise ValueError("ordinary fall velocity or height ordering changed")
                    if visit==touch and (sel, lower, cache, y, off, v, callback) != (7, 8, 1, snap, offset, ZERO, ZERO):
                        raise ValueError("ordinary callback did not choose landing")
                    if touch<visit<idle and (sel, cache, y, v) != (7, 0, FLOOR, ZERO):
                        raise ValueError("ordinary landing entry/return boundary changed")
                    if visit==idle and (sel, lower, cache, y) != (0, 1, 0, FLOOR):
                        raise ValueError("ordinary landing did not return to neutral")
                    if visit>idle and (sel, lower, cache, y) != (13, 14, 0, FLOOR):
                        raise ValueError("fresh direction did not reach the observed ordinary ground dash")
                rows.append({"visit": visit, "selector": sel, "lanes": [upper, lower], "airborne_cache": cache,
                             "root_y": y, "vertical_speed": v, "contact_offset": off, "correction_called": bool(gate),
                             "phase": phase})
        outcomes.append({**actor(ORDINARY[seat]), "step_limit": threshold, "drop_cases": gates,
                         "previous_y_equality_control": True, "fall_acceleration": acceleration,
                         "pre_contact_fall_updates": touch-1,
                         "edges": [rows[i] for i in (0, 1, touch-1, touch, touch+1, idle, idle+1, idle+2)]})
    return outcomes


def decode_aircraft(text):
    report = Report(text, 189)
    for visit in range(13):
        for seat, limit in enumerate((80, 40)):
            if report.take("aircraft-open", (seat, visit), "dddddhhhh") != (6, 0, 0, 38, 1, FLOOR, bits(limit), ZERO, ZERO):
                raise ValueError("alternate aircraft neutral was mistaken for grounded")
    cases = []
    for seat, (limit, touch) in enumerate(((80, 83), (40, 70))):
        selected = []
        for visit in range(touch+3):
            if visit==1:
                flags, y = report.take("aircraft-guard", (seat,), "hh")
                if not int(flags, 16)&0x40 or y!=bits(151):
                    raise ValueError("alternate correction did not return at its airborne guard")
            if visit==touch and report.take("aircraft-contact", (seat, visit), "hhh") != (FLOOR, ZERO, ZERO):
                raise ValueError("alternate contact wrote the wrong static snap")
            selector, upper, lower, cache, gate, pad, x, y, z, velocity, timer, step, ordinary_timer, callback, owner, off = (
                report.take("aircraft-drop", (seat, visit), "d"*6+"h"*10))
            expected = (0, 38) if visit<20 or visit==touch else (6, 39) if visit<touch else (38, 50)
            if (selector, lower) != expected or (upper, cache, step, ordinary_timer, owner, bool(pad)) != (
                    0, 1, bits(limit), ZERO, ZERO, visit>touch):
                raise ValueError("alternate route leaked ordinary landing or renewed-input policy")
            if visit<=20 and (y, velocity, timer, callback, gate) != (
                    bits(151), ZERO, bits(19-visit), ZERO, int(visit!=0)):
                raise ValueError("alternate idle stand-off did not select falling after the countdown")
            if 20<visit<touch and (gate or callback!="80065E64" or scalar(y)<=10):
                raise ValueError("alternate fall left its airborne continuation")
            if visit>=touch and (y, velocity, callback, off) != (FLOOR, ZERO, ZERO, ZERO):
                raise ValueError("alternate contact did not return directly to the native source neutral state")
            if visit in (0, 1, 19, 20, 21, touch-1, touch, touch+1, touch+2):
                selected.append({"visit": visit, "selector": selector, "lower": lower, "airborne_cache": cache,
                                 "root": [x, y, z], "vertical_speed": velocity,
                                 "idle_clock": timer, "continuation": callback})
        cases.append({**actor(AIRCRAFT[seat]), "ordinary_step_limit_unused": limit,
                      "first_correction_inlet_flags": flags, "edges": selected})
    return cases


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("support departure output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    ground, air = (s.fixture_report(fixture, dol, module, (mode,), payload) for mode, payload in zip(
        ("--ground-departure", "--aircraft-departure"), payloads(afs), strict=True))
    packet = []
    ordinary = decode_ordinary(ground, packet)
    aircraft = decode_aircraft(air)
    proc = run([Path(native).resolve(strict=True), "--source-bands"],
               input="".join(" ".join(row)+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    if (proc.returncode or proc.stderr or
            proc.stdout != "Support step: 6 original boundary verdicts and 2 history controls PASS\n"):
        raise ValueError("portable support step comparison failed")
    blob = s.encode({"kind": "gf-retail-support-departure", "revision": 1,
                     "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
                     "source_stage_member": st42.MEMBER, "prior_receipts": PRIOR, "static_floor_y": 10,
                     "portable_verdict_matches": len(packet), "normal": ordinary, "alternate_type_6": aircraft,
                     "source_observation_sha256": [sha256(text.encode("ascii")).hexdigest() for text in (ground, air)]},
                    expanded=("normal", "alternate_type_6"))
    with output.open("xb") as stream:
        stream.write(blob)
    print("Support departure: six boundary verdicts, two history controls, two ordinary/alternate pairs")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
