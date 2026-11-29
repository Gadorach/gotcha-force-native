"""Compare short original flat ledges against the native 45-unit default."""
import argparse
from hashlib import sha256
from io import BytesIO
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_ledge_cohort as cohort
from tools.analyze.retail_st42_wall import PzzArchive, RangeFile

d, s = cohort.d, cohort.s
PRIOR = {**cohort.PRIOR, "gg4e08-ledge-cohort.json": "3f9de1433579f12726b6a8dd55262cb573327c762318969a80889009ecf8cef4"}
STAGES = {
    444: (b"st01.pzz", "8ab7b91b682956315a8070c4a5eeda6ce78eb4b411eec8748fb7320f0c511738", (
        (38260, "eea8b5eb3121b5762b4f7aea57e13dc377f7ccb4de774d9a80c53ca606375461"),
        (108564, "dbb0c264a0ac08bdbc9f699d8cc01b200fa545dec36985800d1020b039aca242"),
        (28332, "fa8603bed465e134c6042bbd30273d2c3bdfec8e5049a7036b95d08b11fa1c31"),
    )),
    446: (b"st03.pzz", "4e16f892e2ae141ff07649a744a925416254bef2b6a195dcfd126e3b3d1c8e50", (
        (94812, "351036774dfd014f493c6165beea2df3a169dcb9a5c7b7bd1a49bff76d2588c1"),
        (52556, "ddcc91eee6999d34fa6053c131bbcd91b26cc0ab633ebbf9858d9967be1ee8f2"),
        (14356, "14f47b8575ab7b2b1edfd466328ead0fa1925625da5ff74b3926dfefda39c0a3"),
    )),
}
# Stage, start (XZ fixed), geometric edge X at that Z, forward sign, lower plane,
# world bound, cohort actor indices, and primary triangle anchors (not selected IDs).
ROUTES = (
    (446, (997, 50, 4100), 826.013273112727, -1, 5, 80, (0, 1), (
        (963, "8f1346bbf39a745cb84f069fd4f2e4a78d08750ec1a8534a73a3982ee315a6ca"),
        (511, "6976ae55b6f541fd066b354f140b1be72d3d791af50956520466f8ea00b482af"),
    )),
    (446, (-3404, 50, -3098), -3304.6188523921846, 1, 0, 80, (0, 1), (
        (745, "f836d28c6292116721c33eb5d424e47b1977e9286fbc42bb259fd0940c94efec"),
        (903, "b63b38c88d8a8e517b5f451086790d34833cc193513891df81409dae67a131ff"),
    )),
    (444, (-4050, 70, -381), -3950.0029296875, 1, 0, 150, (3, 5), (
        (38, "b4edf1fa90c6ff3d5b9f8a1eb1dd4881c8fa8380aba770fec8f63bb6d77f3e66"),
        (217, "41b18b38ed43f71d6cfbe8b7a428e9c183a1902cab7a6c8320c6389db4c23ecc"),
    )),
)


def bounded_stage(archive, index, definition):
    name, digest, specs = definition
    packed = archive.payload(index, 2 << 20)
    if archive.names[index] != name or archive.names.count(name) != 1 or sha256(packed).hexdigest() != digest:
        raise ValueError("short ledge stage member changed")
    stage = PzzArchive(RangeFile(BytesIO(packed), 0, len(packed)))
    if len(stage.entries) != 4:
        raise ValueError("short ledge stage role count")
    grids = []
    for slot, (size, signature) in enumerate(specs, 1):
        raw = stage.read(slot, size)[0]
        if (len(raw) != size or sha256(raw).hexdigest() != signature
                or struct.unpack_from(">6I", raw) != (0x53544948, size, 500, 500, 42, 42)):
            raise ValueError("short ledge grid identity")
        grids.append(raw)
    return grids


