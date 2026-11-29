"""Join actual native pre-pair and late look poses to qualified source cuts."""
from argparse import ArgumentParser
from collections import Counter
from hashlib import sha256
import json
import math
from pathlib import Path
from subprocess import run

import placement_terminal_sequence_smoke as native
from tools.analyze import retail_remote_look_inlets as inlets

carry, geometry, s = inlets.carry, inlets.geometry, inlets.s
PINS = {
    **inlets.PRIOR,
    **{f"gg4e08-remote-{name}.json": digest for name, digest in native.PINS.items()},
    "gg4e08-remote-look-inlets.json": "388de3339be9d6a819d3f51b7303eb462c717d908f65884d86db4f2f4558ea8e",
}
CUTS = (2, 3, 8, 19)
JOINTS = (0, 1, 3, 12)
LATE = {(t, i, 1) for t, (i, _) in carry.HITS.items()}
KEYS = sorted({(t, i, 0) for t in CUTS for i in range(3)} | LATE)
ARMS = ("native", "source-target", "source-heading", "source-matrices", "source-cache-inlet", "source-tail-reset")
ZERO = ("0000", "0000")
values, angle, bits = geometry.values, carry.angle, geometry.bits


def words_by_key(rows, width):
    out = {}
    for row in rows:
        key = tuple(map(int, row[:width]))
        if key in out:
            raise ValueError("repeated native look observation")
        out[key] = tuple(row[width:])
    return out


def signed_delta(a, b):
    return max(abs(carry.wrap(angle(x)-angle(y))) for x, y in zip(a, b, strict=True))


def fmt(x):
    return f"{x:.9f}"


def source_cuts(image, fixture, dol, module, payload, descriptors, prior):
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-look-inlets",), payload)
    lines = trace.splitlines()
    pinned = prior["gg4e08-remote-look-inlets.json"]
    inlet_text = "\n".join(row for row in lines if row.startswith("remote-look-inlet-"))
    if sha256(inlet_text.encode("ascii")).hexdigest() != pinned["source_inlet_sha256"]:
        raise ValueError("source look matrices or targets differ from their qualified trace")
    inlets.decode(trace, prior, descriptors, carry.angle_row(payload), inlets.verify_source(image))
    stage_trace = s.fixture_report(fixture, dol, module, ("--world-remote-pose-stages",), payload)
    published, _, meta, worlds, _ = carry.stages.decode(stage_trace, prior, descriptors)
    for observed, row in zip(meta, prior[carry.STAGES]["poses"], strict=True):
        if any(row[k] != v for k, v in observed.items()):
            raise ValueError("source staged pose inlet changed")
    targets = inlets.keyed(lines, "remote-look-inlet-target", 2)
    matrices = inlets.keyed(lines, "remote-look-inlet-world", 3)
    tails = inlets.keyed(lines, "remote-look-result", 3)
    inputs = inlets.keyed(lines, "remote-look-writer-input", 3)
    post = inlets.keyed(lines, "remote-post-hit", 3)
    source = {}
    for t, i, late in KEYS:
        arm = 4 if late else 0
        result = tails[t, i, arm]
        world = matrices[t, i, arm]
        bones = {3: world[:12], 12: world[12:]}
        if late:
            after = post[t, i, 2]
            if after[16:19] != ["0000", result[0], "0000"] or after[2:5] != inputs[t, i, late][3:6]:
                raise ValueError("source late cut left the qualified body-yaw route")
            neutral = bones[12]  # the previously qualified accepted-hit reset
        else:
            regular = worlds[t, i][2]
            if regular[3] != bones[3] or regular[12] != bones[12]:
                raise ValueError("ordinary source tail did not read the matrices used by receivers")
            bones.update({j: regular[j] for j in (0, 1)})
            neutral = worlds[t, i][4][12]
        source[t, i, late] = {"yaw": result[0], "root": inputs[t, i, late][3:6], "bones": bones,
                              "neutral": neutral, "target_seat": int(targets[t, i][1]),
                              "target": targets[t, i][3:6], "row": inputs[t, i, late][9:],
                              "applied": tuple(result[6:8]), "completed": result[9:11],
                              "tail_reset_bit": int(result[3], 16)&0x01000000}
    return source, targets, published


