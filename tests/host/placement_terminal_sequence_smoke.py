"""Join an installed flat-stage terminal sequence to pinned source observations."""
from argparse import ArgumentParser
from collections import defaultdict
from math import dist
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.analyze.retail_remote_area_geometry import bits, f32, policy, rounded, s, values


BORGS = ("000a", "0107", "0807")
FIRST_B_PAYMENT = 118
BEFORE_X = 123
SEAT_OFFSETS = (0, 9, 18)
PINS = {
    "area-geometry": "d9cf3ce1f4c374ed962aa6143d4ad4b9b22fcb5c49dd6590aa0c12f9722470f5",
    "area-cascade": "af460b0f739a63496f5a91a0ebbb4d78d840dd70eb14d35ad6065cf9c84c07f5",
    "area-damage": "699b9cac52ceac05664be6f8170b33a1260491f3a17a5685d8de4ba31e3f0960",
    "post-hit": "506d3ee1b7d562675bc177dc61e3ec7e4b7b1e468edf98865b42a1f9c2aa7cd8",
    "area-policy": "306aec75b93b86738fb13d84988e172999cb38743e7964c5b76bdd03b05dc4af",
    "area-reaction": "0103367a253f01307f75f043e87a44ab302a6f266ef6d39c7da88a1e72bf9f37",
    "broad-history": "1f7b18d9fe2934ca0443e78bca60eab77c18ddb8fab2dd669938f56fb43af5b3",
}


def decimal(word):
    return format(f32(word), ".9g")


def receiver_row(descriptor):
    bone = descriptor["matrix_selector"]
    centre = descriptor["local_center_bits"]
    radius = decimal(descriptor["local_radius_bits"])
    if bone == 128:
        key, fields = "root-sphere", ["0", *map(decimal, centre)]
    elif descriptor["kind"] == 2:
        c, e = values(centre), values(descriptor["local_extent_bits"])
        key, fields = "capsule", [str(bone), *(f"{a+sign*b:.9g}" for sign in (-1, 1)
                                               for a, b in zip(c, e, strict=True))]
    else:
        key, fields = "sphere", [str(bone), *map(decimal, centre)]
    # This is the native present-pose broad bound, not the source's
    # displacement-dependent broad field.
    return f"area-receiver-{key}="+"|".join([*fields, radius, "0"])


def damage_rows(cls, author):
    # One observed bank, with the observed factors at the exercised
    # indices. This witness does not recover the other table cells.
    rows = []
    for bank in (0, 1):
        for role in ("receive", "credit") if author else ("receive",):
            rank, setting = ("1.15", cls) if role == "receive" else ("0.85", "1.02")
            if bank != 0:
                rank = setting = "1"
            rows.append(f"damage-{role}={bank}|{setting}|{rank}")
            for name, count, factor in (("rank", 8, rank), ("setting", 32, setting),
                                        ("hp", 32, "1"), ("force", 32, "1")):
                rows.append(f"damage-{role}-{name}={bank}|"+"|".join([factor]+["1"]*(count-1)))
    return rows