def stage_inputs(afs):
    result = {}
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for index, definition in STAGES.items():
            result[index] = bounded_stage(archive, index, definition)
        if s.archive_stamp(stream) != stamp:
            raise ValueError("short ledge archive changed while reading")
    for stage, (_, up, z), edge, sign, down, _, _, faces in ROUTES:
        primary = result[stage][0]
        base = 8+struct.unpack_from(">I", primary, 36)[0]
        extents = []
        for (ordinal, digest), y in zip(faces, (up, down), strict=True):
            raw = primary[base+56*ordinal:base+56*(ordinal+1)]
            coords = struct.unpack(">I13f", raw)[1:]
            if sha256(raw).hexdigest() != digest or coords[1:9:3] != (y,)*3 or coords[9:] != (0, 1, 0, -y):
                raise ValueError("short ledge plane changed")
            vertices = tuple(zip(coords[:9:3], coords[2:9:3], strict=True))
            extents.append(sorted(a+(b-a)*(z-u)/(v-u) for (a,u), (b,v) in
                                  zip(vertices, vertices[1:]+vertices[:1], strict=True) if u != v and min(u,v) <= z <= max(u,v)))
        if abs(extents[0][int(sign>0)]-edge) > .0002 or not extents[1][0] < edge < extents[1][1]:
            raise ValueError("short ledge ray no longer leaves the upper face above the lower face")
    return result


def decode(text, route, endpoints=None):
    _, *layout, actors, _ = ROUTES[route]
    return decode_pair(text, layout, tuple(cohort.CASES[i] for i in actors), endpoints)


