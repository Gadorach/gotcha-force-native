"""Qualify unscaled ordinary ledge endpoints across eight loaded normal Borgs."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_ground_drop_binding as binding
from tools.analyze import retail_natural_ledge as ledge
from tools.extract.retail_borg_roster import levels, source_table

d, s = ledge.departure, ledge.s
PRIOR = {
    binding.LEDGE: binding.LEDGE_SHA256,
    "gg4e08-ground-step-census.json": "c92820c91012e60c6d35ab802cc95c87fddb45d6eb5c198431f0023d1e87dbe0",
    "gg4e08-scaled-ledge.json": "c966f26629ed30259fa0997ed46c972bea595f74863a33f833f309acd870700c",
}
# Model, member, level-one HP, class coefficient, slot-0 class, actor/motion/view extent, member digest.
CASES = (
    (0x000A, 495, 180, 40, "802D3EE0", (432, 368160, 241128),
     "d58b8ca4bf80cb58543d32392af48d8f25fd797fa96065df0904ddbe5200d084"),
    (0x0004, 489, 200, 50, "8034C8A0", (432, 291808, 202524),
     "05c603f66e2ed66d10d84c47ad18fa0f73e8b4b903f47e48484caedd7b6af0fc"),
    (0x050D, 565, 150, 35, "8032B7C0", (432, 320256, 186900),
     "c07fc821c35f650ab7d09ad4713d54d1acce463b40cbdc9abb297845bade0da7"),
    (0x0501, 554, 300, 70, "8032B6A8", (432, 320256, 186964),
     "420b422b02cc0074e6a7601f56daae16efa769f357109a8776a57f8352e198d7"),
    (0x0401, 540, 350, 80, "802F58D0", (432, 173120, 212316),
     "936f89ee9607371b57632e80568782454c4ed3a6b598dab8f391af842bcb423d"),
    (0x0629, 604, 400, 60, "80365AC8", (432, 355264, 197300),
     "2df140fa79f98c6b3343c89653b6d91086bec77101f632909930b33582e1bf82"),
    (0x0621, 599, 420, 150, "80344920", (864, 438080, 193912),
     "1e1c84ddcb4aa49e9db84c2c7e89b6471263586aa974878eac8a7e46cea0420b"),
    (0x0600, 575, 500, 140, "8030A130", (432, 350016, 180648),
     "1f89a3b6721ab88c4ab8f07630d6eac3aa7ab2daefbb8e56e789fdaf656e734a"),
)
VISITS = (80, 220, 80, 80)


def source_bodies(image, afs, cases):
    ledge.verify_source(image)
    _, _, candidates = binding.census(image)
    installers = binding.metadata(binding.INSTALLERS, binding.INSTALLERS_SHA256, 128 << 10)
    normals = {r["id"]: r for r in installers["borgs"]}
    ids, bodies = [], []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for model, index, hp, limit, config, sizes, digest in cases:
            borg = f"gg4e08:{model:04x}"
            cls = candidates[model]
            if (image.read(source_table(image, 0x802D0584, model), 4) != struct.pack(">I", index)
                    or levels(image, model)[0][0] != hp or cls["unit_scale_limit"] != limit
                    or cls["config"] != config or normals[borg]["spec_record"] != 0):
                raise ValueError(f"ledge cohort normal class changed: {borg}")
            member, actual = archive.member(index, model)
            if actual != digest or member.entries[1]["size"]:
                raise ValueError(f"ledge cohort normal member changed: {borg}")
            assets = []
            for role, length in zip((0, 2, 3, 4), (sizes[0], 7840, *sizes[1:]), strict=True):
                raw = member.read(role, length)[0]
                if len(raw) != length:
                    raise ValueError(f"ledge cohort normal role changed: {borg}/{role}")
                assets.append(raw)
            bodies.append(b"".join(assets))
            ids.append({"borg": borg, "member": index, "member_sha256": digest, "level_one_hp": hp,
                        "normal_spec_record": 0, "class_profile": cls["profile"], "live_class_config": config,
                        "observed_unscaled_limit": limit})
        if s.archive_stamp(stream) != stamp:
            raise ValueError("ledge cohort archive changed while reading")
    return ids, bodies


def source_inputs(image, afs):
    ids, bodies = source_bodies(image, afs, CASES)
    grids = ledge.stage_payload(ledge.st42.source_inputs(afs))
    pairs = [bodies[i]+bodies[i+1]+grids for i in range(0, len(bodies), 2)]
    return ids, pairs, grids


def decode(text, pair, packet=None):
    visits = VISITS[pair]
    report = d.Report(text, 2*(5+visits))
    outcomes = []
    for seat, (model, _, hp, limit, config, _, _) in enumerate(CASES[2*pair:2*pair+2]):
        tag = f"{model:04X}"
        if report.take("cohort-open", (tag,), "dddhh") != (seat, 174, hp, config, d.bits(limit)):
            raise ValueError("ledge cohort did not open the exact normal actor and class")
        for control in range(2):
            if report.take("cohort-control", (tag, control), "ddhhh") != (4, 224 if control else 0, *ledge.START):
                raise ValueError("ledge cohort neutral or analog-only control moved")
        crossed = touched = settled = None
        previous = ledge.START
        edges, rows, raised = {}, [], []
        dropped = limit < 100
        for n in range(1, visits+1):
            held = crossed is None
            if report.at < len(report.rows) and report.rows[report.at].startswith("cohort-edge:"):
                if not held or n == visits:
                    raise ValueError("unexpected or unbounded ledge cohort crossing")
                before, after, step, *points = report.take("cohort-edge", (tag, n), "h"*9)
                old, actor = tuple(points[:3]), tuple(points[3:])
                if ((before, after, step, old, actor[1], actor[2]) !=
                        (ledge.UP, ledge.DOWN, d.bits(limit), previous, ledge.UP if dropped else ledge.DOWN, old[2])
                        or not 3700 < d.scalar(actor[0]) < ledge.EDGE <= d.scalar(old[0])):
                    raise ValueError("ledge cohort lost its ordinary actor-pass crossing")
                crossed = n
                edges = {"visit": n, "entering_root": old, "actor_root": actor, "floor_before": before,
                         "floor_after": after, "step_limit": step, "kept_upper_y": dropped}
                if packet is not None:
                    packet.extend(bytes.fromhex("".join((*old, *actor, before, after, step))))
            if crossed is not None and n == crossed+1:
                x, y, z, selector, lower, cache = report.take("cohort-next", (tag, n), "hhhddd")
                if (y, selector, lower, cache) != ((ledge.UP, 6, 7, 1) if dropped else (ledge.DOWN, 3, 4, 0)):
                    raise ValueError("ledge cohort changed next-visit actor dispatch")
                edges["next_actor_pass"] = {"root": (x, y, z), "selector": selector, "lower": lower, "airborne_cache": cache}
            steer, x, y, z, selector, lower, cache, pose_y = report.take("cohort-world", (tag, n), "dhhhdddh")
            root = (x, y, z)
            if steer != held or not all(map(lambda word: abs(d.scalar(word))<10_000, root+(pose_y,))):
                raise ValueError("ledge cohort world root or input changed")
            if y == ledge.DOWN and not cache and not selector and crossed is not None and n > crossed:
                settled = settled or n
            if n == crossed and (root != edges["actor_root"] or selector not in (1, 2) or cache):
                raise ValueError("ledge cohort world did not complete the strict actor crossing")
            if crossed is not None and n == crossed+1:
                if (selector, lower, cache) != (edges["next_actor_pass"]["selector"],
                                                edges["next_actor_pass"]["lower"], edges["next_actor_pass"]["airborne_cache"]):
                    raise ValueError("ledge cohort world changed the next actor dispatch")
                if (dropped and y != ledge.UP) or (not dropped and not 10 < d.scalar(y) < 111):
                    raise ValueError("ledge cohort lost the separate within-limit world-tail correction")
                edges["next_world_root"] = root
            if crossed is not None and n > crossed:
                if not dropped and (cache or selector in (6, 7)):
                    raise ValueError("within-limit cohort walk unexpectedly took the ordinary fall lane")
                if dropped and touched is None and selector == 7:
                    if not cache or d.bits(d.scalar(y)+d.scalar(pose_y)) != ledge.DOWN:
                        raise ValueError("ledge cohort landing lost the static pose-adjusted contact")
                    touched = n
            elif n != crossed:
                if cache or d.scalar(x) > d.scalar(previous[0]):
                    raise ValueError("ledge cohort left its upper approach before crossing")
                if y != ledge.UP:
                    if model != 0x0501 or (selector, lower) != (1, 2) or not 110 < d.scalar(y) < 114:
                        raise ValueError("ledge cohort changed its grounded approach height")
                    raised.append((n, y))
            rows.append({"visit": n, "root": root, "selector": selector,
                         "lower": lower, "airborne_cache": cache, "pose_clearance_y": pose_y})
            previous = root
        if crossed is None or settled is None or (dropped and (touched is None or not crossed < touched < settled)):
            raise ValueError("ledge cohort did not complete a bounded crossing and return to idle")
        keep = sorted({1, crossed-1, crossed, crossed+1, settled} | ({touched, touched+1} if touched else set()))
        if model == 0x0501 and [n for n, _ in raised] != list(range(31, 39)):
            raise ValueError("Alien Worm's bounded pre-crossing root excursion changed")
        outcomes.append({"seat": seat, "returning_world_visits": visits, "neutral_control_visits": 4,
                         "analog_only_control_visits": 4, "crossing": edges, "first_static_landing": touched,
                         "returned_idle": settled, "upper_approach_root_y_samples": raised,
                         "world_samples": [rows[n-1] for n in keep]})
    return outcomes


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("ledge cohort output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    actors, pairs, grids = source_inputs(image, afs)
    reports, endpoints, cases = [], bytearray(grids), []
    for i, data in enumerate(pairs):
        text = s.fixture_report(fixture, dol, module, ("--ledge-cohort", str(i)), data)
        reports.append(sha256(text.encode("ascii")).hexdigest())
        cases.extend(decode(text, i, endpoints))
    comparison = run([native.resolve(strict=True), "--cohort-st42"], input=endpoints, capture_output=True, timeout=20)
    if (comparison.returncode or comparison.stderr
            or comparison.stdout != b"Ledge cohort: eight native endpoint/plane verdicts PASS\n"):
        raise ValueError("native ledge cohort endpoints did not match: "+comparison.stderr.decode("utf-8", "replace").strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-ledge-cohort", "revision": 1, "prior_receipts": PRIOR, "source_dol_sha256": s.SOURCE_SHA256,
            "source_afs_sha256": s.AFS_SHA256, "source_stage_member": ledge.st42.MEMBER, "edge_x": ledge.EDGE,
            "upper_y": 110, "lower_y": 10, "unit_applied_scale": 1, "native_matched_endpoints": len(cases),
            "source_report_sha256": reports, "cases": [{**a, **c} for a, c in zip(actors, cases, strict=True)],
        }, expanded=("cases",)))
    print("Ledge cohort: eight unscaled original crossings and native endpoint verdicts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
