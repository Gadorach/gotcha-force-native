"""Join key-20 accepted contact origins and angle offsets to the launch seed."""
import argparse
import json
import math
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_remote_post_hit as post

s, geometry, receivers = post.s, post.geometry, post.receivers
bits, f32, rounded, values = post.bits, post.f32, post.rounded, post.values
POST = "gg4e08-remote-post-hit.json"
DAMAGE = "gg4e08-remote-area-damage.json"
PRIOR = {**post.PRIOR, POST: "506d3ee1b7d562675bc177dc61e3ec7e4b7b1e468edf98865b42a1f9c2aa7cd8",
         DAMAGE: "699b9cac52ceac05664be6f8170b33a1260491f3a17a5685d8de4ba31e3f0960"}
TEXT = (
    (0x800300BC, 652, "2c64eae85e2f68d6781125747ab25ab24d96f9c16c1e93df52b92b38fe2380a5"),
    (0x800452A0, 68, "cda6ef97281052cb1f03422007ce4b07056ec9232342bd6e0c2fd6c07fdd38b8"),
    (0x80045204, 52, "cd6a74d4ec3ade0be57d6c57a0a2e558dee77ab24ebd545f89543a74d162a1a5"),
    (0x80045238, 52, "c882d317771586afa562e3243e557411e54441b86fdcd9966e2b39af9b7d120f"),
)
RADIANS_TO_ANGLE, ANGLE_TO_RADIANS, FALLBACK_LIMIT = "4622F983", "38C90FDB", "3C23D70A"


def verify_source(image):
    post.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x8002F064, 0x800300BC), (0x8003016C, 0x8020BA78), (0x800301C4, 0x8020BA78),
                         (0x80030298, 0x800452A0), (0x800302A8, 0x800452A0), (0x800452B4, 0x8023CB78)):
        s.link(image, site, target)
    for addr, word in ((0x8043707C, RADIANS_TO_ANGLE), (0x80437078, ANGLE_TO_RADIANS),
                       (0x80436FC0, FALLBACK_LIMIT)):
        if image.read(addr, 4, "data").hex().upper() != word:
            raise ValueError("area angle scalar changed")
    for addr in (0x802C49D0, 0x802C49E8):
        row = image.read(addr, 24, "data")
        if (row[0x0E], row[0x14], row[0x15]) != (1, 0, 32):
            raise ValueError("area direction mode or signed offsets changed")


def angle_word(v):
    return f"{v&0xFFFF:04X}"


def signed(word):
    if not re.fullmatch(r"[0-9A-F]{4}", word):
        raise ValueError("expected angle halfword")
    v = int(word, 16)
    return v if v < 32768 else v-65536


def binary_angle(y, x):
    # The signed 16-bit quantized store truncates before the offset
    # subtraction; the latter is an ordinary low-halfword write.
    scaled = rounded(rounded(math.atan2(y, x))*f32(RADIANS_TO_ANGLE))
    return min(32767, max(-32768, math.trunc(scaled)))


def direction(source, receiver):
    x, y, z = (rounded(b-a) for a, b in zip(source, receiver, strict=True))
    xx, yy, zz = (rounded(v*v) for v in (x, y, z))
    if rounded(zz+rounded(xx+yy)) < f32(FALLBACK_LIMIT):
        x, y, z, xx, zz = 0., 0., -1., 0., 1.
    return x, z, y, rounded(xx+zz)


def project(root, yaw, elevation, magnitude=40):
    # This approximation uses host trig on quantized radians, not
    # source-provided axis or velocity values.
    planar = rounded(magnitude*rounded(math.cos(elevation)))
    vertical = rounded(magnitude*rounded(math.sin(elevation)))
    return list(map(bits, (root[0]+rounded(planar*rounded(math.sin(yaw))),
                           root[1]+vertical, root[2]+rounded(planar*rounded(math.cos(yaw))))))


