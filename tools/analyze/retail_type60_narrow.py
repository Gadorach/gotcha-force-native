"""Match the captured Patra narrow geometry, then rank the admitted shapes."""
import argparse
from hashlib import sha256
from math import isfinite
from pathlib import Path
from subprocess import run

from tools.analyze import retail_type60_selection as selection

s, d, flight = selection.s, selection.d, selection.flight
PARENT = "gg4e08-type60-selection.json"
PARENT_SHA256 = "3c683d836d6279426a71a1c60e52eb0c2c8b301fa8a5866c38cff027a42ed807"
TEXT = (
    (0x80039564, 980, "c77a18994e99531e710aa5c899aac958e7a0757ea5fc6a3da9e42eb393b984da"),
    (0x80038C00, 2404, "d6806504398834dff05cb8b2febd87579743762e1deb808220dd548fb918c0ed"),
)


def verify_source(image):
    selection.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x80030A6C, 0x80039564), (0x80031E7C, 0x80038C00),
                         (0x80030B70, 0x8020BA78), (0x80031E98, 0x8020BA78), (0x80038C7C, 0x8020BA78)):
        s.link(image, site, target)


def word(value):
    return f"{value:08X}"


def decode(text, stage, prior, packet):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("type-60 narrow report extent")
    old, new = [], []
    for line in text.splitlines(keepends=True):
        (new if line.startswith("type60-geometry:") else old).append(line)
    if sha256("".join(old).encode("ascii")).hexdigest() != prior["source_reports"][stage]:
        raise ValueError("narrow sampling altered the previous selection report")
    cases = [case for case in prior["cases"] if case["stage"]==stage]
    trace = d.Report("".join(new), sum(len(c["candidates"]) for c in cases))
    rows = []
    zero = [d.ZERO]*3
    for (name, arm, visit), case in zip(selection.SITES[stage], cases, strict=True):
        candidates = case["candidates"]
        if (name, visit)!=(case["case"], case["visit"]) or [c["slot"] for c in candidates if c["narrow_accepted"]]!=case["rank_order"]:
            raise ValueError("type-60 prior candidate order changed")
        selected = case["selected_slot"]
        packet.append((word(len(candidates)), word(0 if selected is None else selected+1)))
        for candidate in candidates:
            slot, kind = (candidate[k] for k in ("slot", "receiver_kind"))
            route, nonparallel, *fields = trace.take("type60-geometry", (arm, visit, slot), "dd"+"h"*30)
            first, second, attack, target = fields[:3], fields[3:6], fields[6:18], fields[18:]
            hit = candidate["narrow_accepted"]
            if (kind not in (0, 2) or (route, nonparallel)!=((2, 0) if kind==0 else (3, 1))
                    or (kind==0 and (second!=zero or target!=zero*4 or first!=candidate["sweep_end"]))
                    or not all(isfinite(d.scalar(w)) and abs(d.scalar(w))<=20_000 for w in fields)):
                raise ValueError("type-60 narrow route or scratch segment changed")
            ends = candidate["receiver_endpoints"] or [zero, zero]
            packet.append((word(slot), word(kind), word(hit), candidate.get("live_squared_score", d.ZERO),
                           candidate["attack_core_radius"], candidate["receiver_core_radius"], *candidate["receiver_centre"],
                           *candidate["sweep_start"], *candidate["sweep_end"], *attack, *ends[0], *ends[1], *target,
                           *first, *second, *(candidate["kernel_selected_point"] or zero)))
            rows.append({
                "stage": stage, "case": name, "visit": visit, "slot": slot,
                "receiver_descriptor": candidate["receiver_descriptor"],
                "route": "sphere-end-cap" if kind==0 else "nonparallel-capsules",
                "attack_direction_words": attack, "receiver_direction_words": target if kind==2 else None,
                "attack_axis_point": first, "receiver_axis_point": second if kind==2 else None,
                "accepted": hit, "contact_point": candidate["kernel_selected_point"],
            })
    return rows


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-60 narrow output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    prior = s.read_metadata(s.MAPS/PARENT, PARENT_SHA256)
    stages = (("st42", "--type60-narrow", flight.live.payload(afs)),
              ("st03", "--type60-ledge-narrow",
               flight.live.actor_payload(afs)+b"".join(flight.ledge.short.stage_inputs(afs)[446])))
    packet, rows, reports = [], [], {}
    for stage, mode, payload in stages:
        text = s.fixture_report(fixture, dol, module, (mode,), payload)
        reports[stage] = sha256(text.encode("ascii")).hexdigest()
        rows.extend(decode(text, stage, prior, packet))
    result = run([native.resolve(strict=True), "--source"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(row)+"\n" for row in packet))
    if (result.returncode or result.stderr
            or result.stdout!="Carrier narrow: 37 decisions, 65 axis points, 12 contact points, three winners PASS\n"):
        raise ValueError("portable narrow replay did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type60-narrow", "revision": 1,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "prior_selection_sha256": PARENT_SHA256, "source_reports": reports,
            "matched_axis_points": sum(1+(row["receiver_axis_point"] is not None) for row in rows),
            "matched_contact_points": sum(row["accepted"] for row in rows),
            "selected_descriptors": [case["selected_descriptor"] for case in prior["cases"]], "candidates": rows,
        }, expanded=("candidates",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
