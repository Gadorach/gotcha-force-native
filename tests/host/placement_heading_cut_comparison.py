"""Compare a live authored reaction turn to the warmed terminal receiver cuts."""
from argparse import ArgumentParser
import json
from math import dist
from pathlib import Path

import placement_look_cut_comparison as look

native, geometry, s = look.native, look.geometry, look.s
HEADING = "gg4e08-remote-body-heading.json"
PINS = {**look.PINS, HEADING: "933f304406d0dd836feb64287fcf8a97dfa8cd0d2c97f578b49c6de14b981264"}


def export(dol, afs, fixture, module, binary, packages, art, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("native body-heading comparison output already exists")
    dol, fixture, module, binary, packages, art = (
        p.resolve(strict=True) for p in (dol, fixture, module, binary, packages, art))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PINS.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    original, _, published = look.source_cuts(image, fixture, dol, module, payload, descriptors, prior)
    terminal = {key: prior[f"gg4e08-remote-{key}.json"] for key in native.PINS}
    source_heading = sorted(prior[HEADING]["cases"], key=lambda c: c["seat"])
    durations = [row["seed"]["duration"] for row in source_heading]
    control, turned = [native.parse(native.trace(binary, packages, art, terminal, origin=True, look=True, look_cuts=True,
                                                turn_durations=divisors))
                       for divisors in (None, durations)]
    if any(control[key] != turned[key] for key in ("paid", "parent", "visit", "event")):
        raise ValueError("heading witness did not preserve the paid launch, motion or ordered events")
    base, live = map(look.live_cuts, (control, turned))
    cuts = []
    for key in look.KEYS:
        t, seat, late = key
        src, before, after = original[key], base[key], live[key]
        if look.values(src["root"]) != look.values(before["root"]) or before["root"] != after["root"]:
            raise ValueError("heading comparison needs the same bound root at every named cut")
        hit = source_heading[seat]["seed"]["visit"]
        if not late and t <= hit and before["yaw"] != after["yaw"]:
            raise ValueError("heading changed this actor's body before its hit")
        if look.basis_delta(look.matrix(after["bones"][0]), look.rotation("y", after["yaw"])) > .0001:
            raise ValueError("turn did not reach the actual pose root basis")
        a, b, c = (look.matrix(sample["bones"][12]) for sample in (src, before, after))
        cuts.append({"visit_from_x": t, "seat": seat, "late": bool(late),
                     "yaw_source": src["yaw"], "yaw_unturned": before["yaw"], "yaw_turned": after["yaw"],
                     "yaw_error_words": [look.signed_delta((src["yaw"],), (x["yaw"],)) for x in (before, after)],
                     "joint12_basis_error": [look.fmt(look.basis_delta(a, x)) for x in (b, c)]})
    if not any(c["yaw_unturned"] != c["yaw_turned"] for c in cuts if c["late"]):
        raise ValueError("the opt-in did not reach a late hit publication")
    receivers = look.driven_receivers(turned, control, descriptors, published, live)
    for row in receivers:
        row["unturned_error"] = row.pop("no_look_error")
        row["turned_error"] = row.pop("live_error")
    changed_masks = []
    for old, new in zip(control["area"], turned["area"], strict=True):
        if old[:-2] != new[:-2]:
            raise ValueError("heading changed the terminal area's root or clock")
        if old[-2:] != new[-2:]:
            changed_masks.append([int(old[0]), int(old[1]), old[-2:], new[-2:]])
    result = {"kind": "gf-native-remote-heading-cuts", "revision": 1, "prior_receipts": PINS,
              "authored_pose_rate": 1.5, "turn_durations": durations, "equal_run_visits": len(control["visit"]),
              "changed_area_masks": changed_masks, "driven_receivers": receivers, "cases": cuts}
    with output.open("xb") as stream:
        stream.write(s.encode(result, expanded=("cases",)))
    remote = next(row for row in receivers if (row["seat"], row["visit_from_x"]) == (1, 19))
    print(json.dumps({"changed_area_masks": len(changed_masks), "warmed_cuts": len(cuts), "remote_visit_19": remote},
                     sort_keys=True))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "binary", "packages", "art", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
