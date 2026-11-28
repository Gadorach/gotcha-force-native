"""Isolate heading and idle-sample differences at Remote's two paid B launches."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_area_geometry as geometry
from tools.analyze import retail_remote_receiver_binding as receivers


s = geometry.s
BINDING = "gg4e08-remote-receiver-binding.json"
PRIOR = {**receivers.PRIOR, BINDING: "279b3bad9ec563753f5528ab36779938e3c61c071914baf957ca3ec74f5af355"}
SOURCE_ARMS = ("current", "quarter-turned-matrices", "previous-publication", "late-actor-yaw-only")
NATIVE_ARMS = ("installed-marker", "heading-only", "one-visit-earlier", "heading-and-one-visit-earlier",
               "supplied-source-cursor", "heading-and-supplied-source-cursor",
               "supplied-cursor-end-excluding", "heading-and-supplied-cursor-end-excluding")
ROOT = ("43E10000", "00000000", "43960000")
values, f32 = geometry.values, geometry.f32


def split(text, prefix, limit):
    if not text.isascii() or len(text) > limit:
        raise ValueError("Remote launch combined report extent")
    old, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith(prefix) else old).append(line)
    return "\n".join(old), receivers.Report("\n".join(extra), 12_000)


def pair(words):
    return values(words[:3]), values(words[3:])


def turn(vector, sign):
    # sign=1: +90 degrees about world +Y; sign=-1: -90 degrees.
    return sign*vector[2], vector[1], -sign*vector[0]


def turn_point(point, pivot, sign):
    delta = turn(tuple(a-b for a, b in zip(point, pivot, strict=True)), sign)
    return tuple(a+b for a, b in zip(pivot, delta, strict=True))


def require_near(a, b, message, margin=.0001):
    if math.dist(a, b) > margin:
        raise ValueError(message)


def source_arms(probe, launch, old_cursor, cursor):
    visit = launch["visit"]
    current, axis, previous, previous_axis = [
        values(words) for words in read_matrices(probe, visit, old_cursor, cursor)
    ]
    pivot = values(ROOT)
    local = values(launch["local_point_bits"])
    base_point = geometry.transform(current, local)
    previous_point = geometry.transform(previous, local)
    sign = -1 if launch["pose"] == 12 else 1
    points = (base_point, turn_point(base_point, pivot, -1), previous_point, base_point)
    source_direction = values(launch["direction_bits"])
    results = []
    for arm, name in enumerate(SOURCE_ARMS):
        fields = probe.take("source-launch-sample", (visit, arm), 6)
        point, direction = pair(fields)
        require_near(point, points[arm], "source launch no longer samples the specified point matrix")
        basis = previous_axis if arm == 2 else axis
        along = (basis[0], basis[4], basis[8])
        expected = tuple(sign*x/math.hypot(*along) for x in along)
        require_near(direction, turn(expected, -1) if arm == 1 else expected,
                     "source launch no longer uses the specified direction basis")
        if arm in (0, 3) and fields != launch["origin_bits"]+launch["direction_bits"]:
            raise ValueError("source baseline or late-scalar isolation changed")
        if arm == 2 and (fields[:3] == launch["origin_bits"] or direction != source_direction):
            raise ValueError("source previous publication no longer distinguishes point from direction")
        results.append({"case": name, "point_bits": fields[:3], "direction_bits": fields[3:],
                        "origin_delta_from_original": f"{math.dist(point, values(launch['origin_bits'])):.6f}"})
    return results


def read_matrices(probe, visit, old_cursor, cursor):
    data = probe.take("source-launch-basis", (visit, "0000", "0000", geometry.bits(old_cursor), geometry.bits(cursor),
                                              *ROOT, "00000000", "00000000", "3F800000"), 48)
    return [data[i:i+12] for i in range(0, 48, 12)]


def decode_source(text, prior, descriptors):
    ordinary, probe = split(text, "source-launch-", 64_000)
    joined = geometry.decode(ordinary, prior, descriptors)
    old = prior[receivers.GEOMETRY]
    if any(value != old[key] for key, value in joined.items()):
        raise ValueError("Remote launch basis changed the retained loaded geometry")
    sample = []
    for launch, cursor in zip(old["launches"], (127, 132), strict=True):
        sample.append({
            "press_visit": launch["visit"], "actor_yaw_word": "0000", "actor_base_forward": [0, 0, 1],
            "previous_pose_cursor": cursor-1, "paid_pose_cursor": cursor,
            "arms": source_arms(probe, launch, cursor-1, cursor),
        })
    probe.done()
    return sample


def decode_native(text, prior, source):
    ordinary, probe = split(text, "native-launch-", 24_000)
    old = prior[BINDING]
    joined = receivers.decode_native(ordinary, old["rigs"], prior[receivers.GEOMETRY]["launches"])
    if joined != old["native_installed_launch_comparison"]:
        raise ValueError("Remote launch basis changed the installed paid markers")
    samples = []
    for native, src in zip(joined, source, strict=True):
        tick, cursor = native["native_marker_visit"], src["paid_pose_cursor"]
        fields = probe.take("native-launch-owner", (tick,), 6)
        length = int(fields[0]) if fields[0].isascii() and fields[0].isdigit() and len(fields[0]) <= 3 else 0
        if length < 2 or fields[1:] != ["BF800000", "00000000", *ROOT]:
            raise ValueError("Remote native owner lost the unchanged -X heading and neutral base")
        pivot = values(ROOT)
        point_source, direction_source = pair(src["arms"][0]["point_bits"]+src["arms"][0]["direction_bits"])
        observed = []
        clocks = (tick, tick, tick-1, tick-1, cursor, cursor, cursor, cursor)
        for arm, (label, clock) in enumerate(zip(NATIVE_ARMS, clocks, strict=True)):
            frame = clock % (length if arm < 6 else length-1)
            fields = probe.take("native-launch-sample", (tick, arm, clock, frame), 6)
            point, direction = pair(fields)
            if arm == 0 and fields != native["native_origin_bits"]+native["native_direction_bits"]:
                raise ValueError("independent native mixer did not reproduce the live authorized marker")
            if arm & 1:
                same_clock = observed[-1]
                old_point, old_direction = pair(same_clock["point_bits"]+same_clock["direction_bits"])
                require_near(point, turn_point(old_point, pivot, 1), "native heading control changed more than the body basis", .001)
                require_near(direction, turn(old_direction, 1), "native heading control lost the local direction lane", .001)
                require_near(direction, direction_source, "native heading does not account for the scoped cardinal-axis gap", .00001)
            observed.append({"case": label, "cursor_argument": clock, "installed_frame": frame,
                             "point_bits": fields[:3], "direction_bits": fields[3:],
                             "origin_distance_to_source": f"{math.dist(point, point_source):.6f}",
                             "direction_distance_to_source": f"{math.dist(direction, direction_source):.9f}"})
        if observed[0]["point_bits"] == observed[2]["point_bits"] or observed[0]["direction_bits"] != observed[2]["direction_bits"]:
            raise ValueError("one earlier native sample no longer distinguishes the point from the direction")
        samples.append({"press_visit": native["press_visit"], "marker_visit": tick,
                        "idle_sample_count": length, "body_heading": [-1, 0], "arms": observed})
    probe.done()
    return samples


def export(dol, afs, fixture, module, native, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote launch basis output already exists")
    dol, module, native, packages, art = (Path(p).resolve(strict=True) for p in (dol, module, native, packages, art))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    geometry.verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    installed = receivers.read_packages(packages)
    if receivers.normal_rigs(payload, installed) != prior[BINDING]["rigs"]:
        raise ValueError("Remote launch basis requires the prior exact installed inputs")
    original = s.fixture_report(fixture, dol, module, ("--world-remote-launch-basis",), payload)
    source = decode_source(original, prior, descriptors)
    cursors = " ".join(str(case["paid_pose_cursor"]) for case in source)
    result = run([native, "--installed-launch-basis", packages, art], input=cursors, capture_output=True, text=True, timeout=45)
    if result.returncode or result.stderr or receivers.read_packages(packages) != installed:
        raise ValueError("installed launch basis observation refused or changed an input: " + result.stderr.strip())
    native_cases = decode_native(result.stdout, prior, source)
    raw = s.encode({
        "kind": "gf-retail-remote-launch-basis", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "original_paid_initializer": source, "installed_paid_markers": native_cases,
        "notes": [
            "Both source inlets come from real paid B edges in the retained loaded Remote scene. Forks edit only sampled matrices or the already-published actor yaw scalar and stop before RNG, movement or contact.",
            "The installed baseline uses the actual authorized marker; the fixed neutral mixer independently reproduces it. Heading controls rotate the same local sample, and cursor controls reuse the installed clip and modulo without touching gameplay.",
            "The installed source-cursor substitution is numeric, not proof that the source and installed motion clocks or clip phases are equivalent. Only this neutral layout is compared; no runtime defaults, corrected release, receiver sampling or terminal area are bound.",
            "Excluding the end sample in one diagnostic modulo never changes the installed playback policy. A close point after this substitution is not evidence of a universal source loop rule.",
        ],
    }, expanded=("original_paid_initializer", "installed_paid_markers"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "original_samples": sum(len(c["arms"]) for c in source),
            "native_samples": sum(len(c["arms"]) for c in native_cases)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "packages", "art", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.packages, args.art, args.output),
                     sort_keys=True))
