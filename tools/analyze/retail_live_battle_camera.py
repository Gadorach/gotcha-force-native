"""Compare the original scheduled mode-4 camera height lane, not its full orbit."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_battle_camera_operands as camera
from tools.analyze import retail_scene_bomb_area as common
from tools.analyze import retail_type2_glide_cohort as glide

s, d = glide.s, glide.d
PRIOR = {**glide.PRIOR,
         "gg4e08-normal-camera-operands.json": "e1f032377f4c04d08403d998870e7a939e49159ee34ac95462de5490e0b0313a",
         "gg4e08-type2-fly-cohort.json": "c776ffbde15bdcf3ae56883df7dc7205d2888bdf791e925aa9630b125ce928c0",
         "gg4e08-contact-effect-source-art.json": common.SOURCE_ART_SHA256}
INDICES = (0, 11)
WINDOW = 180
TEXT = (
    (0x8000BB70, 564, "a5ed9319523ab925927b5a5d816de4fb7734f99df84a798d81e3bea1f0d6e7c9"),
    (0x8000BEF4, 1056, "dc9bdaf0c10968c6eadd7325b99361b7c91d5cddf2a1758edca587cd5b8b82e4"),
    (0x80010B64, 280, "e763c986d94a1a4c1e80be1523efbfb310b3a22e7ef3bc94f4d887586113fb16"),
    (0x80010C7C, 476, "4bcdea8c0ef8ecbbd964e0e067d894dc254712ffa1515541c36f0d7c3da2fcb2"),
    (0x8000C5F8, 104, "84d2964cd20711c2a56f7f6b889e8eca14627d5fccb405bd25a13853518d7377"),
)


def source_payloads(afs):
    grids = glide.ledge.stage_payload(glide.ledge.st42.source_inputs(afs))
    with s.open_regular(afs) as f:
        stamp = s.archive_stamp(f)
        s.verify_archive(f)
        hits = common.area.common_bank(s.RetailArchive(f))
        if s.archive_stamp(f) != stamp:
            raise ValueError("original camera common collision bank changed during extraction")
    view = next(raw for slot, raw in common.art.source_blocks(afs) if slot == 1)
    inputs = glide.payloads(afs)
    for index in INDICES:
        data, _ = inputs[index]
        if not data.endswith(grids):
            raise ValueError("original camera lost its qualified unedited st42 stage grids")
        yield index, data[:-len(grids)]+hits+view+grids


def movement_at(arm, n, fall):
    if arm == 0:
        return 0, 10000
    if n <= 4:
        return 32, 10000
    if n <= 125:
        return 33, max(0, 9550-(n-5)*80)
    if n < fall:
        return 34, 0
    return 6, min(10000, max(0, n-fall-1)*2000)


def decode(text, index, controls, packet):
    if not text.isascii() or len(text) > 200_000:
        raise ValueError("live camera report extent")
    pilot = glide.PILOTS[index]
    lines = iter(text.splitlines())
    fields = glide.shared.fields
    if fields(next(lines, ""), "camera-open", "sddddd") != (f"{pilot.model:04X}", 174, 346, 64, 3, 2):
        raise ValueError("live camera opening lost its original participant or callback ownership")
    results = []
    first = []
    fall = 157 if index == 0 else 177
    watched = {1, 5, 50, 125, 126, fall, fall+2, WINDOW}
    minima = [controls[i]["minimum_distance"] for i in ("gg4e08:000a", pilot.borg)]
    heights = [controls[i]["target_height"] for i in ("gg4e08:000a", pilot.borg)]
    for arm, name in enumerate(("idle", "fly-exhaustion")):
        prior_y = [None, None]
        samples = []
        for n in range(1, WINDOW+1):
            selector, meter = movement_at(arm, n, fall)
            if fields(next(lines, ""), "camera-visit", "ddddd") != (arm, n, int(bool(arm) and n <= 60), selector, meter):
                raise ValueError("live camera changed the underlying scheduled movement route")
            for seat, opponent in enumerate(("81021E00", "81020000")):
                row = fields(next(lines, ""), "camera-height", "d"*5+"h"*16)
                i, mode, state, group, lock, caller, target, configured, scale, before_height, before_y, root_y, offset, height, target_y, eye_x, eye_y, eye_z, target_x, target_z, radius = row
                if ((i, mode, state, group, lock, caller, target) != (seat, 4, 1, 0, 0, "8000D138", opponent)
                        or (configured, scale, offset, radius) != (d.bits(heights[seat]), d.bits(1), d.bits(0), d.bits(minima[seat]))
                        or (n > 1 and prior_y[seat] != before_y)
                        or not all(abs(d.scalar(w)) < 8000 for w in row[7:])):
                    raise ValueError(f"live camera mode, inputs or continuing ownership changed: {pilot.borg}/{arm}/{n}/{seat}")
                if n == 1:
                    if arm and first[seat] != row[7:13]:
                        raise ValueError("Fly and idle no longer share the exact opening camera state")
                    if not arm:
                        first.append(row[7:13])
                prior_y[seat] = target_y
                packet.append(row[7:15])  # Six inlet words, then the two published results.
                if n in watched:
                    samples.append({"visit": n, "camera_seat": seat, "movement_selector": selector, "meter": meter,
                                    "root_y": root_y, "previous_target_y": before_y, "height": height,
                                    "target": (target_x, target_y, target_z), "eye": (eye_x, eye_y, eye_z), "radius": radius})
        results.append({"case": name, "samples": samples})
    if next(lines, None) is not None:
        raise ValueError("excess live camera report rows")
    return {"borg": pilot.borg, "world_visits": 2*WINDOW, "ordinary_view_distances": minima,
            "cases": results, "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live original camera output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    glide.verify_source(image, prior)
    camera.verify_text(image)
    common.art.verify_source(image)
    s.verify_text(image, TEXT)
    for pc, entry in ((0x80029530, 0x8000BDA4), (0x80010C68, 0x80010C7C), (0x8000D138, 0x8000FC2C)):
        s.link(image, pc, entry)
    packet, records = [], []
    controls = prior["gg4e08-normal-camera-operands.json"]["controls"]
    for i, data in source_payloads(afs):
        text = s.fixture_report(fixture, dol, module, ("--type2-fly-camera", f"{i:02}"), data)
        records.append(decode(text, i, controls, packet))
    result = run([native.resolve(strict=True), "--source-height"],
                 input="".join(" ".join(row)+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "live camera: 1440 original target heights PASS\n":
        raise ValueError("portable height smoothing did not match the returning source camera: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-battle-camera-height", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
            "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "stage": "st42", "view_mode": 4,
            "actor_camera_state": 1, "actor_camera_group": 0, "lock_byte": 0, "source_height_site": "8000D138",
            "world_visits": 720, "matched_height_updates": len(packet), "peer": "gg4e08:000a", "pilots": records,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
