"""Join the stored receiver envelope to the loaded key-20 broad consumer."""
import argparse
from hashlib import sha256
import math
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_area_geometry as geometry
from tools.analyze import retail_remote_receiver_binding as receivers

s = geometry.s
GEOMETRY = "gg4e08-remote-area-geometry.json"
PRIOR = {**geometry.PRIOR, GEOMETRY: "d9cf3ce1f4c374ed962aa6143d4ad4b9b22fcb5c49dd6590aa0c12f9722470f5"}
ZERO, THRESHOLD = "00000000", "3DCCCCCD"
ARMS = ("published", "settled", "linearized-capsule", "settled-linearized-capsule")
BOUNDARIES = (
    ("40400000", "40800000", "40E00000", 1),
    ("40400000", "40800000", "40E00001", 0),
    (THRESHOLD, "40800000", ZERO, 0),
    ("3DCCCCCE", "40800000", ZERO, 1),
    ("40400000", THRESHOLD, ZERO, 0),
    ("40400000", "3DCCCCCE", ZERO, 1),
)


def verify_source(image):
    geometry.verify_source(image)
    s.verify_text(image, ((0x80039F6C, 240, "ea15e86d0428a669821b13e9d6131da6e5c4947d84970604cea6527186912e23"),))
    s.link(image, 0x80039FC4, 0x8020BC88)
    if image.read(0x80437004, 4, "data").hex().upper() != THRESHOLD:
        raise ValueError("receiver broad threshold changed")


def broad_test(a, b, ar, br):
    f32, rounded = geometry.f32, geometry.rounded
    if not (ar > f32(THRESHOLD) and br > f32(THRESHOLD)):
        return False
    delta = [rounded(x-y) for x, y in zip(a, b, strict=True)]
    xx, yy, zz = (rounded(d*d) for d in delta)
    distance = rounded(math.sqrt(rounded(rounded(xx+yy)+zz)))
    return distance <= rounded(ar+br)


