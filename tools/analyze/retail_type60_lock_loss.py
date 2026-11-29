"""Compare detached Patra sphere-lock controls with portable refresh policy."""
import argparse
from hashlib import sha256
from math import isfinite
from pathlib import Path
from subprocess import run

from tools.analyze import retail_type60_flight as flight

s, d = flight.s, flight.d
PARENT = "gg4e08-type60-flight.json"
PARENT_SHA256 = "c5c23a672fe34d182c6254247ec39c71f9a9a07580535d362d5cbce01533d10c"
TEXT = (
    (0x800833A4, 72, "85f28ca7cb862de86bb86951ef8894919c7b38b6cb22c7daa1e41fe9330a7cca"),
    (0x8020BC88, 40, "a5dc9dd558d92f78fdebc97036e9c4e9b250a0f57eed1b449a8515f13c029e74"),
)
# visit, arm, description, shape/owner/active/kind/state, disposition,
# optional synthetic X separation. The variant owner-kind byte is a
# detached branch control, not a change of form or an installed actor.
CASES = (
    (31, 0, "locked-wait-baseline", (1, 1, 1, 0, 0), "retained", None),
    (31, 1, "inactive-owner-before-wait", (1, 1, 0, 0, 0), "owner-rejected", None),
    (32, 0, "locked-refresh-baseline", (1, 1, 1, 0, 0), "retained", None),
    (32, 1, "inactive-owner-before-refresh", (1, 1, 0, 0, 0), "owner-rejected", None),
    (32, 9, "owner-restored-no-shape", (0, 1, 1, 0, 0), "no-lock", 150),
    (32, 10, "owner-restored-shape-reseeded-control", (1, 1, 1, 0, 0), "retained", 150),
    (32, 2, "missing-owner", (1, 0, 1, 0, 0), "owner-rejected", None),
    (32, 3, "nonordinary-kind", (1, 1, 1, 1, 0), "retained", None),
    (32, 4, "ordinary-owner-state", (1, 1, 1, 0, 1), "owner-rejected", None),
    (32, 5, "clearance-49", (1, 1, 1, 0, 0), "too-close", 69),
    (32, 6, "clearance-50", (1, 1, 1, 0, 0), "too-close", 70),
    (32, 7, "clearance-51", (1, 1, 1, 0, 0), "retained", 71),
    (32, 8, "same-centre-larger-core", (1, 1, 1, 0, 0), "too-close", 71),
    (32, 11, "nonordinary-kind-with-state", (1, 1, 1, 1, 1), "retained", None),
    (32, 12, "nonordinary-inactive", (1, 1, 0, 1, 0), "owner-rejected", None),
    (32, 13, "nonordinary-too-close", (1, 1, 1, 1, 0), "too-close", 70),
)
GATES = ("no-lock", "owner-rejected", "too-close", "retained")
ROUTES = ("unlocked-straight", "locked-straight", "refresh")


def verify_source(image):
    flight.verify_source(image)
    s.verify_text(image, TEXT)
    for site, entry in ((0x800838FC, 0x8020BC88), (0x80083B58, 0x800833A4), (0x800833D8, 0x8006D228),
                        (0x80083B6C, 0x8020BA54), (0x80083B80, 0x8020BA54)):
        s.link(image, site, entry)


