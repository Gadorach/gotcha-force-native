"""Separate live X Fly movement, meter, and publication from ordinary X actions."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_type2_glide_cohort as glide

s, shared = glide.s, glide.shared
PRIOR = {**glide.PRIOR, "gg4e08-type2-glide-cohort.json": "14935304bf1c54e6e26ae43ba70e1ab7f62d0d82c72a17bb4874bea04cf4c88a"}
WINDOW = 440
LABELS = ("idle-control", "ground-fly", "jump-control", "ascent-fly", "glide-control", "glide-fly", "fly-press-again")
STARTS = {1: 1, 3: 20, 5: 72, 6: 1}
TEXT = (
    (0x800694C0, 40, "e980d963242e2be1f9873a510c776a99d7a4848dbf56f6541653328f0c7a1194"),
    (0x800696F4, 148, "463b8c6883bc8126accbd12fb96d2e5a4315091838f60eea1ff534186ebe061b"),
    (0x80069788, 140, "cd3ab8f8a26d849d8e7bffd62e25aff5de4cdd9598ecfdedbca1e9a8822805a8"),
    (0x80064004, 444, "1399d18796afb84e35bd81a6e26094868e5714690403a465e5bbc6d3fabf5943"),
    (0x80064218, 448, "0c9af1d67c0f287e0826cf9b92e8748c7cbc2b4d2ad9d475d3f18756ba802676"),
    (0x80064430, 280, "2c7a8bf9869dc4d6377c8c591228ad6d7590d5edb89bbce54cd2cf3d46c7779f"),
    (0x8006A750, 100, "0512ba29e89a10d5dc9786ce20496633ed39f7b752b7c0313fa5afa0673e7233"),
)


def verify_source(image, prior):
    glide.verify_source(image, prior)
    s.verify_text(image, TEXT)
    for site, entry in ((0x8006972C, 0x800694C0), (0x80069768, 0x8006A750), (0x80069800, 0x8006A750),
                        (0x80064184, 0x800664A0), (0x80064350, 0x800664A0), (0x80064190, 0x8006A750),
                        (0x80064530, 0x8006A750)):
        s.link(image, site, entry)
    profiles = prior["gg4e08-code-atlas.json"]["profiles"]
    for pilot in glide.PILOTS:
        x = [g for g in profiles[pilot.profile]["groups"] if g["group"] in ("X", "X-charge")]
        if len(x) != 2 or any(g["mode"] != -1 or g["rows"] for g in x):
            raise ValueError("normal type-2 Fly unexpectedly had an ordinary or charged X row")


def held_x(arm, n):
    return (arm == 1 and n <= 60 or arm == 3 and 20 <= n <= 80 or arm == 5 and 72 <= n <= 112
            or arm == 6 and n in (1, 30))


def decode(text, index, packet):
    if not text.isascii() or len(text) > 600_000:
        raise ValueError("type-2 Fly report extent")
    pilot = glide.PILOTS[index]
    lines = iter(text.splitlines())
    first = shared.fields(next(lines, ""), "type2-open", "sddhddd")
    if first != (f"{pilot.model:04X}", 174, pilot.hp, pilot.config, 2, 2, 6):
        raise ValueError("type-2 Fly lost the exact normal opened actor")
    cases = []
    for arm, label in enumerate(LABELS):
        start = STARTS.get(arm)
        handoff = start+4 if start else 0
        exit_visit = (30 if arm == 6 else start+125) if start else 0
        landing_refill = arm == 6 and pilot.profile == "p137"
        release = sorted(n for n in range(2, WINDOW+1) if held_x(arm, n-1) and not held_x(arm, n))
        samples, phases, refills, shape_changes = [], [], [], []
        keep = {1, WINDOW, handoff-1, handoff, handoff+1, exit_visit-1, exit_visit, exit_visit+1, *release}
        meter, count, old_shapes = glide.CAP, 0, 0
        previous = None
        charges = 0
        for n in range(1, WINDOW+1):
            line = next(lines, "")
            slot = 2 if n == handoff else 3 if handoff and handoff < n < exit_visit else 4
            rate = shared.RATE
            if slot < 4:
                caller = "80064184" if slot == 2 else "80064350"
                visit, actual_slot, site, rate = shared.fields(line, "type2-fly-cost", "ddhh")
                if (visit, actual_slot, site, rate) != (n, slot, caller, shared.RATE):
                    raise ValueError("Fly debit did not use the original slot, caller, or rate")
                charges += 1
                line = next(lines, "")
            calls = []
            while line.startswith("type2-x-select:") and len(calls) < 8:
                visit, request, caller = shared.fields(line, "type2-x-select", "ddh")
                if visit != n or request > 43:
                    raise ValueError("Fly selector trace escaped the normal movement scope")
                calls.append((request, caller))
                line = next(lines, "")
            a, visit, x, request, _, shapes = shared.fields(line, "type2-x", "dddhdd")
            x_pressed = held_x(arm, n) and (n == 1 or not held_x(arm, n-1))
            if ((a, visit, x) != (arm, n, int(held_x(arm, n)))
                    or bool(int(request, 16)&0x80) != x_pressed or shapes > 8):
                raise ValueError("Fly no longer consumes the observed fresh X input or bounded publication")
            row = shared.fields(next(lines, ""), "type2-visit", glide.VISIT)
            a, visit, jump, right, before, delay, points, gate_flags, recovered, after, delay_out, count_out, select, lower, cache, flag_word, y, pose, callback, root_x = row
            request_jump = 2 <= arm <= 5 and (n <= 18 or arm >= 4 and 51 <= n <= 115)
            points_expected = int(2 <= arm <= 5 and n >= 17)+int(4 <= arm <= 5 and n >= 51)
            if ((a, visit, jump, right, before, delay, points) != (arm, n, int(request_jump), 0, meter, 0, count)
                    or delay_out or count_out != points_expected or cache not in (0, 1)
                    or pose != shared.ZERO or not all(abs(shared.d.scalar(q)) < 8000 for q in (root_x, y))):
                raise ValueError(f"Fly escaped normal motion or count controls: {pilot.borg}/{label}/{n}")
            inlet, flags = int(gate_flags, 16), int(flag_word, 16)
            bucket = int(recovered, 16)
            packet.append((inlet, before, delay, points, bucket>>16, (bucket>>8)&255, bucket&255,
                           slot, int(rate, 16), after, delay_out, count_out))
            meter, count = after, count_out
            if start and start <= n < exit_visit:
                phase = (32, 40) if n < handoff else (33, 41)
                if ((select, lower, cache, callback, flags&0xC0, bool(inlet&0x80)) !=
                        (*phase, 1, shared.ZERO, 0xC0, n != start)):
                    raise ValueError("Fly admission or active inhibit changed")
            if n == handoff and (calls != [(33, "80064190")] or meter != 9550):
                raise ValueError("Fly handoff no longer selects its original paid continuation")
            if n == exit_visit and ((select, lower, cache, meter, flags&0xC0) !=
                                    (34, 42, 1, 7630 if arm == 6 else 0, 0xC0)):
                raise ValueError("Fly release, empty exit, or fresh-press exit changed")
            if shapes != old_shapes:
                shape_changes.append((n, shapes))
                old_shapes = shapes
            if (select, lower) != previous:
                phases.append((n, select, lower))
                previous = (select, lower)
                keep.update((n, n+1))
            if after > before:
                if inlet&0x80 or (select, cache) != ((7, 0) if landing_refill else (6, 1)):
                    raise ValueError("Fly refill moved outside its observed uninhibited phase")
                refills.append((n, before, after))
                keep.add(n)
            if n in keep:
                samples.append({"visit": n, "selector": select, "lower_slot": lower, "meter_before": before, "meter_after": after,
                                "recovery_flags": gate_flags, "published_flags": flag_word, "airborne_cache": cache,
                                "air_count": count, "root_y": y, "landing_callback": callback, "owned_attack_shapes": shapes})
        if (select, cache, meter, shapes) != (0, 0, glide.CAP, 0):
            raise ValueError(f"Fly route did not finish live: {pilot.borg}/{label}")
        if start:
            tail = [(n, q) for n, q, _ in phases if n >= exit_visit]
            refill_values = [9630, 10000] if arm == 6 else [2000, 4000, 6000, 8000, 10000]
            if ([q for _, q in tail] != [34, 6, 7, 0] or [v for _, _, v in refills] != refill_values
                    or refills[0][0] != tail[1][0]+2
                    or (refills[0][0] != tail[2][0]+1 if landing_refill else refills[-1][0] >= tail[2][0])):
                raise ValueError("Fly recovery, refill, or landing changed")
            if shape_changes != ([(handoff+1, 3), (exit_visit, 0)] if pilot.profile == "p137" else []):
                raise ValueError("Fly publication escaped the observed Beam Wing shapes")
        elif charges or refills or shape_changes or any(q >= 32 for _, q, _ in phases):
            raise ValueError("no-X Fly control escaped ordinary movement")
        cases.append({"case": label, "x_start": start, "handoff": handoff or None, "recovery": exit_visit or None,
                      "observed_meter_charges": charges, "phases": phases, "refills": refills, "samples": samples,
                      "owned_attack_publication_changes": shape_changes})
    if next(lines, None) is not None:
        raise ValueError("excess type-2 Fly report rows")
    return {"borg": pilot.borg, "profile": pilot.profile, "cases": cases,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-2 Fly cohort output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    verify_source(image, prior)
    packet, pilots = [], []
    for i, (payload, evidence) in enumerate(glide.payloads(afs)):
        if (prior["gg4e08-type2-glide-cohort.json"]["pilots"][i]["borg"],
            prior["gg4e08-type2-glide-cohort.json"]["pilots"][i]["archive"]) != (glide.PILOTS[i].borg, evidence):
            raise ValueError("Fly archive roles changed from the exact normal glide replay")
        report = s.fixture_report(fixture, dol, module, ("--type2-fly", f"{i:02}"), payload)
        pilots.append(decode(report, i, packet))
    charges = sum(c["observed_meter_charges"] for p in pilots for c in p["cases"])
    result = run([native.resolve(strict=True), "--source-fly"],
                 input="".join(" ".join(map(str, row))+"\n" for row in packet), capture_output=True, text=True, timeout=20)
    receipt = f"type-2 Fly meter: {len(packet)} visits, {charges} observed charges PASS\n"
    if result.returncode or result.stderr or result.stdout != receipt:
        raise ValueError("portable Fly accounting disagreed with the scheduled source: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type2-fly-cohort", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "prior_receipts": PRIOR, "stage": "st42", "movement_type": 2, "resource_policy": 2,
            "matched_resource_visits": len(packet), "actual_debit_calls": charges, "pilots": pilots,
        }, expanded=("pilots",)))
    print(receipt, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
