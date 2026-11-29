"""Compare Thunder Robot's live X stock cuts before linked contact."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_type60 as scene, retail_stock_returns as returns

s, d = scene.s, scene.d
PRIOR = "3446ac9aaed274350a66bf7180f91bd3b8f6f6c8c56413e72ede6328a9a6fb1e"
PAIR = (
    scene.PAIR[0],
    (0x0404, 543, 350, "ab20c337299193f1a226c00f724c7eec1fce9aa910b36dbb1d42b3486da44fcf", (
        (0, 432, "60d6f321c738d00e04f37a5ab2ff12d3bf3529fa142dce7fb460faccce478329"),
        (2, 7840, returns.WIRE_HIT_SHA256),
        (3, 158688, "00cab98f943bb68defefb5d5026eca56537e322f13e39a49012677791c3b2344"),
        (4, 153872, "baa3e91b0b8f083de19b46d91f0cd14b92d6a183ccdbe3ef713027bd20c2d89c"),
    )),
)
WINDOWS = (180, 180, 180, 50)
CASES = ("no-press", "carrier-refused", "opening-shape-refused", "admitted-prefix")
CUE, PRESS, RECLAIM = 28, 12, 30
ZERO = d.bits(0)
KINDS = ("debit", "factory-request", "group-8-bind-attempt", "owner-stock-grant")
DEBIT, REQUEST, BIND, FACTORY_GRANT, OPENING_GRANT = (
    (0, "800D84B8", 1), (1, "800D84C8", 0), (2, "800DA260", 0),
    (3, "800DA0AC", 0), (3, "800DA274", 0),
)
CALLS = ((), (DEBIT, REQUEST, FACTORY_GRANT), (DEBIT, REQUEST, BIND, OPENING_GRANT),
         (DEBIT, REQUEST, BIND))
ACTION_PHASES = ((77, 0), (63, 4), (23, 3), (14, 2), (PRESS, 1), (1, 0))


def verify_source(image):
    scene.dual.verify_source(image)
    scene.ledge.st42.verify_source(image)
    r = returns.s
    s.verify_text(image, (*r.TEXT, *r.stock.TEXT, *returns.lifecycle.TEXT, *returns.TEXT))
    for cut, target in ((DEBIT, 0x8006DBE0), (REQUEST, 0x800D9FBC), (BIND, 0x8008AC80),
                        (FACTORY_GRANT, returns.RETURN), (OPENING_GRANT, returns.RETURN)):
        s.link(image, int(cut[1], 16), target)
    for model, member, hp, *_ in PAIR:
        if (image.read(scene.source_table(image, 0x802D0584, model), 4) != struct.pack(">I", member)
                or scene.levels(image, model)[0][0] != hp):
            raise ValueError("live wire normal model or member changed")
    if (r.levels(image, returns.WIRE_MODEL)[0] != (350, 4, 4, 0, 180, 1, 1, 3, 0)
            or image.read(0x803109C0, 4, "data") != bytes.fromhex("800D8470")
            or sha256(image.read(0x80311270, 40, "data")).hexdigest() !=
            "aa80ecf8fa86f16fbca163a02279b9930beb4653a0a580635183e7205acf08ab"
            or struct.unpack(">4I", image.read(0x80311298, 16, "data")) !=
            (0x800DA15C, 0x800DA2F0, 0x800DA9C4, 0x800DA9D8)):
        raise ValueError("live wire normal X or type-43 source definition changed")


def payload(afs):
    body = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for model, index, _, digest, roles in PAIR:
            member, actual = archive.member(index, model)
            if actual != digest or member.entries[1]["size"]:
                raise ValueError("live wire normal archive member changed")
            for role, size, signature in roles:
                chunk = member.read(role, size)[0]
                if len(chunk) != size or sha256(chunk).hexdigest() != signature:
                    raise ValueError("live wire exact archive role changed")
                if model == returns.WIRE_MODEL and role == 2 and returns.reaction_emit.read_group(chunk, 8) != [(24, 7)]:
                    raise ValueError("live wire group 8 changed")
                body.append(chunk)
        if s.archive_stamp(stream) != stamp:
            raise ValueError("live wire archive changed while reading")
    grid = scene.ledge.st42.source_inputs(afs)[-sum(r[0] for r in scene.ledge.st42.GRIDS):]
    return b"".join(body)+grid


def decode(text):
    trace = d.Report(text, 1+sum(WINDOWS)+sum(map(len, CALLS)))
    if trace.take("wire-open", (), "dddddh") != (174, 4, 1, 3, 50, "80310A40"):
        raise ValueError("live wire scene, stocks or descriptor pool changed")
    packet, cases = [], []
    for arm, (case, horizon, cuts) in enumerate(zip(CASES, WINDOWS, CALLS, strict=True)):
        cut_rows, snapshots = [], []
        for n in range(1, horizon+1):
            expected_calls = cuts if n == CUE else ()
            packet.append((len(expected_calls),))
            for kind, site, stock in expected_calls:
                actual = trace.take("wire-call", (arm, n), "dhddh")
                if actual != (kind, site, stock, 1, ZERO):
                    raise ValueError(f"wire call order or inlet changed: {case}/{n}")
                packet.append((kind, *actual[2:]))
                cut_rows.append({"kind": KINDS[kind], "site": site, "stock_at_call": stock})
            row = trace.take("wire-visit", (arm, n), "dddhdddddddd")
            pressed, current, previous, clock, active, phase, shape, attacks, desc, cells, shapes, action = row
            admitted = arm == 3 and n >= CUE
            allocated = admitted or (arm == 2 and CUE <= n < RECLAIM)
            expected_phase = 1 if admitted else 2 if arm == 2 and n == CUE else 3 if arm == 2 and n > CUE else 0
            expected_action = next(phase for start, phase in ACTION_PHASES if n >= start) if arm else 0
            if row != (int(bool(arm) and n == PRESS), int(not admitted), 1, ZERO, int(allocated), expected_phase,
                       int(admitted), int(admitted), 50-int(allocated), int(arm >= 2 and not allocated),
                       int(arm == 3 and not admitted), expected_action):
                raise ValueError(f"wire world tail stock, carrier, shape or action changed: {case}/{n}")
            packet.append((current, previous, clock))
            if n in (PRESS, CUE, horizon) or (arm == 2 and n in (RECLAIM-1, RECLAIM)):
                snapshots.append({"visit": n, "pressed": bool(pressed), "stock": [current, previous, clock],
                                  "carrier_active": bool(active), "carrier_phase": phase, "shape_active": bool(shape),
                                  "published_attacks": attacks, "free_descriptors": desc, "free_carrier_cells": cells,
                                  "free_shape_cells": shapes, "action_phase": action})
        cases.append({"case": case, "visits": horizon, "cue_visit": CUE if cuts else None, "cue_calls": cut_rows,
                      "carrier_reclaimed_visit": RECLAIM if arm == 2 else None, "samples": snapshots})
    return cases, packet


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live wire stock output already exists")
    dol = dol.resolve(strict=True)
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    s.read_metadata(s.MAPS/"gg4e08-stock-returns.json", PRIOR)
    report = s.fixture_report(fixture, dol, module, ("--live-wire-stock",), payload(afs))
    cases, packet = decode(report)
    result = run([native.resolve(strict=True), "--wire"], input="".join(" ".join(map(str, row))+"\n" for row in packet),
                 capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "Live wire stock: 590 visits, 3 debits and 2 returns PASS\n":
        raise ValueError("portable live wire counts did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-wire-stock", "revision": 1,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "prior_stock_returns_sha256": PRIOR, "source_report_sha256": sha256(report.encode("ascii")).hexdigest(),
            "pilot": "gg4e08:0404", "receiver": "gg4e08:000a", "stage": "st42",
            "stock_channel": 2, "stock_mode": 3, "stock_capacity": 1, "refill_preset": 0,
            "paid_debits": 3, "owner_stock_grants": 2, "matched_world_visits": sum(WINDOWS), "cases": cases,
        }, expanded=("cases",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