def decode(text, prior, packet):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("lock-loss report extent")
    old, new = [], []
    for line in text.splitlines(keepends=True):
        (new if line.startswith("type60-lock-loss:") else old).append(line)
    if sha256("".join(old).encode("ascii")).hexdigest()!=prior["source_reports"]["st42"]:
        raise ValueError("lock-loss controls changed the pinned world flight report")
    source = next(c for c in prior["cases"] if (c["stage"], c["case"])==("st42", "grounded-contact"))
    trace = d.Report("".join(new), len(CASES))
    rows = []
    for visit, case, label, flags, gate, distance in CASES:
        # The two float words before the vectors are the optional squared
        # distance readout and the unchanged (except in one control) radius.
        fields = trace.take("type60-lock-loss", (visit, case), "d"*15+"h"*14)
        shape, owner, active, kind, state, cd0, result, retained, cd1, turned, straight, notified, life0, life1, measured = fields[:15]
        squared, radius = fields[15:17]
        centre, root, delta, endpoint = (list(fields[i:i+3]) for i in (17, 20, 23, 26))
        after_loss = case in (9, 10)
        before_cd = 33-visit
        kept = gate=="retained"
        query = gate in ("too-close", "retained")
        refresh = kept and before_cd==1
        route = 2 if refresh else int(kept)
        expected_radius = 22 if case==8 else 20
        if ((shape, owner, active, kind, state)!=flags or
                (cd0, result, retained, cd1, turned, straight, notified, life0, life1, measured)!=(
                    before_cd, int(not kept), int(kept), 2 if refresh else before_cd-int(kept),
                    int(refresh), 0 if refresh else (1 if kept else 2), int(refresh and not kind),
                    511-visit-int(after_loss), 510-visit-int(after_loss), int(query)) or
                not all(isfinite(d.scalar(w)) for w in fields[15:]) or radius!=d.bits(expected_radius) or
                (not query and squared!=d.ZERO)):
            raise ValueError(f"original lock-loss branch changed: {visit}/{label}")
        if distance is not None and (d.scalar(centre[0])-d.scalar(root[0])!=distance or centre[1:]!=root[1:] or
                                     (query and squared!=d.bits(distance*distance))):
            raise ValueError(f"detached sphere clearance no longer exact: {label}")
        source_step = source["steps"][visit-31]
        if case==0 and (centre, delta, endpoint)!=(source_step["current_lock_centre"], source_step["displacement"],
                                                    source_step["root_after_motion"]):
            raise ValueError("unmodified callback control no longer matches the live world")
        last = rows[-1] if case==9 else rows[-2] if case==10 else None
        if after_loss and (last["case"]!="inactive-owner-before-refresh" or root!=last["root_after_motion"]):
            raise ValueError("owner restoration did not reuse the dropped-lock state")
        packet.append((*[f"{v:08X}" for v in (shape, owner, active, not kind, state, cd0, GATES.index(gate), route,
                                             cd1, notified, measured)],
                       squared, radius, *centre, *root, *delta, *endpoint))
        rows.append({
            "source_inlet_visit": visit, "case": label, "shape_lock_before": bool(shape), "owner_pointer_present": bool(owner),
            "owner_active": bool(active), "owner_kind_byte": kind, "owner_state_byte": state, "gate": gate,
            "shape_lock_after": bool(retained), "route": ROUTES[route], "owner_callback": bool(notified),
            "countdown": [cd0, cd1], "life": [life0, life1], "centre": centre, "core_radius": radius,
            "squared_centre_distance": squared if measured else None,
            "exact_clearance": distance-expected_radius if distance is not None and measured else None,
            "root_before_motion": root, "displacement": delta, "root_after_motion": endpoint,
        })
    return rows


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-60 lock-loss output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    prior = s.read_metadata(s.MAPS/PARENT, PARENT_SHA256)
    text = s.fixture_report(fixture, dol, module, ("--type60-lock-loss",), flight.live.payload(afs))
    packet = []
    rows = decode(text, prior, packet)
    result = run([native.resolve(strict=True), "--source"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(row)+"\n" for row in packet))
    if (result.returncode or result.stderr
            or result.stdout!="Carrier aim: 16 controls, nine clears, five refreshes PASS\n"):
        raise ValueError("portable carrier lock-loss control did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type60-lock-loss", "revision": 1, "prior_flight_sha256": PARENT_SHA256,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest(),
            "stage": "st42", "live_key": 0, "aim_descriptor": 7, "stop_clearance": d.bits(50),
            "cases": rows,
        }, expanded=("cases",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