def decode(text, prior, descriptors, *, probe_rows=None):
    if not text.isascii() or len(text) > 64_000:
        raise ValueError("receiver broad history report extent")
    base, observations = [], []
    for line in text.splitlines():
        (observations if line.startswith("remote-broad-") else base).append(line)
    source = prior[GEOMETRY]
    joined = geometry.decode("\n".join(base), prior, descriptors)
    if any(value != source[key] for key, value in joined.items()):
        raise ValueError("receiver broad history changed the retained geometry")
    report = receivers.Report("\n".join(observations), 16_000)
    poses = {(int(parts[1]), int(parts[2])): parts[8:]
             for line in base if line.startswith("remote-geometry-body:")
             for parts in [line.split()]}
    bodies = [180, 220, 60]
    history = [0, 0, 0]
    hits = {c["visit_from_x"]: c for c in source["body_hits"]}
    cases = []
    bits, f32, rounded, values = geometry.bits, geometry.f32, geometry.rounded, geometry.values
    for area in source["area_samples"]:
        visit, token = area["visit_from_x"], area["area_token"]
        ar = f32(area["radius_bits"])
        masks, eligible, motion, max_ulp = [0]*len(ARMS), 0, 0, 0
        first = report.pos
        for i, desc in enumerate(descriptors):
            capsule = desc["kind"] == 2
            row = report.take("remote-broad-shape", (visit, i, desc["kind"]), 16)
            flags, core, fields, current, old = row[:5], row[5], row[6:10], row[10:13], row[13:]
            if set(flags)-{"0", "1"}:
                raise ValueError("invalid broad boolean")
            reference = poses[visit, i]
            if [*current, *old, core, fields[0]] != reference[16:24]:
                raise ValueError("receiver broad history did not join the original shape fields")
            c, p = values(current), values(old)
            if flags[0] == "1":
                eligible |= 1 << i
            if fields[0] != fields[1]:
                if c == p or f32(fields[0]) < f32(fields[1]):
                    raise ValueError("settling the publisher should remove only current-centre travel")
                motion |= 1 << i
            core_radius = f32(core)
            bound = core_radius
            if capsule:
                bound = rounded(bound+rounded(math.hypot(*values(desc["local_extent_bits"]))))
                bound = rounded(bound*bound)
            ulp = abs(int(fields[1], 16)-int(bits(bound), 16))
            linearized = [bits(math.sqrt(f32(field))) if capsule else field for field in fields[:2]]
            if ulp > 4 or linearized != fields[2:] or (not capsule and core != fields[1]):
                raise ValueError("settled or linearized broad operand changed")
            max_ulp = max(max_ulp, ulp)
            for arm, (field, flag) in enumerate(zip(fields, flags[1:], strict=True)):
                hit = broad_test(values(area["centre_bits"]), c, ar, f32(field))
                if hit != bool(int(flag)):
                    raise ValueError(f"broad field consumer changed at {visit}/{i}/{arm}")
                masks[arm] |= int(hit) << i
                if probe_rows is not None:
                    probe_rows.append([*area["centre_bits"], area["radius_bits"], *current, field, flag])
        if f"{masks[0]:05X}" != area["geometric_broad_mask"]:
            raise ValueError("actual broad leaf did not reproduce the earlier diagnostic mask")
        if visit in hits:
            seat = hits[visit]["seat"]
            bodies[seat] -= hits[visit]["requested_hp"]
            history[seat] = token
        attempts = []
        for arm in range(len(ARMS)):
            report.take("remote-broad-pair", (visit, arm, int(visit in hits), *bodies, *history))
            if visit == 19:
                expected = f"{masks[arm]&eligible:05X}"
                report.take("remote-broad-capsule-visit", (visit, arm, expected))
                attempts.append(expected)
        cases.append({
            "visit_from_x": visit, "area_token": token, "radius_bits": area["radius_bits"],
            "relation_eligible_mask": f"{eligible:05X}", "travel_changed_field_mask": f"{motion:05X}",
            "broad_masks": [f"{m:05X}" for m in masks], "hp_after_each_pair_replay": bodies.copy(),
            "receiver_tokens_after_each_pair_replay": history.copy(), "hp_writes_in_each_pair_replay": int(visit in hits),
            "downstream_capsule_masks": attempts, "settled_reference_max_ulp_error": max_ulp,
            "broad_observations_sha256": sha256("\n".join(report.rows[first:report.pos]).encode("ascii")).hexdigest(),
        })
    for ar, br, x, hit in BOUNDARIES:
        report.take("remote-broad-boundary", (ar, br, x, hit))
        if broad_test((0., 0., 0.), (f32(x), 0., 0.), f32(ar), f32(br)) != bool(hit):
            raise ValueError("broad threshold or inclusive distance boundary changed")
        if probe_rows is not None:
            probe_rows.append([ZERO, ZERO, ZERO, ar, x, ZERO, ZERO, br, str(hit)])
    report.done()
    return cases


def compare_portable(executable, rows):
    proc = run([executable.resolve(strict=True), "--source-broad"], input="".join(" ".join(r)+"\n" for r in rows),
               capture_output=True, text=True, timeout=20)
    if proc.returncode or proc.stderr or proc.stdout != "Broadphase: 326 original verdicts matched\n":
        raise ValueError("portable broad consumer refused: "+proc.stderr.strip())


def export(dol, afs, fixture, module, output, *, broad_probe=None):
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote broad history output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-broad-history",), payload)
    probe_rows = [] if broad_probe is not None else None
    cases = decode(trace, prior, descriptors, probe_rows=probe_rows)
    if broad_probe is not None:
        compare_portable(broad_probe, probe_rows)
    blob = s.encode({
        "kind": "gf-retail-remote-broad-history", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "field": "7C", "published_centre": "64", "previous_centre": "70",
        "broad_consumer": "80039F6C", "broad_radius_threshold_bits": THRESHOLD, "arm_order": ARMS,
        "axis_boundaries": BOUNDARIES, "cases": cases,
    }, expanded=("cases",))
    with output.open("xb") as stream:
        stream.write(blob)
    print("80 receiver publications, 320 loaded broad verdicts and 6 boundary verdicts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(arg, type=Path)
    parser.add_argument("--broad-probe", type=Path)
    export(**vars(parser.parse_args()))