def live_cuts(rows):
    poses = words_by_key(rows["look-cut"], 3)
    if set(poses) != set(KEYS):
        raise ValueError("native pre-pair and late look coverage changed")
    out = {}
    for k, row in poses.items():
        if len(row) != 49:
            raise ValueError("native look matrix extent")
        bones = {j: row[1+12*n:13+12*n] for n, j in enumerate(JOINTS)}
        out[k] = {"yaw": row[0], "root": bones[0][3::4], "bones": bones}
    return out


def native_cache(rows, previous_targets, original):
    state = words_by_key(rows["look-state"], 2)
    if set(state) != set(previous_targets):
        raise ValueError("native prepared target visit coverage changed")
    old = {(c["visit_from_x"], c["seat"]): c for c in original["ordinary_publishers"]}
    totals = Counter()
    out = {}
    for k, row in sorted(state.items()):
        target, damped, hit, aimed = map(int, row[:4])
        if len(row) != 15 or target not in (0, 1, 2) or {damped, hit, aimed}-{0, 1}:
            raise ValueError("native look state outside witnessed bounds")
        if bool(hit) != ((*k, 1) in LATE):
            raise ValueError("native look reset visit changed")
        previous, inlet, applied, completed, centre = row[4:6], row[6:8], row[8:10], row[10:12], row[12:]
        source = old[k]
        if k[0] > 1 and previous != out[k[0]-1, k[1]]["completed"]:
            raise ValueError("native cache failed to carry its actual prior completion")
        if applied != (ZERO if hit else inlet):
            raise ValueError("native current view applied a different cache")
        other = source["prefix_damped"]
        same_previous = carry.signed_words([carry.scaled(angle(v), geometry.f32(carry.PREFIX_BASE) if other else 1.)
                                            for v in previous])
        delta = signed_delta(same_previous, inlet)
        target_changed = target != int(previous_targets[k][1])
        totals["target_seat_differences"] += target_changed
        totals["prefix_gate_differences"] += bool(damped) != other
        totals["prefix_gate_changed_angle"] += delta != 0
        out[k] = {"target_seat": target, "target": centre, "applied": applied, "inlet": inlet, "completed": completed,
                  "aimed": aimed, "damped": bool(damped), "source_damped": other, "gate_only_word_delta": delta}
    return out, totals


def rotation(axis, word):
    radians = geometry.rounded(angle(word)*geometry.f32("38C90FDB"))
    c, s = math.cos(radians), math.sin(radians)
    return ((1, 0, 0), (0, c, -s), (0, s, c)) if axis == "x" else ((c, 0, s), (0, 1, 0), (-s, 0, c))


def mm(a, b):
    return tuple(tuple(sum(x*y for x, y in zip(row, col, strict=True)) for col in zip(*b)) for row in a)


def matrix(word_rows):
    words = values(word_rows)
    return tuple(words[i:i+4] for i in (0, 4, 8))


def basis_delta(a, b):
    return max(abs(a[i][j]-b[i][j]) for i in range(3) for j in range(3))


def translation(a):
    return tuple(row[3] for row in a)


def rotated_cache(neutral, xy):
    # Compare only observed unit-scale bases. Validate ordinary native
    # and source recomposition before making any angle substitution.
    m = matrix(neutral)
    xyz = tuple(row[:3] for row in m)
    if any(abs(math.hypot(*col)-1) > .00005 for col in zip(*xyz)):
        raise ValueError("look basis substitution requires unit-scale joints")
    xy_basis = mm(xyz, mm(rotation("y", xy[1]), rotation("x", xy[0])))
    return tuple((*v, m[i][3]) for i, v in enumerate(xy_basis))


def relative(m, yaw, root):
    root = values(root)
    return mm(tuple(zip(*rotation("y", yaw))), tuple((*row[:3], row[3]-root[i]) for i, row in enumerate(m)))