def decode(text, prior, descriptors, *, probe_rows=None):
    if not text.isascii() or len(text) > 220_000:
        raise ValueError("area reaction report extent")
    retained, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith("remote-reaction-") else retained).append(line)
    baseline = post.decode("\n".join(retained), prior, descriptors)
    if json.loads(json.dumps(baseline)) != prior[POST]["cases"]:
        raise ValueError("area reaction trace changed the earlier post-hit receipt")
    report = receivers.Report("\n".join(extra), 12_000)
    samples = []
    original_geometry = {r["visit_from_x"]: r for r in prior[receivers.GEOMETRY]["area_samples"]}
    source_writers = {r["visit_from_x"]: r for r in prior[DAMAGE]["cases"] if r["receiver"] == "fighter"}
    for retained in prior[POST]["cases"]:
        visit, seat = retained["hit_visit"], retained["seat"]
        writer = source_writers[visit]
        fields = report.take("remote-reaction-inlet", (visit, seat, writer["receiver_registry_ordinal"],
                                                      writer["write"]["hp_before"]), 16)
        if fields[0] != "3":
            raise ValueError("area reaction did not follow the accepted token before the HP writer")
        roots = [fields[i:i+3] for i in range(1, 16, 3)]
        area, body, attack_pair, receive_pair, owner = map(values, roots)
        if (roots[0] != original_geometry[visit]["centre_bits"] or area == owner or
                (owner == body) != (seat == 1)):
            raise ValueError("contact source object and linked credit owner were not distinguished")
        arms = []
        for arm in range(7 if seat == 1 else 8):
            source, target = area, body
            offsets = 0, 32
            if arm == 3:
                target = [body[0], 64., body[2]]
            elif arm == 4:
                offsets = -1, -32
            elif arm == 5:
                target = area
            elif arm == 6:
                source, target = attack_pair, receive_pair
            expected = direction(source, target)
            args = report.take("remote-reaction-arm", (visit, arm), 6)
            if list(map(bits, expected)) != args[:4]:
                raise ValueError(f"area reaction angle operands changed at {visit}/{arm}")
            yaw, pitch = binary_angle(*expected[:2]), -binary_angle(*expected[2:])
            quantized = [angle_word(yaw-offsets[0]*256), angle_word(pitch-offsets[1]*256)]
            if quantized != args[4:]:
                raise ValueError(f"area reaction angle words changed at {visit}/{arm}: {args[4:]} != {quantized}")
            arms.append({"atan_inputs_bits": args[:4], "yaw_pitch_bits": quantized})
            if probe_rows is not None:
                row = [*map(bits, source), *map(bits, target), *(f"{n&255:08X}" for n in offsets),
                       *("0000"+w for w in args[4:])]
                if arm == 0:
                    row.extend(retained["first_air_root_bits"])
                probe_rows.append(" ".join(row))
        if arms[0]["yaw_pitch_bits"] != [retained["reaction_yaw_bits"], retained["reaction_pitch_bits"]]:
            raise ValueError("accepted contact angles did not join to the lower-state seed")
        yaw, pitch = map(signed, arms[0]["yaw_pitch_bits"])
        angle_unit = f32(ANGLE_TO_RADIANS)
        projected = project(body, rounded(yaw*angle_unit), rounded(-pitch*angle_unit))
        original = values(retained["first_air_root_bits"])
        outward = project(body, math.atan2(body[0]-area[0], body[2]-area[2]), math.pi/4)
        residual = math.dist(values(projected), original)
        if residual > .00007:
            raise ValueError("projecting the selected angles no longer approximates the first airborne root")
        samples.append({
            "visit_from_x": visit, "seat": seat, "receiver_registry_ordinal": writer["receiver_registry_ordinal"],
            "area_root_bits": roots[0], "receiver_root_bits": roots[1], "attack_pair_centre_bits": roots[2],
            "receiver_pair_centre_bits": roots[3], "credit_owner_root_bits": roots[4], "arms": arms,
            "first_air_root_bits": retained["first_air_root_bits"], "quantized_projection_root_bits": projected,
            "quantized_projection_error": f"{residual:.9f}",
            "fixed_45_outward_error": f"{math.dist(values(outward), original):.9f}",
        })
    report.done()
    return samples


def check_angle_probe(executable, rows):
    result = run([executable.resolve(strict=True), "--source-contact-angles"], input="\n".join(rows)+"\n",
                 capture_output=True, text=True, timeout=20)
    if (result.returncode or result.stderr or
            result.stdout != "Airborne reaction: 23 exact contact angles and 3 exact first roots PASS\n"):
        raise ValueError("portable contact angle probe refused or failed: "+result.stderr.strip())


def export(dol, afs, fixture, module, output, *, angle_probe=None):
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote area reaction output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-area-reaction",), payload)
    probe_rows = [] if angle_probe is not None else None
    samples = decode(trace, prior, descriptors, probe_rows=probe_rows)
    if angle_probe is not None:
        check_angle_probe(angle_probe, probe_rows)
    blob = s.encode({
        "kind": "gf-retail-remote-area-reaction", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "attack_row": "802C49E8",
        "direction_mode": 1, "yaw_pitch_offsets": [0, 32],
        "arm_order": ["unedited", "receiver-pair-centre-y", "body-yaw", "receiver-origin-y",
                      "signed-offsets", "coincident-origins", "mode-3-pair-centres", "credit-owner-origin-y"],
        "cases": samples,
    }, expanded=("cases",))
    with output.open("xb") as stream:
        stream.write(blob)
    print(f"{len(samples)} accepted contacts, {sum(len(row['arms'])-1 for row in samples)} discarded controls")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--angle-probe", type=Path)
    export(**vars(parser.parse_args()))
