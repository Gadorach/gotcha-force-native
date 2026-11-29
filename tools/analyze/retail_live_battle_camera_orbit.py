"""Match the low-radius original mode-4 orbit before angle handling."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
import struct
from subprocess import run

from tools.analyze import retail_live_battle_camera as live

s, d = live.s, live.d
PRIOR = {**live.PRIOR, "gg4e08-live-battle-camera-height.json": "46ffc85affc468a031b7cf87ca944b9c738f53b35d905bb871efdc00a62d1fed"}
TEXT = (
    (0x8000D11C, 508, "50779f260b46dbaae6a9abd280b6af2ab753c60e10c128551983ba0758fdcd83"),
    (0x8000FE60, 412, "1c5c3b58af995651092746116840d6ddcc182ca14e0f55d22298fc507ad5b7a7"),
    (0x800101C8, 844, "6b31792975c21d8c783a12814e0e68f17b796ca18686af875e75841a61248c82"),
    (0x8020BA78, 36, "5997a5a32c7df8eb2a03901039345f35a84f00b017545800218ef21bdbfaf81a"),
    (0x8020BAB8, 68, "0bedb847db29f7910fad9eb0124a664fee124a375a096925888092f01a159310"),
    (0x8020BB14, 68, "492e3d053ee6336c226ad94d8947492f358b1941ca2292029efea8a6d4d382bb"),
    (0x8020BA9C, 28, "e0fbf8bbb6f184d7b21d322b68975adca6dc652510963c83c95b9ceb63e0671d"),
    (0x8020BA54, 36, "c7b35d4075874e063982faa1d7d086e5d5ec4d70aed2b56c619b5e440e18e1ab"),
)
CONSTANTS = (0x3F2AACDA, 0x3EAAA64C, 0x3D23D70A, 0x453B8000, 0x447A0000, 0x3E800000, 0xB8DC3373)


def decode(text, previous, packet):
    if not text.isascii() or len(text) > 400_000:
        raise ValueError("live orbit report extent")
    lines = iter(text.splitlines())
    fields = live.glide.shared.fields
    opening = next(lines, "")
    fields(opening, "camera-open", "sddddd")
    height_report = [opening]
    cases = []
    for arm, name in enumerate(("idle", "fly-exhaustion")):
        ranges = [[float("inf"), 0.], [float("inf"), 0.]]
        changed = [0, 0]
        samples = []
        for n in range(1, live.WINDOW+1):
            visit_row = next(lines, "")
            a, tick, _, movement, _ = fields(visit_row, "camera-visit", "ddddd")
            if (a, tick) != (arm, n):
                raise ValueError("live orbit lost the scheduled camera input")
            height_report.append(visit_row)
            for seat in (0, 1):
                height_row = next(lines, "")
                height = fields(height_row, "camera-height", "d"*5+"h"*16)
                height_report.append(height_row)
                if height[:5] != (seat, 4, 1, 0, 0):
                    raise ValueError("live orbit escaped the bound-opponent, unlocked mode-4 branch")
                row = fields(next(lines, ""), "camera-orbit", "d"+"h"*17)
                i, flags, *words = row
                anchor, projected, before_orbit = words[:3], words[3:6], words[6:9]
                radius = d.scalar(words[9])
                orbit, before_angles = words[10:13], words[13:16]
                final_eye = list(height[15:18])
                if (i != seat or int(flags, 16)&0x00100020 or not 0 < radius <= 1000
                        or not all(abs(d.scalar(w)) < 8000 for w in words)
                        or anchor != [height[18], height[14], height[19]] or anchor == projected):
                    raise ValueError(f"live orbit inlet changed: {previous['borg']}/{arm}/{n}/{seat}")
                ranges[seat][0] = min(radius, ranges[seat][0])
                ranges[seat][1] = max(radius, ranges[seat][1])
                changed[seat] += (before_angles != final_eye)
                packet.append(row[1:])
                if n in (1, 50, 125, 126, 160, live.WINDOW):
                    samples.append({"visit": n, "seat": seat, "selector": movement, "actor_flags": flags,
                                    "anchor": anchor, "projected_opponent": projected, "previous_orbit": before_orbit,
                                    "entering_radius": words[9], "orbit": orbit, "pre_angle_eye": before_angles,
                                    "final_eye": final_eye})
        if not all(changed):
            raise ValueError("pre-angle cut no longer distinguishes the intermediate and final eye")
        cases.append({"case": name, "entering_radius_ranges": ranges, "later_eye_changed_visits_by_seat": changed, "samples": samples})
    old_hash = sha256(("\n".join(height_report)+"\n").encode("ascii")).hexdigest()
    if next(lines, None) is not None or old_hash != previous["source_report_sha256"]:
        raise ValueError("the orbit experiment did not preserve the earlier scheduled camera report")
    return {"borg": previous["borg"], "height_report_sha256": old_hash, "cases": cases,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live camera orbit output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    live.glide.verify_source(image, prior)
    live.camera.verify_text(image)
    live.common.art.verify_source(image)
    s.verify_text(image, (*live.TEXT, *TEXT))
    for pc, entry in ((0x8000D144, 0x8000FE60), (0x8000D174, 0x8020BA78), (0x8000D2E4, 0x800101C8)):
        s.link(image, pc, entry)
    if struct.unpack(">7I", image.read(0x80436AF8, 28, "data")) != CONSTANTS:
        raise ValueError("live orbit smoothing operands changed")
    packet, records = [], []
    for (i, data), previous in zip(live.source_payloads(afs), prior["gg4e08-live-battle-camera-height.json"]["pilots"], strict=True):
        report = s.fixture_report(fixture, dol, module, ("--type2-fly-camera-orbit", f"{i:02}"), data)
        records.append(decode(report, previous, packet))
    result = run([native.resolve(strict=True), "--source-orbit"],
                 input="".join(" ".join(row)+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    match = re.fullmatch(r"live camera: 1440 original pre-angle orbits PASS max-error=([0-9A-F]{8})\n", result.stdout)
    if result.returncode or result.stderr or not match or not 0 <= d.scalar(match[1]) <= .003:
        raise ValueError("portable orbit disagreed with the original pre-angle source: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-battle-camera-orbit", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
            "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "stage": "st42", "view_mode": 4,
            "orbit_target_source": "FE60 projected bound opponent", "observed_camera_updates": len(packet),
            "compared_components": len(packet)*6, "maximum_component_error": d.scalar(match[1]),
            "scope": "bound-target low-radius orbit before 101C8; not the final camera or manual lock",
            "peer": "gg4e08:000a", "pilots": records,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
