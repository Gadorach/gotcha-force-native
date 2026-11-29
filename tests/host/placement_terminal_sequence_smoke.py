"""Join an installed flat-stage terminal sequence to pinned source observations."""
from argparse import ArgumentParser
from collections import defaultdict
from math import dist
from pathlib import Path
from shutil import copytree
from subprocess import run
from tempfile import TemporaryDirectory

from tools.analyze.retail_remote_area_geometry import f32, policy, s, values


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


def install(packages, dest, source, flight, retain):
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
                rows += ["placement-terminal-area-reaction=parent|above-floor-v1|40|45|0.1|1.2|80"]
                if retain:
                    rows += ["placement-terminal-area-reaction-pose=parent|retained-local-v1|33"]
        if seat == 2:
            rows += ["idle-joint-translation-scale=0:0|1|0.92300928"]
        profile.write_text(body+"\n"+"\n".join(rows)+"\n", encoding="ascii")


def trace(binary, packages, art, source, *, flight=True, retain=True):
    with TemporaryDirectory(prefix="gf-terminal-sequence-", dir="/tmp/opencode" if Path("/tmp/opencode").is_dir() else None) as scratch:
        dest = Path(scratch)
        install(packages, dest, source, flight, retain)
        proc = run([binary, "--installed-terminal-sequence", dest, art], capture_output=True, text=True, timeout=45)
        assert proc.returncode == 0 and not proc.stderr, proc.stderr or proc.stdout
        assert proc.stdout.isascii() and len(proc.stdout) < 150_000
        return proc.stdout


def parse(text):
    rows = defaultdict(list)
    labels = {"native-sequence-"+k+":": k for k in ("paid", "event", "parent", "visit", "area", "receiver")}
    for line in text.splitlines():
        label, *cells = line.split()
        assert label in labels, line
        rows[labels[label]].append(cells)
    return rows


def event_rows(rows, kind):
    return [(int(t)-BEFORE_X, int(obj), int(seat), int(value), int(src))
            for t, name, obj, seat, value, src in rows["event"] if name == kind]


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

    visits = {int(t): (int(stock), tuple(map(int, cells[:3])), values(cells[3:12]), tuple(map(int, cells[12:])))
              for t, stock, *cells in rows["visit"]}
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
    print(f"Terminal sequence: paid max error {launch:.9f}, hit receiver max error {receiver:.9f}")
    for visit, token, original, native, narrow in masks:
        print(f"Area {token} visit {visit:2}: broad source/native={original}/{native}, "
              f"narrow={narrow} (unretained {fresh_masks[visit, token]})")
    print("First airborne root deltas:", ", ".join(f"seat {seat}={error:.6f}" for seat, error in roots))
    print("Terminal sequence: ordered HP, credit, cascade and returns matched; no-flight control admitted 3 token-4 hits")


if __name__ == "__main__":
    main()