def pose_errors(live, clear, original, inlet):
    if live["root"] != clear["root"] or live["yaw"] != clear["yaw"]:
        raise ValueError("look changed root or body heading")
    for sample in (live, original):
        # The source late body-angle words are qualified separately above.
        if 0 in sample["bones"] and basis_delta(matrix(sample["bones"][0]), rotation("y", sample["yaw"])) > .0001:
            raise ValueError("look cut root basis is not the observed yaw-only basis")
    a, b = matrix(live["bones"][12]), matrix(original["bones"][12])
    c = rotated_cache(clear["bones"][12], inlet)
    d = rotated_cache(original["neutral"], original["applied"])
    if max(basis_delta(a, c), basis_delta(b, d)) > .00001 or translation(a) != translation(c) or translation(b) != translation(d):
        raise ValueError("look cache could not be isolated at the selected joint")
    substituted = rotated_cache(clear["bones"][12], original["applied"])
    rel = relative(substituted, live["yaw"], live["root"])
    source_rel = relative(b, original["yaw"], original["root"])
    ref_native, ref_source = matrix(live["bones"][3]), matrix(original["bones"][3])
    result = {
        "actor_root_error": fmt(math.dist(values(live["root"]), values(original["root"]))),
        "body_yaw_delta_words": signed_delta((live["yaw"],), (original["yaw"],)),
        "joint3_translation_error": fmt(math.dist(translation(ref_native), translation(ref_source))),
        "joint12_translation_error": fmt(math.dist(translation(a), translation(b))),
        "joint12_basis_error": fmt(basis_delta(a, b)),
        "joint12_basis_error_with_source_cache": fmt(basis_delta(substituted, b)),
        "joint12_basis_error_with_source_cache_yaw_removed": fmt(basis_delta(rel, source_rel)),
        "joint12_relative_translation_error_yaw_removed": fmt(math.dist(translation(rel), translation(source_rel))),
    }
    if 1 in original["bones"]:
        result["joint1_height_error"] = fmt(abs(geometry.f32(live["bones"][1][7])-geometry.f32(original["bones"][1][7])))
    return result


def tail_packet(live, original, state, prior, arm):
    # Each counterfactual changes ONE passed tail input, never an actor
    # or the matrices used to admit a hit. "source-cache" only changes
    # the pending write, not the already constructed frame.
    zfill = lambda value: value.zfill(8)
    target = original["target"] if arm == "source-target" else state["target"]
    yaw = original["yaw"] if arm == "source-heading" else live["yaw"]
    pose = original if arm == "source-matrices" else live
    inlet = original["applied"] if arm == "source-cache-inlet" else prior
    behavior = original["tail_reset_bit"] if arm == "source-tail-reset" else 0
    return ["00000001", "00000000", "00000000", f"{behavior:08X}", "00000001", zfill(yaw), *map(zfill, inlet),
            *live["root"], *target, *map(zfill, original["row"]), *pose["bones"][3], *pose["bones"][12]]


def tail_outputs(exe, inputs):
    proc = run([exe, "--look-inputs", str(len(inputs))], input="".join(" ".join(row)+"\n" for row in inputs),
               capture_output=True, text=True, timeout=20)
    if proc.returncode or proc.stderr or not proc.stdout.isascii() or len(proc.stdout) > 16000:
        raise ValueError("portable look tail could not compare the sampled inputs: "+proc.stderr)
    rows = proc.stdout.splitlines()
    if len(rows) != len(inputs):
        raise ValueError("portable look cut report extent")
    outputs = []
    for i, line in enumerate(rows):
        tag, index, branch, reset, aimed, *fields = line.split()
        if ((tag, int(index), len(fields)) != ("native-look-inlet:", i, 14) or branch not in ("2", "4")
                or reset not in ("0", "1") or aimed not in ("0", "1")):
            raise ValueError("portable look-cut row domain")
        outputs.append({"aimed": aimed == "1", "reset": reset == "1", "output": fields[2:4]})
    return outputs


def driven_receivers(rows, neutral, descriptors, published, current):
    live = words_by_key(rows["receiver"], 3)
    base = words_by_key(neutral["receiver"], 3)
    result = []
    for t in CUTS:
        for desc in descriptors:
            if desc["matrix_selector"] != 12:
                continue
            i, ordinal = desc["seat"], desc["registry_ordinal"]
            key = (t, i, ordinal-native.SEAT_OFFSETS[i])
            point, no_look = values(live[key]), values(base[key])
            source = values(published[t, ordinal][12:15])
            project = geometry.transform(values(current[t, i, 0]["bones"][12]), values(desc["local_center_bits"]))
            if math.dist(point, project) > .0001:
                raise ValueError("native cut did not observe the matrix that produced its real receiver")
            result.append({"visit_from_x": t, "seat": i, "descriptor": desc["descriptor"],
                           "live_error": fmt(math.dist(point, source)), "no_look_error": fmt(math.dist(no_look, source))})
    return result


