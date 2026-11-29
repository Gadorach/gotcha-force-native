"""Join a live normal Patra X and Sasuke's original short ledge walk."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_ground_drop_binding as binding
from tools.analyze import retail_ledge_thresholds as short
from tools.analyze import retail_live_type60 as live

s, d, size = live.s, live.d, live.size
PRIOR = {
    "gg4e08-live-type60.json": "df2354772e5be143702c243c932b64b148dc45be36d8f915a7717072a862a2d8",
    binding.SHORT_LEDGE: binding.SHORT_LEDGE_SHA256,
    "gg4e08-scaled-ledge.json": live.PRIOR["gg4e08-scaled-ledge.json"],
}
SPAWN = ((995, 50, 4100), (1245, 0, 4140))
EDGE, STAGE = short.ROUTES[0][2], 446
PRESS, RELEASE, WALK, VISITS = 12, 30, 55, 100
ONE, TARGET = live.ONE, live.TARGET
UP, DOWN = d.bits(50), d.bits(5)


def verify_source(image):
    live.verify_source(image)
    short.cohort.ledge.verify_source(image)
    binding.verify_writer(image)
    if image.read(0x802D3EE0+0x54, 4, "data").hex().upper() != d.bits(40):
        raise ValueError("Sasuke's unit-scale support operand changed")


def decode(text, packet=None):
    report = d.Report(text, 208)
    opens = tuple(map(d.bits, (*SPAWN[0], *SPAWN[1])))
    if report.take("cast-ledge-open", (), "dddhhhhhh") != (174, 2, 32, *opens):
        raise ValueError("live cast ledge did not open both declared normal slots")
    cases = []
    for arm in (0, 1):
        crossing, hit, shape_bind = None, None, None
        samples = {}
        previous, last_scale = opens[:3], ONE
        for n in range(1, VISITS+1):
            held = n>=WALK and crossing is None
            if arm and n==RELEASE:
                if report.take("live-size-release", (arm,), "ddddhd") != (1, 1, 2, 1, "801602FC", 0):
                    raise ValueError("live stage cast did not spend stock on the original release cue")
                caller, group, step, radius, *centre = report.take("live-size-bind", (arm,), "hddhhhh")
                if (caller, group, step, radius) != ("801446C4", 6, 7, d.bits(50)):
                    raise ValueError("live stage cast lost the original group-6 sphere")
                shape_bind = {"group": group, "step": step, "core_radius": radius, "centre": centre}
            if report.at < len(report.rows) and report.rows[report.at].startswith("live-size-hit:"):
                if not arm or hit is not None or not RELEASE<n<WALK:
                    raise ValueError("unexpected size hit in the ledge route")
                if report.take("live-size-hit", (arm, n), "hdhdddhddhh") != (
                        "8002F1D8", 0, "8002F848", 1, 1, 0, "8002C5D0", 1, 1, ONE, ONE):
                    raise ValueError("live stage cast did not join the zero-HP pair to size consumption alone")
                hit = n
            dimensions = None
            if report.at < len(report.rows) and report.rows[report.at].startswith("cast-ledge-edge:"):
                if not held or n>=VISITS:
                    raise ValueError("unbounded or unsteered cast ledge crossing")
                calls, before, after, limit, x0, y0, z0, refresh, x1, y1, z1, applied = report.take(
                    "cast-ledge-edge", (arm, n), "d"+"h"*11)
                if ((calls, before, after, refresh, (x0, y0, z0), y0, y1, z1, applied, limit) !=
                        (1, UP, DOWN, last_scale, previous, UP, DOWN if arm else UP, opens[2],
                         TARGET if arm else ONE, d.bits(56 if arm else 40))
                        or not d.scalar(x1)<EDGE<=d.scalar(x0)):
                    raise ValueError("live cast route did not compare the same accepted support planes")
                crossing = {"visit": n, "floor_before": before, "floor_after": after, "consumed_step_limit": limit,
                            "entering_scale": refresh, "actor_scale": applied, "previous_root": [x0, y0, z0],
                            "actor_root": [x1, y1, z1], "keeps_upper_y": not arm}
                dimensions = (before, after, y1)
            if crossing is not None and n==crossing["visit"]+1:
                x, y, z, selector, lower, cache = report.take("cast-ledge-next", (arm, n), "hhhddd")
                if (y, selector, lower, cache) != ((DOWN, 3, 4, 0) if arm else (UP, 6, 7, 1)):
                    raise ValueError("cast ledge next actor dispatch changed")
                crossing["next_actor_visit"] = {"root": [x, y, z], "selector": selector, "lower": lower,
                                                "airborne_cache": cache}
            steer, stock, token, timer, selector, lower, cache, queued, active, phase, count, *words = report.take(
                "cast-ledge-world", (arm, n), "d"*11+"h"*10)
            x, y, z, applied, target, collider, limit, pose_y, core, broad = words
            accepted = hit is not None and n>=hit
            is_cast = bool(arm and n>=RELEASE)
            published = is_cast and (hit is None or n<=hit)
            live_carrier = is_cast and (hit is None or n<=hit+2)
            expected_target = TARGET if accepted else ONE
            expected_scale = size.advance(last_scale, expected_target) if accepted and n>hit else ONE
            expected_phase = 0 if not is_cast else 1 if published else 2 if n==hit+1 else 3
            if (steer, stock, token, timer, queued, active, phase, count, applied, target, collider, limit, core) != (
                    held, 2-int(is_cast), int(accepted), 900+hit-n if accepted else 0, int(n==hit),
                    int(live_carrier), expected_phase, int(published), expected_scale, expected_target, expected_scale,
                    d.bits(40*d.scalar(last_scale)), d.bits(22*d.scalar(expected_scale))) or not d.scalar(broad)>=d.scalar(core):
                raise ValueError("live stage cast, size publication or entering-scale refresh changed")
            if n<WALK and (x, y, z, cache, selector) != (*opens[:3], 0, 0):
                raise ValueError("Sasuke moved before the declared walk")
            if dimensions is not None and (list((x, y, z)) != crossing["actor_root"] or selector not in (1, 2) or cache):
                raise ValueError("the world did not return through the recorded actor crossing")
            if crossing is not None and n==crossing["visit"]+1:
                if (selector, lower, cache) != ((3, 4, 0) if arm else (6, 7, 1)):
                    raise ValueError("the world did not preserve the next actor dispatch")
                if not (5 < d.scalar(y) < 50 if arm else y == UP):
                    raise ValueError("the next world no longer distinguishes the snap correction from the fall")
            samples[n] = {"visit": n, "root": [x, y, z], "applied_scale": applied, "target_scale": target,
                          "core_radius": core, "broad_radius": broad, "limit": limit, "timer": timer,
                          "selector": selector, "lower": lower, "airborne_cache": cache, "pose_clearance_y": pose_y}
            if packet is not None:
                packet.append((queued, timer, target, applied, collider, limit, core, int(dimensions is not None),
                               *(dimensions or ())))
            previous, last_scale = (x, y, z), applied
        if crossing is None or bool(arm)!=bool(hit):
            raise ValueError("missing cast ledge endpoint or live growth contact")
        stamp = crossing["visit"]
        highlights = {1, WALK, stamp-1, stamp, stamp+1, VISITS}
        if hit is not None:
            highlights.update((PRESS, RELEASE, hit, hit+1, hit+2, hit+9))
        cases.append({"name": "live-x" if arm else "no-x", "release_visit": RELEASE if arm else None,
                      "contact_visit": hit, "queued_size_steps": 1 if arm else 0, "removed_hp": 0,
                      "recipient_effect_allocated": False, "shape_bind": shape_bind,
                      "crossing": crossing, "world_samples": [samples[i] for i in sorted(highlights)]})
    return cases


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live cast ledge output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    grids = b"".join(short.stage_inputs(afs)[STAGE])
    text = s.fixture_report(fixture, dol, module, ("--live-size-ledge",), live.actor_payload(afs)+grids)
    packet = []
    cases = decode(text, packet)
    result = run([native.resolve(strict=True), "--live-size-ledge"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(map(str, row))+"\n" for row in [live.lease.profile_words(image), *packet]))
    if (result.returncode or result.stderr or
            result.stdout!="Live cast ledge: 200 dimension and core pairs, two crossing verdicts PASS\n"):
        raise ValueError(f"portable cast ledge comparison failed: {result.stderr.strip()}")
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-size-ledge", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "source_stage_member": STAGE, "stage_name": "st03", "primary_geometric_triangles": [963, 511],
            "actors": [d.actor(r) for r in live.PAIR], "opened_roots": SPAWN, "walk_start": WALK,
            "world_visits": len(packet), "portable_endpoint_verdicts": 2,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest(), "cases": cases,
        }, expanded=("actors", "cases")))
    print("Live Patra X to Sasuke ledge: 200 visits, one zero-HP growth contact and two matched crossing verdicts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
