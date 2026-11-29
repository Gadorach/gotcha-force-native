"""Separate a source size target, applied scale and step-limit refresh at a real ledge."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_ground_drop_binding as binding, retail_natural_ledge as ledge

d, s = ledge.departure, ledge.s
PRIOR = {
    binding.LEDGE: binding.LEDGE_SHA256,
    "gg4e08-type60-scale.json": "c0c83f075a4da714b320714c434b70db475ade3b08883e0d081da2dd76b6d4f0",
}
PAIR = (
    (0x0400, 539, 300, "3c12f21bac6742708126cb7d2ffd0a8849f0e071c9e4f18555c88d771b18f03d", (
        (0, 432, "fb363e870dbe1f487c23ee4ce57adac34de9b8269695eef17ba5b59d67045aad"),
        (2, 7840, "b5f1bc574baa2f56e339f2b1db5e65593455bd97f0e1300db0e334c071e7efb9"),
        (3, 167104, "7eb39a3bada79f03c98ec3e2e04c11bece243f404f34f9357bd0cdc014bf808b"),
        (4, 183480, "906791b115b232b07878f86f99f63c4f5e58c5d1cf42b7bcbb306256366a1dfe"),
    )),
    d.ORDINARY[1],
)
TEXT = (
    (0x80055568, 292, "4ef4d2db70068dec76e280773b3d58c546452599966914bffd4f8cbaf56472c7"),
    (0x80059068, 208, "ea22383e1d48094534b9c882b22400b794423bdea5657be04bcfab050da3716c"),
    (0x8005BAB8, 264, "d857580767ae7b19893084b31d12b3a0c9a606a7891ae5e4f3cbaa7672c0ee46"),
    (0x800681E4, 136, "f1ba318aa385e06154b97172910182b31e8584fcae256cb104c0b115c9bba8ae"),
)
ONE = d.bits(1)
COEFFICIENTS = (80, 140)
GOALS = ("3FB33333", "3F333333")
RAMP = d.scalar("3D4CCCCD")


def verify_source(image):
    ledge.verify_source(image)
    binding.verify_writer(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x80055588, 0x80055DCC), (0x80055598, 0x80059068), (0x8005909C, 0x8005BAB8)):
        s.link(image, site, target)
    table, = struct.unpack(">I", image.read(0x804339E0, 4, "data"))
    if (table!=0x802DD5A0 or image.read(0x8043EA20-30208, 4, "data").hex().upper()!="3D4CCCCD"
            or tuple(image.read(table+rank*12, 4, "data").hex().upper() for rank in (17, 14)) != GOALS):
        raise ValueError("scaled ledge size table or ramp changed")
    _, _, rows = binding.census(image)
    if [rows[model]["unit_scale_limit"] for model, *_ in PAIR] != list(COEFFICIENTS):
        raise ValueError("scaled ledge class coefficients changed")


def payload(afs):
    grids = ledge.st42.source_inputs(afs)[-sum(row[0] for row in ledge.st42.GRIDS):]
    out = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for model, index, _, digest, roles in PAIR:
            member, observed = archive.member(index, model)
            if observed != digest or member.entries[1]["size"]:
                raise ValueError("scaled ledge source member")
            for role, size, signature in roles:
                data = member.read(role, size)[0]
                if len(data) != size or sha256(data).hexdigest() != signature:
                    raise ValueError("scaled ledge source role")
                out.append(data)
        if s.archive_stamp(stream) != stamp:
            raise ValueError("scaled ledge archive changed during extraction")
    return b"".join(out)+grids


def advance(applied, goal):
    applied, goal = map(d.scalar, (applied, goal))
    return d.bits(min(goal, applied+RAMP) if applied<goal else max(goal, applied-RAMP))


def decode(text, packet=None):
    trace = d.Report(text, 126)
    outcomes = []
    for seat, coefficient in enumerate(COEFFICIENTS):
        baseline = 0
        cases = []
        for arm in range(4):
            goal = GOALS[seat] if arm else ONE
            if arm==1 and trace.take("scaled-ledge-request", (seat, arm, 0), "hhd") != (ONE, goal, 900):
                raise ValueError("warm size request overwrote the applied scale")
            applied = ONE

            def checked_dimension(refresh, observed, verdict=None):
                if observed != d.bits(coefficient*d.scalar(refresh)):
                    raise ValueError("support limit was not refreshed from the entering applied scale")
                if packet is not None:
                    packet.append((d.bits(coefficient), refresh, observed, f"{int(verdict is not None):08X}",
                                   f"{int(bool(verdict)):08X}"))

            warm = []
            for tick in range(1, 13):
                scale, limit, y, timer = trace.take("scaled-ledge-warm", (seat, arm, tick), "hhhs")
                nxt = advance(applied, goal) if arm==1 else ONE
                if (scale, y, int(timer, 16)) != (nxt, ledge.UP, 900-tick if arm==1 else 0):
                    raise ValueError("quiet size ramp changed pose or timer")
                checked_dimension(applied, limit)
                if tick in (1, 2, 9, 12):
                    warm.append({"visit": tick, "applied_scale": scale, "step_limit": limit})
                applied = scale
            request_visit = None if arm==0 else 0
            if arm>=2:
                request_visit = baseline if arm==2 else baseline-(3 if seat else 6)
                if trace.take("scaled-ledge-request", (seat, arm, request_visit), "hhd") != (ONE, goal, 900):
                    raise ValueError("near-ledge size request did not have the expected input or target")
            tick, refreshed, current, stored, at_walk, limit, x, y, prev_y, cache = trace.take(
                "scaled-ledge-cross", (seat, arm), "d"+"h"*8+"d")
            if not 1<=tick<100 or (arm>=2 and tick<request_visit):
                raise ValueError("scaled ordinary walk exceeded its requested bound")
            if arm==0:
                baseline = tick
            if arm>=2:
                for _ in range(tick-request_visit):
                    applied = advance(applied, goal)
            current_expected = advance(applied, goal)
            dropped = d.scalar(at_walk)<100
            target_drops = d.scalar(d.bits(coefficient*d.scalar(goal)))<100
            post_update_drops = d.scalar(d.bits(coefficient*d.scalar(current)))<100
            if (refreshed, current, stored, at_walk, prev_y, cache, y) != (
                    applied, current_expected, goal, limit, ledge.UP, 0, ledge.UP if dropped else ledge.DOWN):
                raise ValueError("scale, history or support-step decision changed")
            if not 3700<d.scalar(x)<ledge.EDGE:
                raise ValueError("scaled subject did not cross the original ledge")
            checked_dimension(refreshed, at_walk, dropped)
            world_x, world_y, world_scale, world_limit, selector, lower, cache = trace.take(
                "scaled-ledge-settled", (seat, arm, tick), "hhhhddd")
            if (world_x, world_y, world_scale, world_limit, cache) != (x, y, current, at_walk, 0) or selector not in (1, 2):
                raise ValueError("actual returning world crossing did not reproduce the actor decision")
            next_x, next_y, next_scale, next_limit, next_selector, next_lower, next_cache = trace.take(
                "scaled-ledge-settled", (seat, arm, tick+1), "hhhhddd")
            if next_scale != advance(current, goal) or (
                    next_selector==6 and (next_lower!=7 or next_cache!=1)):
                raise ValueError("next world visit changed the size ramp or ordinary fall dispatch")
            checked_dimension(current, next_limit)
            if arm==1 and (dropped==bool(seat==0) or current!=goal):
                raise ValueError("the settled size did not reverse the unit-scale drop verdict")
            if arm==2 and (dropped!=bool(seat==0) or dropped==target_drops or current==goal):
                raise ValueError("the late target did not separate from the refreshed step limit")
            if arm==3 and seat==1 and (dropped or not post_update_drops or current!=goal or next_selector==6):
                raise ValueError("the crossing no longer distinguishes old refresh from newly applied size")
            cases.append({
                "arm": ("unit", "settled-size", "late-request", "refresh-boundary")[arm],
                "request_visit": request_visit, "warm": warm, "visit": tick,
                "refresh_scale": refreshed, "applied_scale_at_walk": current, "target_scale": goal,
                "consumed_step_limit": at_walk, "step_kept_upper_y": dropped, "target_would_keep_upper_y": target_drops,
                "newer_applied_scale_would_keep_upper_y": post_update_drops, "root_at_cross": [x, y],
                "next_world": {"root": [next_x, next_y], "applied_scale": next_scale, "step_limit": next_limit,
                               "selector": next_selector, "lower": next_lower, "airborne_cache": next_cache},
            })
        outcomes.append({**d.actor(PAIR[seat]), "unscaled_coefficient": coefficient,
                         "declared_size_delta": 1 if seat==0 else -2, "cases": cases})
    return outcomes


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("scaled ledge output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    data = payload(afs)
    ledge.stage_payload(data)
    original = s.fixture_report(fixture, dol, module, ("--scaled-ledge",), data)
    packet = []
    rows = decode(original, packet)
    p = run([Path(native).resolve(strict=True), "--source-scales"],
            input="".join(" ".join(r)+"\n" for r in packet), capture_output=True, text=True, timeout=20)
    if p.returncode or p.stderr or p.stdout != "Scaled support: 112 dimension words and 8 crossing decisions PASS\n":
        raise ValueError("portable scaled step witness does not match source")
    with output.open("xb") as stream:
        stream.write(s.encode({"kind": "gf-retail-scaled-ledge", "revision": 1, "prior_receipts": PRIOR,
                               "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
                               "source_stage_member": ledge.st42.MEMBER, "upper_y": 110, "lower_y": 10,
                               "portable_dimension_words": len(packet), "portable_crossings": 8,
                               "source_report_sha256": sha256(original.encode("ascii")).hexdigest(), "cases": rows},
                              expanded=("cases",)))
    print("Scaled ledge: 112 dimension words and 8 crossing decisions")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
