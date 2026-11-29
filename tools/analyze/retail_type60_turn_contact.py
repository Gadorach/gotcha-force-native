"""Join original Patra's scheduled turns and selected contact-root writes."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_type60_flight as flight

s, d = flight.s, flight.d
PRIOR = {"gg4e08-type60-flight.json": "c5c23a672fe34d182c6254247ec39c71f9a9a07580535d362d5cbce01533d10c",
         **flight.PRIOR}
TEXT = (
    (0x8006C1C8, 364, "bf69f1a5b623461d2dfbe73d170ecfb084db4a11c2a0d8a72443bff2372c1b93"),
    (0x8002DB58, 944, "4aa097fc70080cd5b6c849d879cd20b39efebb359b80fb70b6a02c486ba38238"),
    (0x8020BA54, 36, "c7b35d4075874e063982faa1d7d086e5d5ec4d70aed2b56c619b5e440e18e1ab"),
    (0x8020BA78, 36, "5997a5a32c7df8eb2a03901039345f35a84f00b017545800218ef21bdbfaf81a"),
)
CAP = "3D567750"


def verify_source(image):
    flight.verify_source(image)
    s.verify_text(image, TEXT)
    for site, entry in ((0x8006C454, 0x8006C1C8), (0x8006C210, 0x8020BA78), (0x8006C254, 0x8020BB58),
                        (0x8006C288, 0x8023CB38), (0x8006C2AC, 0x8020BB78), (0x8006C2F8, 0x8020B408),
                        (0x8006C308, 0x8020B7FC), (0x8002DE58, 0x8020BA78), (0x8002DE80, 0x8020BA54),
                        (0x8002DE90, 0x8020BA54), (0x8002DEA0, 0x8020BA9C), (0x8002DEB0, 0x8020BA54)):
        s.link(image, site, entry)
    for address, value in ((0x8043768C, "3C8EFA35"), (0x80436F7C, "3F000000")):
        if image.read(address, 4, "data").hex().upper() != value:
            raise ValueError("original carrier angle or contact centre operand changed")


def decode(text, stage, recipes, prior, turn_packet, contact_packet):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("turn and contact report extent")
    main, extra = [], []
    for line in text.splitlines(keepends=True):
        (extra if line.startswith(("type60-turn:", "type60-contact-root:")) else main).append(line)
    if sha256("".join(main).encode("ascii")).hexdigest() != prior["source_reports"][stage]:
        raise ValueError("turn and contact sampling altered the prior flight report")
    cases = [c for c in prior["cases"] if c["stage"] == stage]
    trace = d.Report("".join(extra), sum(int(r["target_refresh"])+int(r["world_root"]!=r["root_after_motion"])
                                      for c in cases for r in c["steps"]))
    turns, contacts = [], []
    for (name, arm, release, end_visit), case in zip(recipes, cases, strict=True):
        if (name, release, end_visit) != (case["case"], case["release_visit"], case["steps"][-1]["visit"]):
            raise ValueError("turn and contact did not retain the original live scope")
        root_before = case["launch"]["root"]
        for row in case["steps"]:
            visit = row["visit"]
            if row["target_refresh"]:
                cosine, radians, *words = trace.take("type60-turn", (arm, visit), "h"*14)
                heading, target_delta, axis, direction = (words[i:i+3] for i in range(0, 12, 3))
                expected_delta = [d.bits(d.scalar(x)-d.scalar(y)) for x, y in
                                  zip(row["current_lock_centre"], root_before, strict=True)]
                if (target_delta!=expected_delta or not -1<=d.scalar(cosine)<=1
                        or not 0<d.scalar(radians)<=d.scalar(CAP)):
                    raise ValueError("the turn did not use the current shape centre and three-degree cap")
                turns.append({"stage": stage, "case": name, "visit": visit, "cosine": cosine,
                              "applied_radians": radians, "heading": heading, "target_delta": target_delta,
                              "axis": axis, "rotated_before_normalization": direction})
                turn_packet.append((cosine, radians, *words))
            if row["world_root"]!=row["root_after_motion"]:
                kind, handle, *words = trace.take("type60-contact-root", (arm, visit), "dd"+"h"*27)
                selected, sweep_end, root, centre, delta, end_after, root_after, centre_after, world = (
                    words[i:i+3] for i in range(0, 27, 3))
                if (kind!=2 or not 1<=handle<=16 or handle-1==case["lock_descriptor"]
                        or root!=row["root_after_motion"] or root!=sweep_end or selected!=world
                        or end_after!=world or root_after!=world or world!=row["world_root"]):
                    raise ValueError("the accepted swept pair lost its separate root write")
                contacts.append({"stage": stage, "case": name, "visit": visit, "swept_shape_kind": kind,
                                 "contact_receiver_descriptor": handle-1, "aim_lock_descriptor": case["lock_descriptor"],
                                 "selected_point": selected, "sweep_end_before": sweep_end, "root_before": root,
                                 "centre_before": centre, "delta": delta, "sweep_end_after": end_after,
                                 "root_after": root_after, "centre_after": centre_after, "world_root": world})
                contact_packet.append(words[:-3])
            root_before = row["world_root"]
    return turns, contacts


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-60 turn/contact output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    prior = s.read_metadata(s.MAPS/"gg4e08-type60-flight.json", PRIOR["gg4e08-type60-flight.json"])
    cases = (("st42", "--type60-turn-contact", flight.live.payload(afs), flight.ST42),
             ("st03", "--type60-ledge-turn-contact",
              flight.live.actor_payload(afs)+b"".join(flight.ledge.short.stage_inputs(afs)[446]), flight.ST03))
    turn_packet, contact_packet, turns, contacts, reports = [], [], [], [], {}
    for stage, mode, payload, recipes in cases:
        text = s.fixture_report(fixture, dol, module, (mode,), payload)
        reports[stage] = sha256(text.encode("ascii")).hexdigest()
        t, c = decode(text, stage, recipes, prior, turn_packet, contact_packet)
        turns.extend(t)
        contacts.extend(c)
    result = run([native.resolve(strict=True), "--source"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(row)+"\n" for row in turn_packet+contact_packet))
    if (result.returncode or result.stderr or
            result.stdout!="Carrier turn/contact: 11 bounded turns and 3 exact root shifts PASS\n"):
        raise ValueError("portable carrier turn/contact did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type60-turn-contact", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "source_reports": reports,
            "live_key": 0, "turn_cap_degrees": 3, "turn_cap_radians": CAP, "component_error_bound": .000002,
            "root_writer_call": "8002DE90", "centre_writer_call": "8002DEB0",
            "turns": turns, "contacts": contacts,
        }, expanded=("turns", "contacts")))
    print("Original type-60 turn/contact: 11 scheduled turns and 3 exact root shifts")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
