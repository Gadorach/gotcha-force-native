"""Match FE60's bound opponent projection and join it to the original orbit."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import struct
from subprocess import run

from tools.analyze import retail_live_battle_camera_orbit as orbit

s, d, live = orbit.s, orbit.d, orbit.live
PRIOR = {**orbit.PRIOR, "gg4e08-live-battle-camera-orbit.json": "44e1b813d637ddfe5d52e55a19cc89d53335956b00f6268f6ef0ccac64c46e51"}
TEXT = (
    (0x8004503C, 164, "1daa225392507ec5c860bbd4297665d070610579b7dea9f666c767d6746d6713"),
    (0x800450E0, 140, "394501f21f77c3709e79b59192ad863b739c05f318ce8c71ee472a6033d2c344"),
    (0x8020B078, 248, "619aff730415a57f4337d133f8eb8710461266610bfe500ab12dfa9660c5d20c"),
    (0x8020B7A8, 84, "0e86b49668bd9172bfd1256aa2842a4326032efab48cb6b8df58523a63992e78"),
)
PLANE = "BE4CCCCD"
LIMITS = (.00002, .008, .006)


def decode(text, previous, packet):
    if not text.isascii() or len(text) > 660_000:
        raise ValueError("live pivot report extent")
    fields = live.glide.shared.fields
    lines = iter(text.splitlines())
    opening = next(lines, "")
    fields(opening, "camera-open", "sddddd")
    orbit_report = [opening]
    cases = []
    for arm, name in enumerate(("idle", "fly-exhaustion")):
        bands = [set(), set()]
        signs = [[0, 0, 0], [0, 0, 0]]
        samples = []
        for n in range(1, live.WINDOW+1):
            row = next(lines, "")
            a, tick, _, _, _ = fields(row, "camera-visit", "ddddd")
            if (a, tick) != (arm, n):
                raise ValueError("camera pivot escaped the scheduled source visits")
            orbit_report.append(row)
            for seat in (0, 1):
                height, routed = next(lines, ""), next(lines, "")
                h = fields(height, "camera-height", "d"*5+"h"*16)
                o = fields(routed, "camera-orbit", "d"+"h"*17)
                orbit_report.extend((height, routed))
                i, flags, roll, *w = fields(next(lines, ""), "camera-pivot", "dhd"+"h"*22)
                if (i, flags, roll) != (seat, o[1], 0) or h[:5] != (seat, 4, 1, 0, 0) or o[0] != seat:
                    raise ValueError("camera pivot lost its original unrolled bound-opponent owner")
                upper, lower = map(d.scalar, w[15:17])
                if (not lower <= upper or not 0 < d.scalar(o[11]) <= 1000
                        or w[17:19] != [d.bits(-2*d.scalar(o[11])), PLANE] or d.scalar(w[21]) != 0.
                        or not all(abs(d.scalar(q)) < 8000 for q in w)):
                    raise ValueError(f"camera pivot band, plane or depth changed: {previous['borg']}/{arm}/{n}/{seat}")
                air = bool(int(flags, 16)&0x40)
                bands[seat].add((air, lower, upper))
                correction = d.scalar(w[20])
                signs[seat][int(correction > 0)-int(correction < 0)+1] += 1
                packet.append((*w, flags, o[11], *o[2:5], *o[8:11], *o[5:8], *o[12:18]))
                if n in (1, 50, 125, 126, 160, live.WINDOW):
                    samples.append({"visit": n, "seat": seat, "airborne_band": air,
                                    "opponent_point": w[12:15], "band": (lower, upper), "unprojection_depth": w[17],
                                    "camera_space_correction": w[19:22], "world_pivot": o[5:8], "pre_angle_eye": o[15:18]})
        cases.append({"case": name, "bands_by_seat": [sorted(b) for b in bands],
                      "vertical_corrections_negative_zero_positive_by_seat": signs, "samples": samples})
    old_hash = sha256(("\n".join(orbit_report)+"\n").encode("ascii")).hexdigest()
    if next(lines, None) is not None or old_hash != previous["source_report_sha256"]:
        raise ValueError("adding pivot observations changed the earlier original orbit report")
    return {"borg": previous["borg"], "orbit_report_sha256": old_hash, "cases": cases,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live camera pivot output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    live.glide.verify_source(image, prior)
    live.camera.verify_text(image)
    live.common.art.verify_source(image)
    s.verify_text(image, (*live.TEXT, *orbit.TEXT, *TEXT))
    for pc, entry in ((0x8000D144, 0x8000FE60), (0x8000FF20, 0x8004503C), (0x8000FF90, 0x800450E0),
                      (0x80045140, 0x8020B078), (0x80045150, 0x8020B7A8)):
        s.link(image, pc, entry)
    if (image.read(0x80436B18, 4, "data").hex() != "40000000" or
            image.read(0x80436B6C, 4, "data").hex().upper() != PLANE):
        raise ValueError("camera pivot plane or distance multiplier changed")
    packet, records = [], []
    for (i, data), previous in zip(live.source_payloads(afs), prior["gg4e08-live-battle-camera-orbit.json"]["pilots"], strict=True):
        report = s.fixture_report(fixture, dol, module, ("--type2-fly-camera-pivot", f"{i:02}"), data)
        records.append(decode(report, previous, packet))
    result = run([native.resolve(strict=True), "--source-pivot"],
                 input="".join(" ".join(row)+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    match = re.fullmatch(r"live camera: 1440 original pivots and joined orbits PASS max-errors=([0-9A-F]{8})/([0-9A-F]{8})/([0-9A-F]{8})\n",
                         result.stdout)
    if result.returncode or result.stderr or not match or any(not 0 <= d.scalar(v) <= limit
                                                              for v, limit in zip(match.groups(), LIMITS, strict=True)):
        raise ValueError("portable pivot disagreed with its original projection or joined orbit: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-battle-camera-pivot", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
            "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "stage": "st42", "view_mode": 4,
            "projection_plane_bits": PLANE, "observed_camera_updates": len(packet),
            "maximum_component_errors": dict(zip(("camera_space_correction", "world_pivot", "joined_pre_angle_orbit"),
                                                 map(d.scalar, match.groups()), strict=True)),
            "scope": "ordinary unrolled bound-opponent pivot and low-radius pre-angle orbit; not the final camera or manual lock",
            "peer": "gg4e08:000a", "pilots": records,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
