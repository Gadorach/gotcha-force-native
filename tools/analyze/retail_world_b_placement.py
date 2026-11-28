"""Join the loaded normal Bomber B input, channel-0 debit and type-41 admission."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze import retail_dual_scene_entry as dual
from tools.analyze import retail_scene_bomb_world as world
from tools.analyze import retail_type41_bucket as bucket


s = dual.s
REMOTE = (0x0107, 505, "d17e7b938a9a7f0e430b7ef47d7b86d73fc1a7594e618010674753cc7048f2f0", (
    (0, 432, "3ec8e4ba94797d595faf173bc260bae088c3b48b27e640a8b2f5cba421c66506"),
    (2, 7840, bucket.HIT_SHA256),
    (3, 410368, "feb76f70a11f4bface0a796484320b241c6e2d1e3512516e6c22dfe30b20c380"),
    (4, 184796, "c4a8ba7bb3df4717171f5d50c150322cd8a92ec3ee359195f3d74a28592143be"),
))
TIME = dual.MODELS[1]
PRIOR = {
    "gg4e08-dual-scene-entry.json": world.DUAL_SHA256,
    "gg4e08-type41-bucket.json": world.BUCKET_SHA256,
    "gg4e08-scene-bomb-world.json": "e8ca2637daf58e28b2ed6ffb96efa25e88090c8a279264f243f607b77243d0a4",
}
# Checked observations in the two exact replay modes; not universal bomb defaults.
CASES = ("neutral", "no-carrier", "no-shape", "admitted-held-control")
SCOPE = {0x0106: ("time", 10, 2, 10, 180, 3, 3360, "80130580"),
         0x0107: ("remote", 8, 3, 12, 600, 5, 3440, "801305E8")}


def decode(report, model):
    _, cap, key, pose, lifetime, record, offset, site = SCOPE[model]
    model_id = f"{model:04X}"
    probe = dual.scene.Report(report, 36)
    controls = []
    for delay in (0, 10):
        opened = 174+delay
        probe.take("placement-open", (model_id, delay, opened, cap, 18))
        cases = []
        for path, name in enumerate(CASES):
            if path:
                probe.take("placement-debit", (model_id, delay, path, 2, cap, cap-1, site, key))
            samples = []
            return_visit = path if path in (1, 2) else None
            for n in (1, 2, 3):
                returned = n == return_visit
                if returned:
                    probe.take("placement-return", (model_id, delay, path, n, "800E0E7C", 0, cap-1, cap))
                fresh = bool(path and n == 1)
                held = fresh or (path == 3 and n == 2)
                active = (path == 2 and n < 3) or path == 3
                shape = path == 3
                count = cap-int(shape or (path == 2 and n == 1))
                phase = (1 if shape else 2 if n == 1 else 3) if path >= 2 else 0
                remaining = lifetime-n+1 if shape else lifetime if path == 2 else 0
                free_carrier = int(path == 0 or (path == 2 and n == 3))
                free_shape = int(path == 0)
                probe.take("placement-visit", (model_id, delay, path, n, int(held), int(fresh), count,
                                               int(active), phase, int(shape), 18+int(shape),
                                               pose if path >= 2 else 0, remaining, record if active else 0,
                                               offset if shape else 0, free_carrier, free_shape))
                samples.append({
                    "visit": n, "held_b": held, "factory_calls": int(fresh), "stock_after_world": count,
                    "carrier_active": active, "carrier_phase": phase if path >= 2 else None,
                    "owning_view_record": record if active else None,
                    "remaining_countdown_if_active": remaining if active else None,
                    "attack_shapes": int(shape), "ordinary_receivers": 18+int(shape),
                    "same_parent_shape_in_both_lists": shape, "owner_bank_descriptor_offset": offset if shape else None,
                    "free_carrier_cells": free_carrier, "free_shape_cells": free_shape,
                })
            cases.append({
                "case": name, "processed_pad_order_before_factory": [0, 1] if path else None,
                "first_held_input_visit": opened+1 if path else None,
                "before_press_stock": cap, "stock_at_factory_entry": cap-1 if path else None,
                "factory_key": key if path else None, "factory_pose": pose if path else None,
                "return_writer": {"visit": return_visit, "channel": 0, "caller": "800E0E7C",
                                  "before": cap-1, "after": cap} if return_visit else None,
                "body_hp_or_hit_ledger_changed": False,
                "samples": samples,
            })
        controls.append({"active_scene_opened_visit": opened, "entry_hold_visits": delay, "cases": cases})
    if probe.pos != len(probe.lines):
        raise ValueError("extra Bomber placement report rows")
    return controls


def verify_source(image):
    world.verify_source(image)
    s.verify_text(image, (*bucket.TEXT,
        (0x801304B8, 704, "75d567d05a4ea6ef6537d8d513e3f1f1822187128f2586e81b2cdf4cca442406"),
    ))
    bucket.verify_source(image, s.read_metadata(s.MAPS / "gg4e08-standalone-installers.json", s.INSTALLERS_SHA256),
                         s.read_metadata(s.MAPS / "gg4e08-stock-returns.json", bucket.STOCK_RETURNS_SHA256),
                         s.read_metadata(s.MAPS / "gg4e08-type5-roster.json", bucket.TYPE5_SHA256))
    if (image.read(dual.source_table(image, 0x802D0584, REMOTE[0]), 4, "data") != struct.pack(">I", REMOTE[1])
            or dual.levels(image, REMOTE[0])[0] != (220, 8, 8, 2, 0, 0, 0, 1, 0)
            or image.read(0x80317064+3*20, 20, "data") != bytes.fromhex(
                "10 00 02 58 00 01 01 02 40 a0 00 00 bd cc cc cd 00 00 00 14")):
        raise ValueError("Remote Bomber normal placement operands changed")


def payloads(afs):
    actors = {}
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        sources = s.RetailArchive(stream)
        for model, index, digest, roles in (dual.MODELS[0], TIME, REMOTE):
            member, checksum = sources.member(index, model)
            if checksum != digest or member.entries[1]["size"]:
                raise ValueError("Bomber placement normal-member scope changed")
            chunks = []
            for role, size, checksum in roles:
                raw, _ = member.read(role, size)
                if len(raw) != size or sha256(raw).hexdigest() != checksum:
                    raise ValueError(f"Bomber placement model {model:04X} role {role} changed")
                chunks.append(raw)
            actors[model] = b"".join(chunks)
        if s.archive_stamp(stream) != stamp:
            raise ValueError("Bomber placement archive input changed")
    return {model: actors[0x000A]+actors[model] for model in SCOPE}


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Bomber placement output already exists")
    dol = Path(dol).resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS / name, digest)
    inputs = payloads(afs)
    witnesses = []
    for model, member, digest, roles in (TIME, REMOTE):
        name, _, _, _, _, _, _, site = SCOPE[model]
        report = s.fixture_report(fixture, dol, module, (f"--world-{name}-b-placement",), inputs[model])
        witnesses.append({
            "borg": f"gg4e08:{model:04x}", "variant": "normal", "owner_seat": 1, "afs_member": member,
            "member_sha256": digest, "roles": [{"role": i, "bytes": n, "sha256": h} for i, n, h in roles],
            "original_factory": "800E058C", "factory_call_site": site, "debit_channel": 0, "debit_cost": 1,
            "parent_type": 41, "controls": decode(report, model),
        })
    raw = s.encode({
        "kind": "gf-retail-world-b-placement", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "neutral_other_borg": "gg4e08:000a",
        "witnesses": witnesses,
        "notes": [
            "Each retained branch starts from archive-loaded normal actors in the open original scene. Only pad state and offered carrier/shape cells vary from that inlet; audio stays muted and the initialized empty stage selects its no-op dispatch.",
            "The debit fork stops at the factory inlet before allocation. The retained counterpart replays from the same state and completes the coordinator. The independent return fork observes the actual channel writer on its refusal visit.",
            "The two models share paid placement and two refusal schedules, not the same pose, initial countdown, or terminal behavior. The admitted control holds B on visit two without a new factory request.",
            "Three completed visits per capacity case, two hold schedules per model. No child, terminal callback, body hit, real arena, physical hardware or native binding is claimed.",
        ],
    }, expanded=("witnesses",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "cases": 16, "coordinator_visits": 48}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    opts = parser.parse_args()
    print(json.dumps(export(opts.dol, opts.afs, opts.fixture, opts.module, opts.output), sort_keys=True))
