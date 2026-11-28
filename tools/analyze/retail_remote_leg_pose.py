"""Compare the shared leg solver to the actual paid Remote second-world pose."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
from subprocess import run

from tools.analyze import retail_remote_ground_spring as spring

s, idle, geometry, receivers = spring.s, spring.idle, spring.geometry, spring.receivers
SPRING = "gg4e08-remote-ground-spring.json"
PRIOR = {**spring.PRIOR, SPRING: "b229c2da78b29d14abb595166c9487b2a978ba71870bae6a863aa4b897e06811"}
VALUES = geometry.values


def verify_source(image):
    idle.verify_source(image)
    s.verify_text(image, (
        (0x80046914, 700, "f794718b565c7444fe476be643a4197ee99f44ff47f5d775696a176f10249ebc"),
        (0x80047368, 1252, "64365eb011b470b5c2abddcc606e4fe28fe8ac37b6f9f28be76af21bbde278e2"),
        (0x8004784C, 184, "fb82e0b8d8e11f40b382a11097e861b4e3256a0a64406b1af1001f80fb77e0c2"),
    ))
    for site, target in ((0x80046CE0, 0x80046914), (0x800469C4, 0x80047368), (0x80046A80, 0x8004784C),
                         (0x800478C8, 0x8003DE80), (0x800478E4, 0x80045918)):
        s.link(image, site, target)


def read_cases(text, prior, descriptors, image):
    old, legs = idle.split(text, "leg-", 90_000)
    spring_rows, neutral, paid = spring.sources(old, prior, descriptors, image)
    held = [spring.spring_cases(spring_rows, p, descriptors) for p in paid]
    spring_rows.done()
    if held != prior[SPRING]["source_cases"]:
        raise ValueError("leg comparison changed the prior admitted spring views")
    _, matrices = idle.split("\n".join(row for row in old.splitlines() if row.startswith("ground-spring-matrix:")),
                             "ground-spring-matrix:", 32_000)
    cases = []
    for p, h in zip(paid, held, strict=True):
        n = p["press_visit"]
        first, final, _ = [[matrices.take("ground-spring-matrix", (n, pass_, bone), 12) for bone in range(20)]
                           for pass_ in range(3)]
        for i, hip in enumerate((14, 17)):
            foot = hip+2
            words = legs.take("leg-inlet", (n, hip), 20)
            axes, target, normal, local = words[:5], words[5:8], words[8:11], words[11:]
            if (not all(a in ("-3", "-2", "-1", "1", "2", "3") for a in axes)
                    or normal != ["00000000", "3F800000", "00000000"]
                    or target != [h["foot_inputs"][i]["first_world_point_bits"][0], h["foot_clearance_bits"],
                                  h["foot_inputs"][i]["first_world_point_bits"][2]]):
                raise ValueError("leg axis or target is not the joined original inlet")
            VALUES(local)
            inputs = [*axes, *target, *normal, *local, *final[13], *(v for m in first[hip:hip+3] for v in m)]
            plain = legs.take("leg-unconstrained", (n, foot), 12)
            cases.append((n, hip, inputs, final[hip:hip+3], plain))
    legs.done()
    matrices.done()
    return cases, paid, neutral


def measure(expected, data, shape):
    a, b = VALUES(expected), VALUES(data)
    basis_error = max(abs(a[j]-b[j]) for j in (0, 1, 2, 4, 5, 6, 8, 9, 10))
    translation_error = math.dist(tuple(a[j] for j in (3, 7, 11)), tuple(b[j] for j in (3, 7, 11)))
    result = {"basis_max_error": f"{basis_error:.9f}", "translation_error": f"{translation_error:.9f}"}
    if shape is not None:
        centre, extent = VALUES(shape["local_center_bits"]), VALUES(shape["local_extent_bits"])
        points = [tuple(x+sign*y for x, y in zip(centre, extent, strict=True)) for sign in (-1, 1)]
        errors = [math.dist(geometry.transform(a, point), geometry.transform(b, point)) for point in points]
        result["capsule_projection"] = {"descriptor": shape["descriptor"],
                                        "endpoint_errors": [f"{e:.9f}" for e in errors]}
    return result


def compare(cases, report, prefix, *, direct):
    out = []
    for visit, hip, inputs, expected, plain in cases:
        result = {"press_visit": visit, "hip": hip, "foot": hip+2, "matrices": []}
        if direct:
            words = report.take("native-leg-chain", (visit, hip), 8)
            VALUES(words)
            result.update(axes=list(map(int, inputs[:5])), target_bits=inputs[5:8], chain_metrics_bits=words)
            if inputs[:5] != ["-2", "3", "1", "2", "3"]:
                raise ValueError("installed leg probe needs the qualified five signed axes")
            delta = max(abs(a-b) for a, b in zip(VALUES(expected[2]), VALUES(plain), strict=True))
            result["foot_constraint_matrix_delta"] = f"{delta:.9f}"
        for i, src in enumerate(expected):
            bone = hip+i
            data = report.take(f"{prefix}-leg-matrix", (visit, bone), 12)
            result["matrices"].append((bone, src, data))
        out.append(result)
    report.done()
    return out


def compare_direct(cases, native):
    supplied = "\n".join(" ".join(row[2]) for row in cases)+"\n"
    proc = run([native, "--remote-leg-pose"], input=supplied, capture_output=True, text=True, timeout=20)
    if proc.returncode or proc.stderr:
        raise ValueError("shared leg-pose probe failed: "+proc.stderr.strip())
    return compare(cases, receivers.Report(proc.stdout, 10_000), "native", direct=True)


def summarize(direct, installed, descriptors):
    caps = {r["matrix_selector"]: r for r in descriptors if r["borg"] == "gg4e08:0107" and r["descriptor"] in (4, 5)}
    if set(caps) != {15, 18} or any(r["kind"] != 2 for r in caps.values()):
        raise ValueError("leg probe receiver descriptors changed")
    for a, b in zip(direct, installed, strict=True):
        comparisons = []
        for (bone, src, numeric), (installed_bone, identical_src, installed_pose) in zip(
                a["matrices"], b["matrices"], strict=True):
            if bone != installed_bone or src != identical_src:
                raise ValueError("leg pose comparisons use different source matrices")
            m1 = measure(src, numeric, caps.get(bone))
            m2 = measure(src, installed_pose, caps.get(bone))
            for m in (m1, m2):
                if (float(m["basis_max_error"]) > .000001 or float(m["translation_error"]) > .00005
                        or max(map(float, m.get("capsule_projection", {}).get("endpoint_errors", ["0"]))) > .00005):
                    raise ValueError(f"leg numeric comparison outside bounds at visit {a['press_visit']} bone {bone}: {m}")
            comparisons.append({"bone": bone, "supplied_source": m1, "installed_warm": m2})
        a["matrices"] = comparisons
    return direct


def export(dol, afs, fixture, module, native, installed, packages, art, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote leg pose output already exists")
    dol, module, native, installed, packages, art = (
        Path(p).resolve(strict=True) for p in (dol, module, native, installed, packages, art))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    source = s.fixture_report(fixture, dol, module, ("--world-remote-leg-pose",), payload)
    cases, paid, neutral = read_cases(source, prior, descriptors, image)
    before = receivers.read_packages(packages)
    if receivers.normal_rigs(payload, before) != prior[idle.basis.BINDING]["rigs"]:
        raise ValueError("installed leg probe needs exact normal roles")
    proc = run([installed, "--installed-leg-pose", packages, art], capture_output=True, text=True, timeout=45)
    if proc.returncode or proc.stderr or receivers.read_packages(packages) != before:
        raise ValueError("installed leg probe refused or changed an input: "+proc.stderr.strip())
    old, report = idle.basis.split(proc.stdout, "installed-leg-", 24_000)
    baseline = spring.installed(old, prior, neutral, paid, prior[SPRING]["source_cases"])
    if baseline != prior[SPRING]["installed_projection"]:
        raise ValueError("installed leg probe changed the spring-only and real marker controls")
    results = summarize(compare_direct(cases, native), compare(cases, report, "installed", direct=False), descriptors)
    blob = s.encode({
        "kind": "gf-retail-remote-leg-pose", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "compared_legs": results,
        "notes": [
            "Direct original chain and foot-constraint replay matches all 12 leg matrices from the staged second-world and paid initializer. The look pass leaves those matrices unchanged.",
            "Clearing only constraint count keeps both original solved knees, but changes the terminal foot matrices. Remote's two leg receiver capsules use the knees.",
            "The installed diagnostic recomputes the feet and spring from the installed neutral clip and supplied flat floor, then uses the shared numeric leg kernels. It starts velocity at zero one period before the comparison.",
            "Capsule endpoints are projections at paid pose inlets, not receiver publications or hit outcomes. No runtime or content binding is implied.",
        ],
    }, expanded=("compared_legs",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    return {"sha256": sha256(blob).hexdigest(), "legs": len(results)}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "installed", "packages", "art", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.native, args.installed, args.packages,
                            args.art, args.output), sort_keys=True))
