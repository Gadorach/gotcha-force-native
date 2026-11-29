"""Verify separate jump points on three exact normal p125 actors."""
import argparse
from hashlib import sha256
from pathlib import Path

from tools.analyze import retail_ledge_p125 as p125, retail_natural_ledge as ledge, retail_sasuke_air as sasuke
from tools.analyze import retail_live_b_carrier as carrier

s, d = p125.s, p125.d
PRIOR = {
    "gg4e08-sasuke-air-points.json": "e347cab0866c4cf5ad41fcfd0a71d731ef79d040e14d5160e31920d4614b6e1d",
    "gg4e08-ledge-p125.json": "92fdd481660781969414fd0f3d44664433c86236c50848198dbcd98abf06aed0",
    "gg4e08-pose-offset-contact.json": p125.PRIOR["gg4e08-pose-offset-contact.json"],
}
BRANCH_LINES, WORLD_VISITS = 68, 108
ONE_JUMP = (18, 13, 23, 77, 78, 79, 95)  # Hold, spend, fall, contact, land, reset, neutral.
FLOOR, ZERO = d.bits(10), d.bits(0)


def world_decode(lines):
    hold, spend, fall, touch, land, reset, idle = ONE_JUMP
    keep = {1, spend-1, spend, hold, fall, touch-1, touch, land, reset, idle, WORLD_VISITS}
    samples = []
    for visit, row in enumerate(lines, 1):
        n, held, selector, lower, cache, points, meter, y, offset = carrier.stock.fields(row, "p125-air-world", "dddddddhh")
        expected_selector = 4 if visit < spend-1 else 5 if visit < fall else 6 if visit < touch else 7 if visit < idle else 0
        if (n, held, selector, lower, cache, points, meter) != (
                visit, int(visit <= hold), expected_selector, expected_selector+1,
                int(spend <= visit < land), int(spend <= visit < reset), 10000):
            raise ValueError(f"p125 live jump, fall or resource ordering changed at {visit}")
        root, clearance = d.scalar(y), d.scalar(offset)
        if not (-20 <= root < 1000 and 0 <= clearance < 40):
            raise ValueError("p125 live jump root or pose clearance out of scope")
        if (visit < spend or visit >= land) and (y, offset) != (FLOOR, ZERO):
            raise ValueError("p125 takeoff or landing left the selected flat floor")
        if visit == touch and (root >= 10 or not clearance or d.bits(root+clearance) != FLOOR):
            raise ValueError("p125 jump contact did not use its pose-adjusted floor")
        if visit in keep:
            samples.append({"visit": visit, "held": bool(held), "selector": selector, "lower_slot": lower, "airborne_cache": bool(cache),
                            "points_used": points, "meter": meter, "root_y": y, "pose_clearance": offset})
    return {"held_visits": hold, "first_spend": spend, "fall_entry": fall, "static_contact": touch, "landing_entry": land,
            "first_grounded_reset": reset, "neutral": idle, "samples": samples}


def decode(text, pilot):
    lines = text.splitlines()
    if not text.isascii() or len(text) > 18000 or len(lines) != 1+BRANCH_LINES+WORLD_VISITS:
        raise ValueError("p125 air-point report extent")
    if lines[0] != f"p125-air-open: {pilot.model:04X} {pilot.hp} {p125.live.CONFIG}":
        raise ValueError("p125 air-point normal opening changed")
    cuts, world = lines[1:1+BRANCH_LINES], lines[1+BRANCH_LINES:]
    # Only the heading tag differs from the earlier exact normal Sasuke
    # branch protocol. Every state and input word is kept.
    if any(not line.startswith("p125-air-") for line in cuts):
        raise ValueError("p125 air-point bounded branch lane changed")
    edges = sasuke.decode("\n".join("sasuke-air-"+line[len("p125-air-"):] for line in cuts)+"\n")
    live = world_decode(world)
    return {
        "borg": pilot.borg, "normal_member_sha256": pilot.member_digest,
        "bounded_branch_report_sha256": sha256(("\n".join(cuts)+"\n").encode("ascii")).hexdigest(),
        "live_world_report_sha256": sha256(("\n".join(world)+"\n").encode("ascii")).hexdigest(),
        "source_report_sha256": sha256(text.encode("ascii")).hexdigest(),
    }, edges, live


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("p125 air-point output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    sasuke.verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    identities, bodies = p125.short.cohort.source_bodies(image, afs, p125.CASES)
    grid = ledge.stage_payload(ledge.st42.source_inputs(afs))
    pilots, edges, world = [], None, None
    for i, pilot in enumerate(p125.live.INLETS):
        if identities[i]["class_profile"] != "p125" or bodies[i][0x9F] != 3:
            raise ValueError("p125 air-point archive allocation or cap changed")
        seen, branch, scheduled = decode(s.fixture_report(
            fixture, dol, module, (f"--p125-air-{i}",), bodies[3]+bodies[i]+grid), pilot)
        if pilots and (seen["bounded_branch_report_sha256"], seen["live_world_report_sha256"]) != (
                pilots[0]["bounded_branch_report_sha256"], pilots[0]["live_world_report_sha256"]):
            raise ValueError("p125 air-point branch or world schedules differ")
        edges, world = branch, scheduled
        pilots.append({**identities[i], **seen, "normal_spec_sha256": sha256(bodies[i][:432]).hexdigest()})
    comparisons = sasuke.native_report(native)
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-p125-air-points", "revision": 1, "controller_profile": "p125",
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
            "stage": "st42", "air_point_limit": 3, "normal_opening_visit": 174, "pilots": pilots,
            "bounded_branch_observations": len(pilots)*(BRANCH_LINES-1), "returning_world_visits": len(pilots)*WORLD_VISITS,
            "original_edges": edges, "live_jump": world, "native_cases": comparisons,
        }, expanded=("pilots", "native_cases")))
    print("p125 air points: 201 bounded cuts, 324 world visits, and four portable count controls")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
