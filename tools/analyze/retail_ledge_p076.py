"""Follow the exact normal p076 movement group across two original ledges."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_b_p076 as rifle, retail_ledge_thresholds as short
from tools.analyze import retail_natural_ledge as ledge

d, s = short.d, short.s
PRIOR = {
    **short.PRIOR,
    "gg4e08-ledge-thresholds.json": short.cohort.binding.SHORT_LEDGE_SHA256,
    "gg4e08-live-b-p076.json": "3e0e6789913f22efef6b25d704d34f26bd7e2c1ed7d7c4d9b82983cfd0455d47",
}
CASES = tuple((p.model, p.member, 500, 140, rifle.CONFIG,
               (432, (rifle.SINGLE_MOTION if len(p.calls) == 1 else rifle.PAIRED_MOTION)[0], p.view[0]),
               p.member_sha) for p in rifle.INLETS)


@dataclass(frozen=True)
class Route:
    stage: str
    member: int
    start: tuple[int, int, int]
    edge: float
    direction: int
    lower: int
    visits: int

    @property
    def height(self):
        return self.start[1]-self.lower


ROUTES = (
    Route("st42", 473, (3920, 110, -950), ledge.EDGE, -1, 10, 80),
    Route("st01", 444, (-3000, 185, -2800), -2884.899733164818, 1, 0, 100),
)
ST01_FACES = (
    (55, "9102ad1ed937ca207e165444d68c22b991b283305f45f8fb4567dc0be452f803"),
    (34, "bad5afa7122603da44adb8273db40e30d51c6517b16af0b0e31595d31b63deb0"),
)


def stage_inputs(afs):
    st42 = ledge.stage_payload(ledge.st42.source_inputs(afs))
    st01_parts = short.stage_inputs(afs)[444]
    primary = st01_parts[0]
    base = 8+struct.unpack_from(">I", primary, 36)[0]
    _, y, z = ROUTES[1].start
    ends = []
    for (ordinal, digest), level in zip(ST01_FACES, (y, ROUTES[1].lower), strict=True):
        raw = primary[base+ordinal*56:base+(ordinal+1)*56]
        values = struct.unpack(">I13f", raw)[1:]
        if (sha256(raw).hexdigest() != digest or values[1:9:3] != (level,)*3
                or values[9:] != (0, 1, 0, -level)):
            raise ValueError("p076 st01 authored ledge planes changed")
        points = list(zip(values[:9:3], values[2:9:3], strict=True))
        ends.append(sorted(a+(b-a)*(z-c)/(e-c) for (a, c), (b, e) in zip(points, points[1:]+points[:1])
                           if c != e and min(c, e) <= z <= max(c, e)))
    if abs(ends[0][1]-ROUTES[1].edge) > 0.0002 or not ends[1][0] < ROUTES[1].edge < ends[1][1]:
        raise ValueError("p076 st01 two-floor path changed")
    return (st42, b"".join(st01_parts))


def decode(text, route, pair, packet):
    report = d.Report(text, 2*(5+route.visits))
    results = []
    start = tuple(map(d.bits, route.start))
    upper, lower = start[1], d.bits(route.lower)
    limit = d.bits(140)
    cross = 11
    falls = route.height > 140
    for seat, (model, _, hp, *_rest) in enumerate(pair):
        tag = f"{model:04X}"
        if report.take("cohort-open", (tag,), "dddhh") != (seat, 174, hp, rifle.CONFIG, limit):
            raise ValueError("p076 ledge lost the exact loaded normal class")
        for arm in range(2):
            if report.take("cohort-control", (tag, arm), "ddhhh") != (4, (route.direction*32)&255 if arm else 0, *start):
                raise ValueError("p076 ledge no-input or analog-only control moved")
        prior_root = start
        crossing, follow, samples = {}, {}, []
        first_landing, idle = None, None
        for n in range(1, route.visits+1):
            if n == cross:
                from_y, to_y, effective, *ends = report.take("cohort-edge", (tag, n), "h"*9)
                before, after = tuple(ends[:3]), tuple(ends[3:])
                bx, ax = map(d.scalar, (before[0], after[0]))
                if ((from_y, to_y, effective, before, after[1:]) != (
                        upper, lower, limit, prior_root, (upper if falls else lower, start[2]))
                        or not (0 < route.direction*(ax-bx) <= 32)
                        or route.direction*(bx-route.edge) > 0 or route.direction*(ax-route.edge) <= 0):
                    raise ValueError("p076 crossing did not sample both authored floors and the live limit")
                packet.extend(bytes.fromhex("".join((*ends, from_y, to_y, effective))))
                crossing = {"visit": n, "entering_root": before, "actor_root": after, "floor_from": from_y,
                            "floor_to": to_y, "scale_applied_limit": effective}
            if n == cross+1:
                x, y, z, selector, lower_slot, cache = report.take("cohort-next", (tag, n), "hhhddd")
                if (y, selector, lower_slot, cache) != ((upper, 6, 7, 1) if falls else (lower, 3, 4, 0)):
                    raise ValueError("p076 switched next actor-pass dispatch")
                follow = {"visit": n, "actor_root": (x, y, z), "selector": selector, "lower_slot": lower_slot, "airborne_cache": cache}
            held, x, y, z, selector, lower_slot, cache, clearance = report.take("cohort-world", (tag, n), "dhhhdddh")
            root = (x, y, z)
            if held != int(n <= cross) or not all(abs(d.scalar(w)) < 10_000 for w in (*root, clearance)):
                raise ValueError("p076 world roots or held-input cut changed")
            if n < cross and (y != upper or z != start[2] or cache):
                raise ValueError("p076 approach left its original upper plane")
            if n == cross and (root != crossing["actor_root"] or cache):
                raise ValueError("p076 crossing changed before the returning world visit")
            if n == cross+1 and ((selector, lower_slot, cache) != (follow["selector"], follow["lower_slot"], follow["airborne_cache"])
                                 or y == lower):
                raise ValueError("p076 next world visit lost its separate root response")
            if not falls and (cache or selector in (6, 7)):
                raise ValueError("p076 within-limit profile entered fall or landing")
            if n > cross and falls and selector == 7 and first_landing is None:
                if not cache or d.bits(d.scalar(y)+d.scalar(clearance)) != lower:
                    raise ValueError("p076 landing no longer contacts the lower floor")
                first_landing = n
            if n > cross and not selector and not cache and idle is None:
                if abs(d.scalar(y)-route.lower) > .01:
                    raise ValueError("p076 idle did not return to the lower floor")
                idle = n
            if n in (1, cross-1, cross, cross+1, 22, 29, 30, 55, route.visits):
                samples.append({"visit": n, "root": root, "selector": selector, "lower_slot": lower_slot,
                                "airborne_cache": cache, "pose_clearance": clearance})
            prior_root = root
        if (first_landing, idle) != ((29, 55) if falls else (None, 22)):
            raise ValueError("p076 landing or idle tail changed")
        results.append({"borg": f"gg4e08:{model:04x}", "crossing": crossing, "following_actor_pass": follow,
                        "source_falls": falls, "default_falls": True, "static_landing_visit": first_landing,
                        "returned_idle_visit": idle, "world_samples": samples})
    return results


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("p076 ledge output already exists")
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    identities, bodies = short.cohort.source_bodies(image, afs, CASES)
    if any(r["class_profile"] != rifle.PROFILE for r in identities):
        raise ValueError("p076 ledge needs the same selected normal profile")
    out = []
    for grid, route in zip(stage_inputs(afs), ROUTES, strict=True):
        packet, cases, source_digests = bytearray(grid), [], []
        for pair in range(2):
            first = pair*2
            option = ("--ledge-p076", str(2*len(out)+pair))
            text = s.fixture_report(fixture, dol.resolve(strict=True), module, option, b"".join(bodies[first:first+2])+grid)
            cases.extend(decode(text, route, CASES[first:first+2], packet))
            source_digests.append(sha256(text.encode("ascii")).hexdigest())
        comparison = run([native.resolve(strict=True), "--p076-ledge", str(route.height)], input=packet,
                         capture_output=True, timeout=20)
        flips = 4 if route.height == 100 else 0
        expected = f"Ledge threshold {route.height}: 4 native endpoint verdicts, {flips} differ from default\n".encode("ascii")
        if comparison.returncode or comparison.stderr or comparison.stdout != expected:
            raise ValueError("portable p076 ledge endpoint mismatch: "+comparison.stderr.decode("utf-8", "replace").strip())
        out.append({"stage": route.stage, "stage_member": route.member, "start": route.start, "edge_x": d.bits(route.edge),
                    "drop_height": route.height, "native_changes_from_default": flips, "source_report_sha256": source_digests,
                    "cases": cases})
    actors = [{**identity, "normal_spec_sha256": pilot.spec_sha} for identity, pilot in zip(identities, rifle.INLETS, strict=True)]
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-ledge-p076", "revision": 1, "controller_profile": rifle.PROFILE,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
            "native_matched_endpoints": 8, "native_default_limit": 45, "actors": actors, "routes": out,
        }, expanded=("actors", "routes")))
    print("p076 ledges: eight native endpoint verdicts match; four change the default")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
