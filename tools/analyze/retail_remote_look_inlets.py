"""Join the prior target shape and exact reset leaf to the portable look tail."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_look_carry as carry

s, geometry = carry.s, carry.geometry
CARRY = "gg4e08-remote-look-carry.json"
PRIOR = {**carry.PRIOR, CARRY: "69e88fcab3c601bf21194c1a07a39796f505b2542c057ae06ffe376fb2925497"}
TEXT = (
    (0x8006AE60, 1520, "6b725b93ac0755d146b4a67fe61ec81127d98afccc77ca5c3fcd990fa199b50a"),
    (0x8006B450, 932, "cfc8c375b1bce3d53cbfe9f1d3283341bc7c8ca09ff463b1afaed3a838eca0a7"),
    (0x8006B7F4, 92, "227945853f20b8b08ef9f71c6dde02a0ea8136652eb1e4e5d034fdab962d5b12"),
    (0x8006BA60, 324, "6e6ac8ad748a9cdba5b2cb8a7a2b69c6f2594f583eac060390f60206a61fcbb3"),
    (0x8005C15C, 308, "7b0a3baa7eba6c596c2d88fe9043c3e62650d71c861d90f78e655a69f9ade00d"),
    (0x8005C080, 220, "d2799370b60714d4fc372e37753264a0652bc9b0e3320faefa4b9aaa30ecc888"),
)
BRANCH = {"skipped": 1, "damped": 2, "no-target": 3, "aimed": 4}
RESET = ((0, "00000", 0), (1, "01886", 1), (2, "00000", 0), (3, "00002", 1))


def verify_source(image):
    handlers = carry.verify_source(image)
    s.verify_text(image, TEXT)
    for site, entry in ((0x8002945C, 0x8006AE60), (0x8006AF80, 0x8006B450), (0x8006AF88, 0x8006B7F4),
                        (0x8005C488, 0x8005C694), (0x8005C6C8, 0x8005C15C), (0x8005C170, 0x8005C080)):
        s.link(image, site, entry)
    if image.read(0x802D39A4, 4, "data") != bytes.fromhex("8006BA60"):
        raise ValueError("look target mode 1 callback changed")
    if image.read(0x8005C1CC, 12, "text") != bytes.fromhex("B0A418D8B0A418D6B0A418D4"):
        raise ValueError("look reset Z/Y/X stores changed")
    return handlers


def keyed(lines, tag, n):
    rows = {}
    for line in lines:
        if not line.startswith(tag+": "):
            continue
        fields = line.split()
        key = tuple(map(int, fields[1:n+1]))
        if len(key) != n or key in rows:
            raise ValueError("missing or repeated look inlet identity")
        rows[key] = fields[n+1:]
    return rows


def decode(text, prior, descriptors, actor_data, handlers):
    if not text.isascii() or len(text) > 330_000:
        raise ValueError("look inlet report extent")
    baseline, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith("remote-look-inlet-") else baseline).append(line)
    source = prior[CARRY]
    ordinary, late, controls = carry.decode("\n".join(baseline), prior, descriptors, actor_data, handlers)
    if (ordinary, late, controls) != (source["ordinary_publishers"], source["late_hit_publishers"], source["discarded_controls"]):
        raise ValueError("look inlet trace changed the qualified carry/reset visits")

    targets = keyed(extra, "remote-look-inlet-target", 2)
    matrices = keyed(extra, "remote-look-inlet-world", 3)
    clear = keyed(extra, "remote-look-inlet-clear", 3)
    inputs = keyed(baseline, "remote-look-writer-input", 3)
    angles = keyed(baseline, "remote-look-angle", 4)
    writers = keyed(baseline, "remote-look-result", 3)
    expected = {(c["visit_from_x"], c["seat"], arm): c for arm, rows in ((0, ordinary), (4, late)) for c in rows}
    expected.update({(2, 1, arm): c for arm, c in enumerate(controls[:3], 1)})
    if (len(extra) != 132 or len(targets) != 57 or len(clear) != 12 or len(matrices) != 63
            or set(matrices) != set(expected) or set(writers) != set(expected)):
        raise ValueError("look inlet coverage")

    max_root_error, picked = 0., []
    for (visit, seat), row in sorted(targets.items()):
        mode, selected, desc = map(int, row[:3])
        point, current, root = row[3:6], row[6:9], row[9:12]
        if (mode, selected, desc) != ((1, 2, 2) if seat == 0 else (1, 0, 7)) or point != current or point == root:
            raise ValueError("look target point was not copied from the selected shape centre")
        if inputs[visit, seat, 0][6:9] != point or (
                carry.HITS.get(visit, (3,))[0] == seat and inputs[visit, seat, 1][6:9] != point):
            raise ValueError("look publisher acquired a different target point mid-visit")
        max_root_error = max(max_root_error, math.dist(carry.values(point), carry.values(root)))
        if carry.HITS.get(visit, (3,))[0] == seat:
            picked.append({"visit_from_x": visit, "seat": seat, "target_seat": selected,
                           "target_descriptor": desc, "target_centre_bits": point, "target_root_bits": root})
    for c in late:
        for arm, mask, separate in RESET:
            if clear[c["visit_from_x"], c["seat"], arm] != [mask, str(separate)]:
                raise ValueError("look cache clear/bypass changed")

    packet, outputs = [], []
    byte = lambda text: text.zfill(8)
    for visit, seat, arm in sorted(expected):
        c = expected[visit, seat, arm]
        state = inputs[visit, seat, int(arm == 4)]
        result = writers[visit, seat, arm]
        basis = matrices[visit, seat, arm]
        if len(basis) != 24 or len(state) != 17 or len(result) != 12:
            raise ValueError("look inlet field extent")
        carry.values(basis)
        packet.append([byte(state[0]), byte(state[2]), byte(result[4]), result[3], byte(result[2]), byte(result[0]),
                       *map(byte, result[6:8]), *state[3:9], *map(byte, state[9:]), *basis])
        out = {"source": c, "heading": result[1], "angles": None}
        if c["branch"] == "aimed":
            words = [angles[visit, seat, arm, j] for j in range(4)]
            out["angles"] = carry.signed_words([-carry.angle(words[0][2]), carry.angle(words[1][2]),
                                                 -carry.angle(words[2][2]), carry.angle(words[3][2])])
            out["forward"] = carry.values([words[1][0], words[0][0], words[1][1]])
            out["destination"] = carry.values([words[3][0], words[2][0], words[3][1]])
        outputs.append(out)
    return packet, outputs, picked, max_root_error


def check_portable(exe, packet, outputs):
    proc = run([exe.resolve(strict=True), "--source-look"], input="".join(" ".join(row)+"\n" for row in packet),
               capture_output=True, text=True, timeout=20)
    if proc.returncode or proc.stderr:
        raise ValueError("portable look probe refused: "+proc.stderr.strip())
    report = carry.receivers.Report(proc.stdout, 12_000)
    aimed, exact_angles, exact_cache, angle_error, cache_error = 0, 0, 0, 0, 0
    forward_error, target_error = 0., 0.
    for index, out in enumerate(outputs):
        c = out["source"]
        branch = c["branch"]
        fields = report.take("native-look-inlet", (index, BRANCH[branch], int(c["reset_before_aim"]),
                                                  int(branch in ("aimed", "no-target"))), 14)
        if branch != "skipped" and (fields[0] != out["heading"] or carry.angle(fields[1]) != c["heading_delta"]):
            raise ValueError("portable caller heading gate differs from source")
        cache_error = max(cache_error, *(abs(carry.wrap(carry.angle(a)-carry.angle(b)))
                                         for a, b in zip(fields[2:4], c["written_angles"][:2], strict=True)))
        exact_cache += fields[2:4] == c["written_angles"][:2]
        if out["angles"] is not None:
            aimed += 1
            exact_angles += fields[4:8] == out["angles"]
            angle_error = max(angle_error, *(abs(carry.wrap(carry.angle(a)-carry.angle(b)))
                                             for a, b in zip(fields[4:8], out["angles"], strict=True)))
            forward_error = max(forward_error, math.dist(carry.values(fields[8:11]), out["forward"]))
            target_error = max(target_error, math.dist(carry.values(fields[11:]), out["destination"]))
    report.done()
    if cache_error or angle_error or max(forward_error, target_error) > .001:
        raise ValueError(f"portable look divergence: angle={angle_error}, cache={cache_error}, "
                         f"forward={forward_error:.9f}, destination={target_error:.9f}")
    return {"writers": len(outputs), "aimed_writers": aimed, "exact_aim_angle_sets": exact_angles,
            "exact_cache_pairs": exact_cache, "max_aim_word_error": angle_error, "max_cache_word_error": cache_error,
            "max_forward_vector_error": f"{forward_error:.9f}", "max_destination_vector_error": f"{target_error:.9f}"}


def export(dol, afs, fixture, module, output, *, look_probe):
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote look inlet output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    handlers = verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-look-inlets",), payload)
    packet, expected, picked, root_error = decode(trace, prior, descriptors, carry.angle_row(payload), handlers)
    measured = check_portable(look_probe, packet, expected)
    blob = s.encode({
        "kind": "gf-retail-remote-look-inlets", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "target_pass": "8006AE60", "mode_one_target_writer": "8006BA60", "prior_shape_samples": 57,
        "target_on_late_hit": picked, "max_root_substitution_delta": f"{root_error:.9f}",
        "reset_leaf": "8005C15C", "reset_controls": RESET, "reset_controls_across_hits": 12,
        "source_inlet_sha256": sha256("\n".join(row for row in trace.splitlines()
                                                if row.startswith("remote-look-inlet-")).encode("ascii")).hexdigest(),
        "portable_comparison": measured,
    }, expanded=("target_on_late_hit",))
    with output.open("xb") as stream:
        stream.write(blob)
    print(json.dumps(measured, sort_keys=True))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--look-probe", type=Path, required=True)
    export(**vars(parser.parse_args()))
