"""Qualify the narrow misses from the loaded Remote sibling's second area."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from tools.analyze import retail_capsule_pair as capsule
from tools.analyze import retail_remote_area_cascade as cascade


s = cascade.s
CASCADE = "gg4e08-remote-area-cascade.json"
CASCADE_SHA256 = "af460b0f739a63496f5a91a0ebbb4d78d840dd70eb14d35ad6065cf9c84c07f5"
MASK = "30B85"
SHIFTED_CENTER = ("C3145EAF", "43A5647C", "43A50CA1")


def verify_source(image):
    cascade.verify_source(image)
    s.verify_text(image, (*capsule.TEXT,
                         (0x80030500, 216, "7ac306d984c3e0161de2c58373ddafab7c4603b0cd4a0da50d522f84cf285169")))
    for site, target in ((0x8002C4CC, 0x8002DB58), (0x8002DCEC, 0x80039F6C),
                         (0x8002DD68, 0x80030348), (0x8002DD8C, 0x80030490),
                         (0x8002DDA8, 0x8002E2A8), (0x8002F108, 0x8003CD5C),
                         (0x8002F1D8, 0x8003D344)):
        s.link(image, site, target)
    for cell, index, entry in ((0x802CFF68, 0, 0x80030500), (0x802CFF6A, 2, 0x80030A3C)):
        if (image.read(cell, 1, "data") != bytes([index])
                or image.read(0x802CFF2C + 4*index, 4, "data") != entry.to_bytes(4, "big")):
            raise ValueError("Remote narrow sphere dispatch changed")


def decode(text, prior, joined):
    if not text.isascii() or len(text) > 16_384:
        raise ValueError("Remote narrow report extent")
    # Validate the full ordinary replay as well as its added observations.
    original, narrow = [], []
    for line in text.splitlines():
        (narrow if line.startswith("remote-narrow-") else original).append(line)
    if cascade.decode("\n".join(original), prior) != joined["cases"]:
        raise ValueError("Remote narrow replay changed the cascade comparison")
    return decode_observations("\n".join(narrow), prior, joined)


def decode_observations(text, prior, joined):
    report = cascade.Report(text)
    case = next(c for c in prior["cases"] if c["case"] == "single-parent-full-return")
    radii = [v["bound_shape_radius_bits"] for v in case["visits"] if v["shape_published"]]
    if len(radii) != 16:
        raise ValueError("Remote narrow needs the complete published radius clock")
    cases = []
    for arm in (0, 4):
        row = joined["cases"][arm]
        if not row["second_area_bound"] or row["second_area_body_hp_writes"] or row["second_area_token"] != 4:
            raise ValueError("Remote narrow no longer reviews both loaded no-hit arms")
        samples = []
        for n, radius in enumerate(radii, 7):
            report.take("remote-narrow-visit", (arm, n, radius, MASK, "00000", MASK, "00000"))
            if n == 8:
                report.take("remote-narrow-first", (arm, n, "00002", "00001", "00002"))
            if n == 19 and arm == 0:
                report.take("remote-narrow-shift", (*cascade.SECOND_ROOT, *SHIFTED_CENTER, 4, 0, 163, 17, 146))
            samples.append({"visit": n, "radius_bits": radius, "relationship_and_broad_mask": MASK,
                            "sphere_kernel_mask": "00000", "capsule_kernel_mask": MASK,
                            "narrow_accepted_mask": "00000", "hp_writes": 0})
        cases.append({"case": row["case"], "second_area_token": 4, "published_visits": samples})
    if report.pos != len(report.lines):
        raise ValueError("extra Remote narrow report rows")
    return cases


def export(dol, afs, fixture, module, output):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote narrow output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    receipt = "gg4e08-remote-area-policy.json"
    prior = s.read_metadata(s.MAPS / receipt, cascade.PRIOR[receipt])
    joined = s.read_metadata(s.MAPS / CASCADE, CASCADE_SHA256)
    payload, _ = cascade.policy.qualify_payload(image, afs)
    cases = decode(s.fixture_report(fixture, dol, module, ("--world-remote-area-narrow",), payload), prior, joined)
    raw = s.encode({
        "kind": "gf-retail-remote-area-narrow", "revision": 1,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
        "prior_receipts": {receipt: cascade.PRIOR[receipt], CASCADE: CASCADE_SHA256},
        "receiver_registry_seats": [0]*9 + [1]*9 + [2]*2,
        "mask_index": "bit i is ordinary receiver registry ordinal i, least significant bit first",
        "original_entries": {"pair_pass": "8002DB58", "relation": "8002FD7C", "broad": "80039F6C",
                             "narrow_dispatch": "80030490", "sphere": "80030500", "capsule": "80030A3C",
                             "amount": "8003CD5C", "hp_writer": "8003D344"},
        "first_area_control": {"in_each_admitted_case": True, "visit": 8, "token": 3, "seat": 0,
                               "sphere_kernel_mask": "00002", "capsule_kernel_mask": "00001",
                               "narrow_accepted_mask": "00002", "hp_requested": 17, "hp_after": 163},
        "shifted_second_area_control": {
            "case": "all-resources", "visit": 19, "token": 4, "seat": 0, "target_capsule_ordinal": 0,
            "unshifted_center_bits": list(cascade.SECOND_ROOT), "shifted_center_bits": list(SHIFTED_CENTER),
            "changed_fields": ["published sphere current center", "published sphere previous center"],
            "hp_before": 163, "hp_requested": 17, "hp_after": 146, "hp_writes": 1,
        },
        "cases": cases,
        "notes": [
            "All 251 original coordinator visits keep the earlier cascade outcomes. Between visits 7 and 22, extra observation forks replay the ordinary pair pass with the naturally published lists.",
            "All second-area relationship/broad candidates are also seen at the actual capsule kernel. Re-executing the kernel on the captured prepared operands rejects each; no sphere kernel is called for token 4.",
            "On visit 8 the first area still hits through an ordinary sphere candidate in the same pair pass. At visit 19 changing only the second area's published center and history in a discarded fork admits a hit on the already-hit Sasuke with the fresh token.",
            "This qualifies geometry for the tested loaded layout, not a universal second-area suppression rule, portable receiver binding, stage or hardware match.",
        ],
    }, expanded=("cases",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(raw)
    return {"sha256": sha256(raw).hexdigest(), "published_visits": sum(len(c["published_visits"]) for c in cases),
            "replayed_capsule_misses": sum(len(c["published_visits"]) for c in cases)*int(MASK, 16).bit_count()}


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output), sort_keys=True))