def install(packages, dest, source, flight, retain, origin, look, *, turn_durations=None):
    for seat, model in enumerate(BORGS):
        folder = dest / f"gg4e08-{model}"
        copytree(packages / folder.name, folder)
        profile = folder / "gameplay.txt"
        body = profile.read_text(encoding="ascii")
        # Ground-pose refuses the legacy socket, and this scenario uses
        # indexed damage. No input invokes Sasuke's authored B here.
        if seat == 0:
            body = "\n".join(line for line in body.splitlines()
                             if not line.startswith(("origin=", "damage-side=", "damage-vs=")))
        spring = ("11.69|40", "15.86|40", "8.53|50")[seat]
        rows = ["idle-wrap=end-exclusive", f"ground-pose=flat-legs-v1|{spring}|10",
                "ground-leg=14|15|16|-2|3|1|2|3", "ground-leg=17|18|19|-2|3|1|2|3"]
        rows += [receiver_row(d) for d in source["area-geometry"]["receiver_descriptors_in_registry_order"]
                 if d["seat"] == seat]
        if look:
            rows += ["pose-look-tail=carry-v1|12|3|20480|-20480|-8192|8192|14336|-14336|-8192|2048",
                     f"pose-look-anchor={(5, 6, 0)[seat]}"]
        if turn_durations is not None:
            # Authored witness only; do not use the original per-visit rate trace.
            rows += [f"area-reaction-heading=sector-turn-v1|{turn_durations[seat]}|1.5"]
        rows += damage_rows("0.88" if seat == 2 else "0.9", seat == 1)
        if seat == 1:
            assert "placement-command=x|placement-stock|parent|first-placed-v1" in body.splitlines()
            rows += ["placement-flight=parent|speed-first-bob-v1|0.1|0|384|40|150|0.125",
                     "placement-shape=parent|swept-sphere-v1|0.5",
                     "placement-terminal-area-scaled=parent|command-or-area-destroyed|310|0.01|0.1|1.25|16|20",
                     "placement-terminal-area-tail=parent|33", "placement-terminal-area-hit=parent|owned|20",
                     "placement-terminal-area-friendly=parent|20|20", "placement-terminal-area-body=parent|pose-v1",
                     "placement-terminal-area-amount=parent|ordered-v1|1|tier-exempt|quarter"]
            if flight:
                if origin:
                    yaw, pitch = source["area-reaction"]["yaw_pitch_offsets"]
                    aim = f"above-floor-origin-v1|40|{yaw}|{pitch}"
                else:
                    aim = "above-floor-v1|40|45"
                rows += [f"placement-terminal-area-reaction=parent|{aim}|0.1|1.2|80"]
                if retain:
                    rows += ["placement-terminal-area-reaction-pose=parent|retained-local-v1|33"]
        if seat == 2:
            rows += ["idle-joint-translation-scale=0:0|1|0.92300928"]
        profile.write_text(body+"\n"+"\n".join(rows)+"\n", encoding="ascii")