def export(dol, afs, fixture, module, binary, look_probe, packages, art, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live look cut output already exists")
    dol, fixture, module, binary, look_probe, packages, art = (
        p.resolve(strict=True) for p in (dol, fixture, module, binary, look_probe, packages, art))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PINS.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    original, targets, published = source_cuts(image, fixture, dol, module, payload, descriptors, prior)
    native_prior = {key: prior[f"gg4e08-remote-{key}.json"] for key in native.PINS}
    rows = native.parse(native.trace(binary, packages, art, native_prior, origin=True, look=True, look_cuts=True))
    clean_rows = native.parse(native.trace(binary, packages, art, native_prior, origin=True, look_cuts=True))
    native.compare(rows, native_prior)
    if rows["paid"] != clean_rows["paid"] or rows["visit"] != clean_rows["visit"]:
        raise ValueError("look cut changed paid markers, movement or HP")
    state, totals = native_cache(rows, targets, prior[inlets.CARRY])
    current, clear = live_cuts(rows), live_cuts(clean_rows)
    cases, packet, actual = [], [], []
    for k in KEYS:
        t, i, late = k
        live, source, cache = current[k], original[k], state[t, i]
        applied = cache["applied"] if late else cache["inlet"]
        cases.append({
            "visit_from_x": t, "seat": i, "late": bool(late),
            "target_seats_native_source": [cache["target_seat"], source["target_seat"]],
            "target_point_error": fmt(math.dist(values(cache["target"]), values(source["target"]))),
            "prefix_damped_native_source": [cache["damped"], cache["source_damped"]],
            "prefix_gate_only_word_delta": cache["gate_only_word_delta"],
            "native_applied": applied, "source_applied": source["applied"],
            "applied_max_word_delta": signed_delta(applied, source["applied"]),
            "source_completed": source["completed"],
            "source_tail_reset": bool(source["tail_reset_bit"]),
            **pose_errors(live, clear[k], source, applied),
        })
        actual.append(None if (*k[:2], 1) in LATE and not late else cache)
        for arm in ARMS:
            packet.append(tail_packet(live, source, cache, applied, arm))
    changed, gates = Counter(), Counter()
    tails = tail_outputs(look_probe, packet)
    for n, case in enumerate(cases):
        variants = tails[n*len(ARMS):(n+1)*len(ARMS)]
        if any(v["reset"] for v in variants[:-1]) or variants[-1]["reset"] != case["source_tail_reset"]:
            raise ValueError("the supplied tail reset must remain independent of the view hit reset")
        observed = actual[n]
        if observed and (tuple(variants[0]["output"]) != observed["completed"] or variants[0]["aimed"] != bool(observed["aimed"])):
            raise ValueError("same native inputs did not reproduce the committed tail")
        for arm, item in zip(ARMS[1:], variants[1:], strict=True):
            changed[arm] += item["output"] != variants[0]["output"]
            gates[arm] += item["aimed"] != variants[0]["aimed"]
        case["tail_counterfactuals"] = variants
    result = {
        "kind": "gf-native-remote-look-cuts", "revision": 1, "prior_receipts": PINS,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
        "target_prefix_visits": len(state), **totals,
        "tail_arm_order": ARMS, "changed_tail_outputs": changed, "changed_heading_gate": gates,
        "committed_tail_matches": sum(item is not None for item in actual),
        "driven_receivers": driven_receivers(rows, clean_rows, descriptors, published, current),
        "cases": cases,
    }
    with output.open("xb") as stream:
        stream.write(s.encode(result, expanded=("cases",)))
    print(json.dumps({**totals, "changed_tail_outputs": changed, "changed_heading_gate": gates}, sort_keys=True))


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "binary", "look_probe", "packages", "art", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