def decode_pair(text, layout, cases, endpoints=None, *, tails=False, floor_targets=None):
    start, edge, sign, declared_down, visits = layout
    upper = start[1]
    up_word = d.bits(upper)
    start = tuple(map(d.bits, start))
    report = d.Report(text, 2*(5+visits))
    outcomes = []
    for seat, (model, _, hp, step_limit, config, *_rest) in enumerate(cases):
        down = floor_targets[seat] if floor_targets is not None else declared_down
        down_word = d.bits(down)
        tag = f"{model:04X}"
        if report.take("cohort-open", (tag,), "dddhh") != (seat, 174, hp, config, d.bits(step_limit)):
            raise ValueError("short ledge did not open its exact normal class")
        for arm in range(2):
            if report.take("cohort-control", (tag, arm), "ddhhh") != (4, (sign*32)&255 if arm else 0, *start):
                raise ValueError("short ledge control moved")
        cross = None
        previous = start
        end_pass = {}
        world_samples = {}
        landing, idle = None, None
        fall = upper-down > step_limit
        for n in range(1, visits+1):
            held = cross is None
            if report.at < len(report.rows) and report.rows[report.at].startswith("cohort-edge:"):
                if not held or not 2 <= n < visits:
                    raise ValueError("unexpected short ledge crossing")
                old_floor, new_floor, used, *points = report.take("cohort-edge", (tag, n), "h"*9)
                old, actor = tuple(points[:3]), tuple(points[3:])
                if ((old_floor, new_floor, used, old, old[1], old[2], actor[1], actor[2]) !=
                        (up_word, down_word, d.bits(step_limit), previous, up_word, start[2],
                         up_word if fall else down_word, start[2])
                        or sign*(d.scalar(old[0])-edge)>0 or sign*(d.scalar(actor[0])-edge)<=0
                        or not 0 < sign*(d.scalar(actor[0])-d.scalar(old[0])) <= 32):
                    raise ValueError("short ledge actor endpoint or strict verdict changed")
                cross = n
                end_pass = {"visit": n, "from_floor": old_floor, "to_floor": new_floor,
                            "entering_root": old, "actor_root": actor, "limit_bits": used}
                if endpoints is not None:
                    endpoints.extend(bytes.fromhex("".join((*old, *actor, old_floor, new_floor, used))))
            if cross is not None and n == cross+1:
                x, y, z, selector, lower, cache = report.take("cohort-next", (tag, n), "hhhddd")
                if (y, selector, lower, cache) != ((up_word, 6, 7, 1) if fall else (down_word, 3, 4, 0)):
                    raise ValueError("short ledge next actor visit lost the ordinary follow-up")
                end_pass["next_actor_pass"] = {"root": (x, y, z), "selector": selector, "lower": lower,
                                                "airborne_cache": cache}
            steer, x, y, z, selector, lower, cache, pose_y = report.take("cohort-world", (tag, n), "dhhhdddh")
            root = (x, y, z)
            if steer != held or not all(abs(d.scalar(w))<10_000 for w in (*root, pose_y)):
                raise ValueError("short ledge input or world root changed")
            if cross is None:
                if cache or z != start[2] or sign*(d.scalar(x)-d.scalar(previous[0])) < 0:
                    raise ValueError("short ledge strayed from its upper approach")
            elif n == cross and (root != end_pass["actor_root"] or selector not in (1, 2) or cache):
                raise ValueError("short ledge did not return through its actor crossing")
            elif n == cross+1 and ((selector, lower, cache) != ((6, 7, 1) if fall else (3, 4, 0))
                                   or (fall and y != up_word)):
                raise ValueError("short ledge world lost its next dispatch")
            world_samples[n] = {"visit": n, "root": root, "selector": selector, "lower": lower, "airborne_cache": cache}
            if tails:
                world_samples[n]["pose_clearance"] = pose_y
                if cross is not None and n > cross:
                    if fall and selector == 7 and landing is None:
                        if not cache or d.bits(d.scalar(y)+d.scalar(pose_y)) != down_word:
                            raise ValueError("short ledge landing lost its pose-adjusted floor")
                        landing = n
                    if not selector and not cache and abs(d.scalar(y)-down) < .01 and idle is None:
                        idle = n
            previous = root
        if cross is None:
            raise ValueError("missing short ledge crossing")
        keep = {1, cross-1, cross, cross+1}
        additional = {}
        if tails:
            if idle is None or (fall and (landing is None or not cross < landing < idle)):
                raise ValueError("short ledge did not return to idle within its world horizon")
            keep |= {idle} | ({landing, landing+1} if landing else set())
            additional = {"first_static_landing": landing, "returned_idle": idle}
        outcomes.append({"seat": seat, "source_keeps_upper_y": fall, "native_default_keeps_upper_y": upper-down > 45,
                         "crossing": end_pass, "world_samples": [world_samples[n] for n in sorted(keep)], **additional})
    return outcomes


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("short ledge output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    source = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    used = sorted({i for route in ROUTES for i in route[6]})
    ids, bodies = cohort.source_bodies(source, afs, [cohort.CASES[i] for i in used])
    indices = dict(zip(used, zip(ids, bodies, strict=True), strict=True))
    stages = stage_inputs(afs)
    routes = []
    for j, (stage, start, edge, sign, lower, visits, actors, faces) in enumerate(ROUTES):
        grid = b"".join(stages[stage])
        inp = b"".join(indices[i][1] for i in actors)+grid
        text = s.fixture_report(fixture, dol, module, ("--ledge-threshold", str(j)), inp)
        packet = bytearray(grid)
        records = decode(text, j, packet)
        height = start[1]-lower
        flips = sum(r["source_keeps_upper_y"] != r["native_default_keeps_upper_y"] for r in records)
        reply = run([native.resolve(strict=True), "--threshold", str(height)], input=packet, capture_output=True, timeout=20)
        expected = f"Ledge threshold {height}: 2 native endpoint verdicts, {flips} differ from default\n"
        if reply.returncode or reply.stderr or reply.stdout != expected.encode("ascii"):
            raise ValueError("portable threshold mismatch: "+reply.stderr.decode("utf-8", "replace").strip())
        routes.append({"stage_member": stage, "stage_name": STAGES[stage][0].decode("ascii").removesuffix(".pzz"),
                       "start": start, "edge_x": d.bits(edge), "direction_sign": sign, "lower_y": lower,
                       "drop_height": height, "returning_world_visits_per_actor": visits, "neutral_and_analog_only_visits": 4,
                       "primary_geometric_triangles": [i for i, _ in faces], "native_changes_from_default": flips,
                       "source_report_sha256": sha256(text.encode("ascii")).hexdigest(),
                       "actors": [{**indices[i][0], **record} for i, record in zip(actors, records, strict=True)]})
    with output.open("xb") as stream:
        stream.write(s.encode({"kind": "gf-retail-ledge-thresholds", "revision": 1, "prior_receipts": PRIOR,
                               "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
                               "native_default_limit": 45, "routes": routes}, expanded=("routes",)))
    print(f"Short ledges: {2*len(routes)} native endpoint matches, {sum(r['native_changes_from_default'] for r in routes)} differ from default")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
