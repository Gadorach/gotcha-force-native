"""Join exact body descriptors, loaded receiver geometry and Remote area roots."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import re
import struct

from tools.analyze import retail_body_capsules as capsules
from tools.analyze import retail_body_geometry as geometry
from tools.analyze import retail_remote_area_narrow as narrow


s = narrow.s
cascade = narrow.cascade
policy = cascade.policy
REGISTRY = "gg4e08-body-registry.json"
NARROW = "gg4e08-remote-area-narrow.json"
AREA_POLICY = "gg4e08-remote-area-policy.json"
PRIOR = {
    REGISTRY: geometry.REGISTRY_SHA256,
    NARROW: "a53a2dabc63a5a17f359a1d41e6bcf422afd8d8e48cd6c95649c6a22df66148c",
    AREA_POLICY: cascade.PRIOR[AREA_POLICY],
    narrow.CASCADE: narrow.CASCADE_SHA256,
}
BORGS = ("gg4e08:000a", "gg4e08:0107", "gg4e08:0807")
SPEED, SPEED_STEP = "40A00000", "BDCCCCCD"
FLIGHT_VISITS = (1, 2, 3, 4, 5, 6, 6, 11)  # from first B, not relative to X
WITNESSES = {2: (1, 12, "31B85", "01000"), 3: (2, 18, "7FB85", "41800"),
             8: (0, 1, "F7BC7", "E0842"), 19: (None, None, narrow.MASK, "00000")}
ZERO = "00000000"
bits, rounded, f32 = geometry.bits, geometry.rounded, policy.f32


def verify_source(image):
    narrow.verify_source(image)
    capsules.verify_source(image)
    row = image.read(0x80317064 + 3*20, 20, "data")
    if row[8:].hex().upper() != SPEED + SPEED_STEP + "00000014":
        raise ValueError("Remote key-3 flight operands or area key changed")
    if image.read(0x800E0BFC, 8, "text") != bytes.fromhex("EC22082AD03E0044"):
        raise ValueError("Remote speed step/store changed")
    s.link(image, 0x800E0CA0, 0x8020BA9C)
    s.link(image, 0x800E0CB0, 0x8020BA54)


def values(words):
    if any(not re.fullmatch(r"[0-9A-F]{8}", w) for w in words):
        raise ValueError("Remote geometry word encoding")
    floats = tuple(map(f32, words))
    if any(not math.isfinite(x) or abs(x) > 1_000_000 for x in floats):
        raise ValueError("Remote geometry word domain")
    return floats


def descriptor_rows(payload, registry):
    sources = (policy.command.placement.dual.MODELS[0][3], policy.command.placement.REMOTE[3], policy.tau.ROLES)
    stored = {a["borg"]: a for a in registry["models"]}
    out, offset = [], 0
    for seat, (name, roles) in enumerate(zip(BORGS, sources, strict=True)):
        if seat == 2:
            offset = len(payload)-sum(size for _, size, _ in roles)
        for role, size, digest in roles:
            if role == 2:
                bank = payload[offset:offset+size]
                if sha256(bank).hexdigest() != digest or digest != stored[name]["hit_bank_sha256"]:
                    raise ValueError("Remote geometry not using the captured normal body bank")
            offset += size
        queue = capsules.registry.body_queue(bank)
        if [[r.descriptor, r.kind, r.matrix, f"{r.roles:04X}"] for r in queue] != stored[name]["body_descriptor_queue"]:
            raise ValueError("Remote geometry body descriptor queue changed")
        for ordinal in reversed(range(len(queue))):
            shape = queue[ordinal]
            if not shape.roles & 2:
                continue
            if shape.kind not in (0, 2):
                raise ValueError("Remote geometry only verifies spheres and capsules")
            width = 7 if shape.kind == 2 else 4
            start = 32+80*shape.descriptor+12
            operands = [bank[i:i+4].hex().upper() for i in range(start, start+4*width, 4)]
            if values(operands)[-1] <= 0:
                raise ValueError("Remote geometry nonpositive descriptor radius")
            out.append({"registry_ordinal": len(out), "seat": seat, "borg": name, "queue_ordinal": ordinal,
                        "descriptor": shape.descriptor, "kind": shape.kind, "matrix_selector": shape.matrix,
                        "roles": f"{shape.roles:04X}", "local_center_bits": operands[:3],
                        "local_extent_bits": operands[3:6] if width == 7 else None, "local_radius_bits": operands[-1]})
    if [row["seat"] for row in out] != [0]*9+[1]*9+[2]*2:
        raise ValueError("Remote geometry receiver order or count changed")
    return out


class GeometryReport:
    def __init__(self, lines):
        self.lines = lines
        self.pos = 0

    def take(self, tag, prefix, remaining=0):
        expected = [f"remote-geometry-{tag}:", *map(str, prefix)]
        if self.pos >= len(self.lines):
            raise ValueError(f"missing Remote geometry {tag} row")
        row = self.lines[self.pos].split()
        self.pos += 1
        if row[:len(expected)] != expected or len(row) != len(expected)+remaining:
            raise ValueError(f"invalid Remote geometry {tag} row")
        return row[len(expected):]


def transform(matrix, point):
    return tuple(math.fsum([matrix[i+3], *(matrix[i+j]*p for j, p in enumerate(point))])
                 for i in (0, 4, 8))


def point_error(a, b):
    return max(abs(x-y) for x, y in zip(a, b, strict=True))


def read_launch(report, visit, pose, bone, stock):
    words = report.take("launch", (visit, pose, bone, stock), 25)
    local, location, direction = (values(words[i:i+3]) for i in (0, 3, 6))
    matrix, basis = values(words[10:22]), values(words[22:])
    sign = -1 if pose == 12 else 1
    if (words[9] != SPEED or point_error(transform(matrix, local), location) > .0001
            or abs(math.hypot(*direction)-1) > .0001
            or point_error(direction, tuple(sign*x/math.hypot(*basis) for x in basis)) > .0001):
        raise ValueError("Remote geometry launch did not use its current point and signed direction matrices")
    return {"visit": visit, "pose": pose, "point_slot": bone, "direction_slot": 1, "stock_after_debit": stock,
            "local_point_bits": words[:3], "origin_bits": words[3:6], "direction_bits": words[6:9], "speed_bits": words[9]}


def flight_step(position, direction, speed):
    speed = rounded(speed+f32(SPEED_STEP))
    if speed <= 0:
        raise ValueError("Remote geometry flight outside the positive-speed inlet")
    return tuple(rounded(x+rounded(d*speed)) for x, d in zip(position, direction, strict=True)), speed


def check_parent(report, visit, token, launch):
    steps = visit-launch["visit"]
    observed = report.take("parent", (visit, token, 600-steps), 4)
    position, direction, speed = values(launch["origin_bits"]), values(launch["direction_bits"]), f32(SPEED)
    constant = position
    for _ in range(steps):
        position, speed = flight_step(position, direction, speed)
        constant = tuple(rounded(x+rounded(d*f32(SPEED))) for x, d in zip(constant, direction, strict=True))
    if observed != [*map(bits, position), bits(speed)]:
        raise ValueError("Remote geometry parent motion changed or failed binary32 comparison")
    return {"visit": visit, "parent_token": token, "countdown": 600-steps, "position_bits": observed[:3],
            "speed_bits": observed[3], "constant_speed_comparison_bits": list(map(bits, constant))}


def segment_distance(point, ends):
    first, last = ends
    axis = [b-a for a, b in zip(first, last, strict=True)]
    delta = [p-a for p, a in zip(point, first, strict=True)]
    length2 = math.fsum(a*a for a in axis)
    if not length2:
        raise ValueError("Remote geometry uses a degenerate loaded capsule")
    t = max(0., min(1., math.fsum(d*a for d, a in zip(delta, axis, strict=True))/length2))
    return math.hypot(*(d-t*a for d, a in zip(delta, axis, strict=True)))


def read_receiver(report, visit, desc, area_center, area_radius):
    capsule = desc["kind"] == 2
    fields = report.take("body", (visit, desc["registry_ordinal"], desc["seat"], desc["descriptor"], desc["kind"],
                                 desc["matrix_selector"], desc["roles"]), 36 if capsule else 24)
    scale, *coords = values(fields)
    if scale != 1 or coords[:3] != [0., 0., 0.]:
        raise ValueError("Remote geometry has unqualified scale or pair displacement")
    matrix, center, old = coords[3:15], coords[15:18], coords[18:21]
    local = values(desc["local_center_bits"])
    radius, bound = coords[21:23]
    if radius != rounded(f32(desc["local_radius_bits"])*scale) or bound <= 0:
        raise ValueError("Remote geometry core radius or broad field changed")
    errors = [point_error(transform(matrix, local), center)]
    travel = rounded(math.dist(center, old))
    estimate = rounded(travel+radius)
    history = []
    narrow_distance = math.dist(area_center, center)
    if capsule:
        extent = values(desc["local_extent_bits"])
        ends = (coords[23:26], coords[26:29])
        narrow_distance = segment_distance(area_center, ends)
        for end, sign in zip(ends, (-1, 1), strict=True):
            local_end = [rounded(x+sign*u) for x, u in zip(local, extent, strict=True)]
            errors.append(point_error(transform(matrix, local_end), end))
        initial_bound = rounded(rounded(rounded(math.hypot(*extent))*scale)+radius)
        estimate = rounded(travel+initial_bound)
        estimate = rounded(estimate*estimate)
        history = [(fields[24:27], fields[30:33]), (fields[27:30], fields[33:36])]
    ulps = abs(int(bits(estimate), 16)-int(fields[23], 16))
    if max(errors) > .0001 or ulps > 4:
        raise ValueError("Remote geometry disagrees with the descriptor transform or broad update")
    broad = math.dist(center, area_center) <= bound+area_radius
    reach = radius+area_radius
    inside = narrow_distance < reach if capsule else narrow_distance <= reach
    return {"center_bits": fields[16:19], "core_radius_bits": fields[22], "broad_field_bits": fields[23],
            "history": [(fields[16:19], fields[19:22]), *history], "point_error": max(errors),
            "broad_ulps": ulps, "passes_broad": broad, "inside_narrow": broad and inside}


def decode(text, prior, descriptors):
    if not text.isascii() or len(text) > 48_000:
        raise ValueError("Remote geometry report extent")
    original, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith("remote-geometry-") else original).append(line)
    if narrow.decode("\n".join(original), prior[AREA_POLICY], prior[narrow.CASCADE]) != prior[NARROW]["cases"]:
        raise ValueError("Remote geometry changed the joined narrow replay")
    report = GeometryReport(extra)
    launches = [read_launch(report, 1, 12, 4, 7)]
    parents = [check_parent(report, n, 1, launches[0]) for n in range(1, 6)]
    launches.append(read_launch(report, 6, 11, 8, 6))
    first_before_x = check_parent(report, 6, 1, launches[0])
    parents.extend((first_before_x, check_parent(report, 6, 2, launches[1])))
    roots = {3: first_before_x["position_bits"]}
    clocks = {n: r for n, _, r in policy.shape_clock()}
    body_hits, samples, previous, max_error, max_ulps = [], [], None, 0., 0
    for visit, (seat, winner, broad, tight) in WITNESSES.items():
        if visit == 8:
            sibling_at_hit = check_parent(report, 11, 2, launches[1])
            parents.append(sibling_at_hit)
            roots[4] = sibling_at_hit["position_bits"]
        token = 4 if visit == 19 else 3
        start = report.pos
        area = report.take("area", (visit, token), 5)
        center, core, bound = values(area[:3]), area[3], area[4]
        if area[:3] != roots[token] or core != bound or core != clocks[visit-(5 if token == 4 else 0)]:
            raise ValueError("Remote geometry area centre or radii differ from the joined parent and area clock")
        bodies = [read_receiver(report, visit, row, center, f32(core)) for row in descriptors]
        if visit == 3 and not all(a[0] == b[1] for old, new in zip(previous, bodies, strict=True)
                                  for a, b in zip(old["history"], new["history"], strict=True)):
            raise ValueError("Remote geometry adjacent shape history no longer matches")
        previous = bodies
        max_error = max(max_error, *(row["point_error"] for row in bodies))
        max_ulps = max(max_ulps, *(row["broad_ulps"] for row in bodies))
        actual = [f"{sum(1<<i for i, row in enumerate(bodies) if row[key]):05X}"
                  for key in ("passes_broad", "inside_narrow")]
        if actual != [broad, tight]:
            raise ValueError("Remote geometry independent overlap changed")
        samples.append({"visit_from_x": visit, "area_token": token, "centre_bits": area[:3], "radius_bits": core,
                        "geometric_broad_mask": broad, "geometric_narrow_mask": tight,
                        "publication_observations_sha256": sha256("\n".join(extra[start:report.pos]).encode("ascii")).hexdigest()})
        if winner is not None:
            report.take("writer", (visit, seat, winner))
            if not bodies[winner]["inside_narrow"] or descriptors[winner]["seat"] != seat:
                raise ValueError("Remote geometry HP descriptor did not overlap")
            body_hits.append({"visit_from_x": visit, "seat": seat, "registry_ordinal": winner,
                              "descriptor": descriptors[winner]["descriptor"], "matrix_selector": descriptors[winner]["matrix_selector"],
                              "requested_hp": policy.HITS[visit][2], "receiver_center_bits": bodies[winner]["center_bits"],
                              "receiver_core_radius_bits": bodies[winner]["core_radius_bits"]})
    if report.pos != len(extra) or tuple(r["visit"] for r in parents) != FLIGHT_VISITS:
        raise ValueError("extra Remote geometry rows or changed parent schedule")
    return {"launches": launches, "parent_samples": parents, "area_samples": samples, "body_hits": body_hits,
            "max_point_coordinate_error": f"{max_error:.9f}", "max_broad_field_error_ulps": max_ulps}


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote geometry output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = policy.qualify_payload(image, afs)
    descriptors = descriptor_rows(payload, prior[REGISTRY])
    report = s.fixture_report(fixture, dol, module, ("--world-remote-area-geometry",), payload)
    result = decode(report, prior, descriptors)
    raw = s.encode({
        "kind": "gf-retail-remote-area-geometry", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "receiver_descriptors_in_registry_order": descriptors, "speed_step_bits": SPEED_STEP,
        "notes": [
            "Unedited geometry after ordinary publication at four loaded pair inlets. Core radii, broad fields and bone-transformed centres and capsule endpoints are checked separately. Visit 3 retains visit 2's published histories.",
            "The geometric masks omit the relationship, earlier hits and other admission gates. Exact receiving descriptors for the three HP writes are joined to the original amount entry and to the prior retained writer trace.",
            "Launch visits are relative to first B; area visits are relative to first X, after six B-prelude visits. Both paid parents undergo five positive-speed steps, with binary32 subtraction before displacement and unchanged signed direction.",
            "No existing native flight or hit policy, extracted package, key-19 loaded geometry, real-stage trajectory or pose timing is qualified by these observations.",
        ],
        **result,
    }, expanded=("receiver_descriptors_in_registry_order", "parent_samples", "area_samples"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "receiver_publications": 4*len(descriptors), "parent_samples": len(result["parent_samples"])}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
