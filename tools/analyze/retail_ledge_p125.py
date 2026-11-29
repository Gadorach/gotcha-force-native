"""Compare p125 and Sasuke at two actual footstep alignments on one st03 ledge."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_ledge_thresholds as short, retail_live_b_p125 as live

d, s = short.d, short.s
PRIOR = {
    **short.PRIOR,
    "gg4e08-ledge-thresholds.json": short.cohort.binding.SHORT_LEDGE_SHA256,
    "gg4e08-live-b-p125.json": "f523e91bc05b135c5d87c144c3b4b9b2fef1e4d36e8d9c384d9076ae825362a9",
    "gg4e08-pose-offset-contact.json": "26d36361bce267db3434a3953c1ddb8d572c6a87768fefd091f06d38d017bbf3",
    "gg4e08-type0-contact-cohort.json": live.PRIOR["gg4e08-type0-contact-cohort.json"],
}
CASES = tuple((p.model, p.member, p.hp, 40, live.CONFIG, (432, live.MOTION[0], p.view[0]), p.member_digest)
              for p in live.INLETS)+(short.cohort.CASES[0],)
STAGE = 446
STARTS = ((997, 50, 4100), (993, 50, 4100))
FLOORS = (("423F95E6",)*3+("40A00000",), ("40A00000",)*3+("4244BCE1",))
# Crossing, first static landing (if any), and idle. Keep the Sasuke
# control separate: the 4-unit change puts him on the opposite footprint.
TIMINGS = (((30, None, 41),)*3+((20, 32, 54),), ((30, 44, 62),)*3+((19, None, 30),))


def decode(text, route_index, pair, packet):
    stage, _, edge, direction, lower, _, _, _ = short.ROUTES[0]
    if stage != STAGE:
        raise ValueError("p125 st03 stage identity changed")
    first = pair*2
    layout = (STARTS[route_index], edge, direction, lower, (80, 100)[route_index])
    targets = tuple(map(d.scalar, FLOORS[route_index][first:first+2]))
    report = short.decode_pair(text, layout, CASES[first:first+2], tails=True, floor_targets=targets)
    for row, timing in zip(report, TIMINGS[route_index][first:first+2], strict=True):
        cross = row["crossing"]
        if (cross["visit"], row["first_static_landing"], row["returned_idle"]) != timing:
            raise ValueError("p125 step alignment or landing tail changed")
        if cross["to_floor"] == d.bits(lower):
            if not row["source_keeps_upper_y"] or row["native_default_keeps_upper_y"]:
                raise ValueError("p125 flat-lower control lost the discriminating 45-unit drop")
            packet.extend(bytes.fromhex("".join((*cross["entering_root"], *cross["actor_root"], cross["from_floor"],
                                                 cross["to_floor"], cross["limit_bits"]))))
        elif row["first_static_landing"] is not None or row["source_keeps_upper_y"]:
            raise ValueError("p125 slope approach was incorrectly admitted as a fall")
    return report


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("p125 ledge output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    actors, bodies = short.cohort.source_bodies(image, afs, CASES)
    if [a["class_profile"] for a in actors[:3]] != [live.PROFILE]*3:
        raise ValueError("p125 ledge loaded a different class")
    detached = prior["gg4e08-type0-contact-cohort.json"]
    for actor, p in zip(actors[:3], live.INLETS, strict=True):
        spec = next(row["normal_spec_sha256"] for row in detached["cases"] if (row["borg"], row["key"]) == (p.borg, p.key))
        actor["normal_spec_sha256"] = spec
    if prior["gg4e08-live-b-p125.json"]["controller_profile"] != live.PROFILE:
        raise ValueError("p125 ledge cannot join its prior normal receipt")
    grids = b"".join(short.stage_inputs(afs)[STAGE])
    packet, out = bytearray(grids), []
    for route_index, start in enumerate(STARTS):
        samples, hashes = [], []
        for pair in range(2):
            first = pair*2
            text = s.fixture_report(fixture, dol, module, ("--ledge-p125", str(route_index*2+pair)),
                                    b"".join(bodies[first:first+2])+grids)
            rows = decode(text, route_index, pair, packet)
            samples.extend({**a, **r} for a, r in zip(actors[first:first+2], rows, strict=True))
            hashes.append(sha256(text.encode("ascii")).hexdigest())
        out.append({"start": start, "source_report_sha256": hashes, "cases": samples})
    check = run([native.resolve(strict=True), "--p125-ledge"], input=packet, capture_output=True, timeout=20)
    if check.returncode or check.stderr or check.stdout != b"Ledge threshold 45: 4 native endpoint verdicts, 4 differ from default\n":
        raise ValueError("portable p125 flat endpoint mismatch: "+check.stderr.decode("utf-8", "replace").strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-ledge-p125", "revision": 1, "controller_profile": live.PROFILE,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "prior_receipts": PRIOR,
            "stage": "st03", "stage_member": STAGE, "native_matched_flat_endpoints": 4,
            "native_default_limit": 45, "flat_drop": 45, "cases": out,
        }, expanded=("cases",)))
    print("p125/Sasuke: four flat endpoint verdicts match; slopes remain a separate control")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
