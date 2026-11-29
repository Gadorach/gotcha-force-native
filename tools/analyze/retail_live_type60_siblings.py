"""Compare the four live type-60 keys in the same three original layouts."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import native_size_carrier_cohort as cohort
from tools.analyze import retail_type60_turn_contact as contact

flight, s, d = contact.flight, contact.s, contact.d
live = flight.live
FLIGHT = "gg4e08-type60-flight.json"
TURN = "gg4e08-type60-turn-contact.json"
PRIOR = {
    FLIGHT: contact.PRIOR[FLIGHT],
    TURN: "d9bc043852eaf1b8c54058cec7d41b7d7ddb3f1363a9306f6748e40b8152ccd9",
    cohort.SCALE: cohort.PRIOR[cohort.SCALE],
    cohort.CAST: cohort.PRIOR[cohort.CAST],
}
# Only slot 4 differs from the common motions. The archive/specification
# identities are pinned independently of the installed authored packages.
VIEWS = {
    "0907": (178328, "9b4e1f786a75db276e2c50b0352a1c2dd075fae92dca3e072616ef7f16bcb538"),
    "0909": (186476, "43b0aa0173b3f56679e75047692c78221b264d09427954f0a988d541c9f1ea9b"),
    "090c": (186168, "235980d67384b84c95c9635a75f8a627b9b48f3987acd77c9b226d9feece11c0"),
}
KINEMATICS = ("type60-launch:", "type60-flight:", "type60-contact-root:")


def verify_source(image):
    contact.verify_source(image)
    for site in (0x80160294, 0x801B6880):
        s.link(image, site, 0x8004CD24)
    for route in live.cast.ROUTES:
        site = route.release_sites[0]
        s.link(image, site, live.cast.FACTORY)
        if image.read(site-4, 4, "text")!=bytes.fromhex(f"{0x38800000|route.key:08X}"):
            raise ValueError("live sibling release key changed")
    s.link(image, 0x8002F798, 0x80176EC0)


def payloads(afs):
    base = live.payload(afs)
    receiver = base[:sum(role[1] for role in live.PAIR[0][-1])]
    grid = base[-sum(row[0] for row in live.ledge.st42.GRIDS):]
    data = [base]
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for model, (member, hp, digest, _) in cohort.NEW.items():
            route = next(r for r in live.cast.ROUTES if r.model==int(model, 16))
            entry, actual = archive.member(member, route.model)
            if route.hp!=hp or actual!=digest or entry.entries[1]["size"]:
                raise ValueError("live sibling is not the selected normal archive member")
            size, signature = VIEWS[model]
            roles = ((0, 432, route.actor_sha256), (2, 7840, route.hit_sha256), live.PAIR[1][-1][2], (4, size, signature))
            chunks = []
            for role, size, signature in roles:
                part = entry.read(role, size)[0]
                if len(part)!=size or sha256(part).hexdigest()!=signature:
                    raise ValueError(f"live sibling source role changed: {model}/{role}")
                chunks.append(part)
            data.append(receiver+b"".join(chunks)+grid)
        if s.archive_stamp(stream)!=stamp:
            raise ValueError("sibling archive changed while reading")
    return data


def decode(text, key, goal, packet):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("live sibling report extent")
    world, kinematics, identities, legacy = [], [], [], []
    for line in text.splitlines(keepends=True):
        if line.startswith("live-size-sibling:"):
            identities.append(line)
            continue
        (kinematics if line.startswith(KINEMATICS) else world).append(line)
        if not line.startswith("type60-contact-root:"):
            legacy.append(line)
    trace = d.Report("".join(identities), 3)
    for arm, release, hit in ((0, 19, 0), (1, 30, 36), (2, 30, 41)):
        if trace.take("live-size-sibling", (key, arm), "dd")!=(release, hit):
            raise ValueError("live sibling release or contact did not join the observed bound")
    dynamics = "".join(kinematics)
    if tuple(sum(line.startswith(prefix) for line in kinematics) for prefix in KINEMATICS)!=(3, 25, 2):
        raise ValueError("live sibling launch, motion or terminal cuts are incomplete")
    return live.decode("".join(world), packet, key=key, goal=goal), dynamics, sha256("".join(legacy).encode("ascii")).hexdigest()


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live type-60 siblings output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    reference = None
    rows, packet = [], []
    for (model, key, steps), payload in zip(cohort.MODELS, payloads(afs), strict=True):
        borg = "gg4e08:"+model
        source = next(r for r in prior[cohort.CAST]["sources"] if r["borg"]==borg)
        size = next(r for r in prior[cohort.SCALE]["cases"] if r["borg"]==borg and r["case"]=="opponent-no-effect-cell")
        if (source["key"], source["socket"], source["radius"], source["raw_hp_operand"], size["queued_signed_delta"])!=(
                key, 7, 50, 0, steps):
            raise ValueError("live sibling source scope differs from detached evidence")
        text = s.fixture_report(fixture, dol, module, (f"--type60-sibling-{key}",), payload)
        cases, kinematics, earlier = decode(text, key, size["float_bits"]["target_after_scene"], packet)
        if key==0:
            if earlier!=prior[FLIGHT]["source_reports"]["st42"]:
                raise ValueError("dynamic witness changed the earlier key-0 world report")
            reference = kinematics
        elif kinematics!=reference:
            raise ValueError("a sibling does not match the live key-0 launch, motion and root cuts")
        rows.append({"caster": borg, "key": key, "signed_steps": steps, "release_site": source["release_site"],
                     "effect_selector": 1+(steps<0), "effect_variant": 1,
                     "source_report_sha256": sha256(text.encode("ascii")).hexdigest(), "cases": cases})
    table = live.lease.profile_words(image)
    result = run([native.resolve(strict=True), "--live-size-siblings"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(map(str, row))+"\n" for row in [table, *packet]))
    if result.returncode or result.stderr or result.stdout!="Live size siblings: 756 signed lease, dimension and core visits PASS\n":
        raise ValueError("portable live sibling size comparison failed: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-type60-siblings", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "stage": "st42", "matched_launches": 12, "matched_powered_visits": 100, "matched_contact_root_cuts": 8,
            "matched_size_visits": len(packet), "common_kinematics_sha256": sha256(reference.encode("ascii")).hexdigest(),
            "cases": rows,
        }, expanded=("cases",)))
    print("Four live source keys: same 12 launch, 100 motion and 8 contact cuts; 756 signed size visits matched")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