def trace(binary, packages, art, source, *, flight=True, retain=True, origin=False, look=False, look_cuts=False,
          turn_durations=None):
    with TemporaryDirectory(prefix="gf-terminal-sequence-", dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        dest = Path(scratch)
        install(packages, dest, source, flight, retain, origin, look, turn_durations=turn_durations)
        mode = "--installed-terminal-look-cuts" if look_cuts else "--installed-terminal-sequence"
        proc = run([binary, mode, dest, art], capture_output=True, text=True, timeout=45)
        assert proc.returncode == 0 and not proc.stderr, proc.stderr or proc.stdout
        assert proc.stdout.isascii() and len(proc.stdout) < 150_000
        return proc.stdout


def parse(text):
    rows = defaultdict(list)
    labels = {"native-sequence-"+k+":": k for k in ("paid", "event", "parent", "visit", "area", "receiver",
                                                       "look", "look-cut", "look-state")}
    for line in text.splitlines():
        label, *cells = line.split()
        assert label in labels, line
        rows[labels[label]].append(cells)
    return rows


def event_rows(rows, kind):
    return [(int(t)-BEFORE_X, int(obj), int(seat), int(value), int(src))
            for t, name, obj, seat, value, src in rows["event"] if name == kind]


def visit_rows(rows):
    return {int(t): (int(stock), tuple(map(int, cells[:3])), values(cells[3:12]), tuple(map(int, cells[12:])))
            for t, stock, *cells in rows["visit"]}


def compare(rows, source):
    geometry = source["area-geometry"]
    paid = rows["paid"]
    assert len(paid) == len(geometry["launches"])
    launch_error = 0
    for (tick, bone, *coords), retail in zip(paid, geometry["launches"], strict=True):
        assert int(tick)-FIRST_B_PAYMENT+1 == retail["visit"] and int(bone) == retail["point_slot"]
        launch_error = max(launch_error, dist(values(coords[:3]), values(retail["origin_bits"])))
        assert dist(values(coords[3:]), values(retail["direction_bits"])) < 0.000001
    parents = {(int(t)-FIRST_B_PAYMENT+1, int(obj)): (int(life), speed, position)
               for t, obj, life, speed, *position in rows["parent"]}
    for retail in geometry["parent_samples"]:
        life, speed, position = parents[retail["visit"], retail["parent_token"]]
        assert life == retail["countdown"] and speed == retail["speed_bits"]
        assert dist(values(position), values(retail["position_bits"])) < 0.00004
    assert launch_error < 0.00004
    assert [(t, value) for t, _, _, value, _ in event_rows(rows, "spend")] == [
        (r["visit"]+FIRST_B_PAYMENT-1-BEFORE_X, r["stock_after_debit"]) for r in geometry["launches"]]

    clock = source["area-policy"]["shape_clock"]
    cascade = source["area-cascade"]["cases"][0]
    second = cascade["terminal_visit"]
    assert [(t, obj, value) for t, obj, _, value, _ in event_rows(rows, "request")] == [(1, 1, 1), (second, 2, 2)]
    assert [(t, obj) for t, obj, *_ in event_rows(rows, "command")] == [(1, 1)]
    lifetime = {
        "allocate": [(1, 3), (second, 4)],
        "bind": [(1, 3), (second, 4)],
        "publish": [(clock["first_publish"], 3), (second+1, 4)],
        "close": [(clock["shape_return"], 3), (cascade["second_area_shape_return_visit"], 4)],
        "retire": [(clock["carrier_and_view_return"], 3), (cascade["second_area_cell_return_visit"], 4)],
        "parent-close": [(1, 1), (second, 2)],
        "parent-retire": [(3, 1), (cascade["sibling_cell_return_visit"], 2)],
    }
    for kind, expected in lifetime.items():
        assert [(t, obj) for t, obj, *_ in event_rows(rows, kind)] == expected, (kind, event_rows(rows, kind))
    assert [(t, obj, value) for t, obj, _, value, _ in event_rows(rows, "return")] == [
        (2, 1, 7), (cascade["sibling_return"]["visit"], 2, cascade["sibling_return"]["after"])]
    for refusal in ("area-refused", "receiver-refused", "amount-refused", "flight-refused"):
        assert not event_rows(rows, refusal), (refusal, event_rows(rows, refusal))

    areas = {(int(t), int(obj)): (int(parent), radius, centre, broad, narrow)
             for t, obj, parent, radius, *centre, broad, narrow in rows["area"]}
    assert len(areas) == len(rows["area"]) == 32
    start_roots = {3: parents[6, 1][2], 4: parents[11, 2][2]}
    for visit, _, radius in list(policy.shape_clock())[1:]:
        for token, shift in ((3, 0), (4, second-1)):
            assert areas[visit+shift, token][:3] == (token-2, radius, start_roots[token])
    masks = []
    for retail in geometry["area_samples"]:
        visit, token = retail["visit_from_x"], retail["area_token"]
        _, radius, centre, broad, narrow = areas[visit, token]
        assert radius == retail["radius_bits"] and dist(values(centre), values(retail["centre_bits"])) < 0.00004
        assert narrow == retail["geometric_narrow_mask"], (visit, token, narrow)
        masks.append((visit, token, retail["geometric_broad_mask"], broad, narrow))

    requests, hits, placed = [], [], []
    for case in source["area-damage"]["cases"]:
        visit, token, write = case["visit_from_x"], case["area_token"], case["write"]
        if case["receiver"] == "paid-sibling":
            requests.append((visit, 2, case["defender_bank_seat"], write["requested"], token))
            placed.append((visit, 2, case["defender_bank_seat"], write["removed"], token))
        else:
            requests.append((visit, token, case["actual_seat"], write["requested"], 0))
            hits.append((visit, token, case["actual_seat"], write["removed"], 0))
    assert event_rows(rows, "amount") == requests
    assert event_rows(rows, "hit") == hits
    assert event_rows(rows, "placement-hit") == placed

    visits = visit_rows(rows)
    assert set(visits) == set(range(1, cascade["second_area_cell_return_visit"]+1))
    for case in source["area-damage"]["cases"]:
        visit, seat, write = case["visit_from_x"], case["actual_seat"], case["write"]
        _, before_hp, _, before_credit = visits[visit-1]
        _, after_hp, _, after_credit = visits[visit]
        if seat is not None:
            assert (before_hp[seat], after_hp[seat]) == (write["hp_before"], write["hp_after"])
        else:
            assert before_hp == after_hp
        assert tuple(b-a for a, b in zip(before_credit, after_credit, strict=True)) == (
            write["opponent_credit"], write["ally_credit"])
    for retail in cascade["samples"]:
        stock, hp, _, credit = visits[retail["visit"]]
        assert stock == retail["stock_after_world"] and hp == tuple(retail["hp_by_seat"])
        assert credit == tuple(retail["caster_body_credit"])

    receivers = {(int(t), int(seat), int(row)): values(points[:3]) for t, seat, row, *points in rows["receiver"]}
    receiver_errors = []
    for retail in geometry["body_hits"]:
        visit, seat = retail["visit_from_x"], retail["seat"]
        row = retail["registry_ordinal"]-SEAT_OFFSETS[seat]
        receiver_errors.append(dist(receivers[visit, seat, row], values(retail["receiver_center_bits"])))
    assert max(receiver_errors) < 0.00005

    root_errors = []
    for retail in source["post-hit"]["cases"]:
        visit, seat = retail["hit_visit"], retail["seat"]
        root = slice(3*seat, 3*(seat+1))
        assert visits[visit][2][root] == visits[1][2][root]
        assert visits[visit+1][2][root][1] > 0
        root_errors.append((seat, dist(visits[visit+1][2][root], values(retail["first_air_root_bits"]))))
    assert event_rows(rows, "flight-queue") == [(t, obj, seat, 0, 0) for t, obj, seat, _, _ in hits]
    assert event_rows(rows, "flight-start") == [(t+1, obj, seat, 0, 0) for t, obj, seat, _, _ in hits]
    return launch_error, max(receiver_errors), masks, root_errors


def airborne_roots(rows, source):
    """Compare current native roots to the separately qualified unit-rate source trajectory."""
    visits = visit_rows(rows)
    deltas = []
    decel, gravity = f32("BDCCCCCD"), f32("BF99999A")
    for angles, launch in zip(source["area-reaction"]["cases"], source["post-hit"]["cases"], strict=True):
        visit, seat = launch["hit_visit"], launch["seat"]
        assert (visit, seat) == (angles["visit_from_x"], angles["seat"])
        body = slice(3*seat, 3*seat+3)
        x, y, z = values(angles["receiver_root_bits"])
        assert visits[visit][2][body] == (x, y, z)
        sin_yaw, cos_yaw, _, _ = values(launch["source_axes_bits"])
        planar, vertical = values(launch["launch_velocity_bits"])
        exact = 0
        errors = []
        for step in range(1, launch["exact_airborne_updates"]+1):
            x, y, z = rounded(x+rounded(planar*sin_yaw)), rounded(y+vertical), rounded(z+rounded(planar*cos_yaw))
            assert y > 0
            if step == 1:
                assert (x, y, z) == values(launch["first_air_root_bits"])
            actual = visits[visit+step][2][body]
            exact += tuple(map(bits, actual)) == tuple(map(bits, (x, y, z)))
            errors.append(dist(actual, (x, y, z)))
            planar, vertical = rounded(planar+decel), rounded(vertical+gravity)
        deltas.append((seat, len(errors), max(errors), exact))
    return deltas


def main():
    parser = ArgumentParser(description=__doc__)
    for arg in ("binary", "packages", "art"):
        parser.add_argument(arg, type=Path)
    opts = parser.parse_args()
    source = {name: s.read_metadata(s.MAPS / f"gg4e08-remote-{name}.json", digest) for name, digest in PINS.items()}
    binary, packages, art = (p.resolve(strict=True) for p in (opts.binary, opts.packages, opts.art))
    active = parse(trace(binary, packages, art, source))
    launch, receiver, masks, roots = compare(active, source)
    fresh = parse(trace(binary, packages, art, source, retain=False))
    assert fresh["visit"] == active["visit"] and fresh["event"] == active["event"]
    fresh_masks = {(int(t), int(obj)): row[-1] for t, obj, *row in fresh["area"]}
    assert [fresh_masks[t, token] for t, token, *_ in masks] == ["01000", "41000", "E0042", "00000"]
    still = parse(trace(binary, packages, art, source, flight=False))
    assert still["paid"] == active["paid"] and still["parent"] == active["parent"]
    assert event_rows(still, "placement-hit") == event_rows(active, "placement-hit")
    assert not event_rows(still, "flight-queue")
    assert [row for row in event_rows(still, "hit") if row[1] == 3] == event_rows(active, "hit")
    extra = [row[:4] for row in event_rows(still, "hit") if row[1] == 4]
    assert extra == [(7, 4, 1, 4), (11, 4, 2, 4), (18, 4, 0, 17)], extra
    origin = parse(trace(binary, packages, art, source, origin=True))
    _, _, origin_masks, origin_roots = compare(origin, source)
    assert origin["paid"] == active["paid"] and origin["parent"] == active["parent"]
    assert all(error > .1 for _, error in roots) and all(error == 0 for _, error in origin_roots), (roots, origin_roots)
    deltas = airborne_roots(origin, source)
    assert len(deltas) == 3 and sum(row[1] for row in deltas) == 141 and all(n == exact for _, n, _, exact in deltas), deltas
    last = max(visit_rows(origin))
    handoffs = [(case["first_nonpositive_ballistic_y_visit"], 3, case["seat"], 0, 0)
                for case in source["post-hit"]["cases"] if case["first_nonpositive_ballistic_y_visit"] <= last]
    assert event_rows(origin, "flight-end") == handoffs, event_rows(origin, "flight-end")
    history = source["broad-history"]
    current = history["arm_order"].index("settled-linearized-capsule")
    controlled = [(c["visit_from_x"], c["area_token"], c["broad_masks"][current]) for c in history["cases"]]
    for samples in (masks, origin_masks):
        assert [(visit, token, broad) for visit, token, _, broad, _ in samples] == controlled
    live_look = parse(trace(binary, packages, art, source, origin=True, look=True))
    assert len(live_look["look"]) == 1 and live_look["look"][0][0] == "3" and int(live_look["look"][0][1]) > 0
    assert live_look["paid"] == origin["paid"] and live_look["parent"] == origin["parent"]
    compare(live_look, source)
    assert live_look["visit"] == origin["visit"]
    ordinary = {int(row[2]): row[3:] for row in origin["receiver"] if row[:2] == ["2", "1"]}
    carried = {int(row[2]): row[3:] for row in live_look["receiver"] if row[:2] == ["2", "1"]}
    assert set(ordinary) == set(carried) == set(range(9))
    assert [i for i in ordinary if ordinary[i] != carried[i]] == [6]
    receiver_shift = dist(values(ordinary[6]), values(carried[6]))
    assert receiver_shift > .1
    print(f"Terminal sequence: paid max error {launch:.9f}, hit receiver max error {receiver:.9f}")
    for visit, token, original, native, narrow in masks:
        print(f"Area {token} visit {visit:2}: broad source/native={original}/{native}, "
              f"narrow={narrow} (unretained {fresh_masks[visit, token]})")
    print("Fixed-angle first airborne root deltas:", ", ".join(f"seat {seat}={error:.6f}" for seat, error in roots))
    print("Contact-origin first airborne roots: 3 exact")
    for seat, steps, error, exact in deltas:
        print(f"Contact-origin seat {seat}: {exact}/{steps} exact airborne roots, max error {error:.9f}")
    print("Native broad matches settled linearized source controls:", ", ".join(mask for _, _, mask in controlled))
    print(f"Live look: ordinary Remote joint-12 receiver shifts {receiver_shift:.6f} units; "
          "prior target, read-only queries, 3 late resets and restart PASS")
    print("Terminal sequence: ordered HP, credit, cascade and returns matched; no-flight control admitted 3 token-4 hits")


if __name__ == "__main__":
    main()
