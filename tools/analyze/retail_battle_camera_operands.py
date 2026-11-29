"""Trace ordinary camera seeds to the installer-selected normal actor record."""
import argparse
from collections import Counter
from hashlib import sha256
import math
from pathlib import Path
import struct

from tools.analyze import retail_live_dragon_air as shared
from tools.extract.retail_borg_roster import source_table

s = shared.s
INSTALLERS = "gg4e08-standalone-installers.json"
TEXT = (
    (0x8000685C, 608, "b9cd83b04a6b2bc879208bf8c0ae2d8843768157c141a7aa56c67efcd73889fc"),
    (0x800562B8, 1444, "f2cd0805aa1b4be0c29b96adf31b92c0f289b243496d863c0262909316ad7e95"),
    (0x8000BDA4, 336, "4a1f60baa37fd87e9b9bd776d5fcb4eb01e684984ee553bcbf5ce87b451ff701"),
    (0x8000C660, 696, "1b281fe2c8eb49df41eceb7e958047ac135109d66247451e4fe1eb1856bd1439"),
    (0x8000C918, 112, "962c64becc56f2aba33264c4d3714a95786a0016a7136c3c2eb8c34c48e0f104"),
    (0x8000CB8C, 564, "1ff1f3b92d8d8f19e8d3a0bb7c9e3cd74e14c25890984a744a3e7f1007fe77a7"),
    (0x8000CDC0, 360, "e00e39532d56c1dcbd6f854fdd26e7983fbcb9537107c11c183611a18da883a9"),
    (0x8000FC2C, 564, "8910f019db29dbc4fc897b0cdcbfdc3a06cc057f05c2108ae91b3cf01e90d867"),
)
TABLE = 0x802C3894
DISPATCH = (0x8000B780, 0x8000CB8C, 0x8000CDC0, 0x8000CF28, 0x8000D11C, 0x8000D318)
SEED, SPEC_FIELD, ACTOR_FIELD, WORDS = 0x8005677C, 0xB8, 0x88C, 14
CONTROLS = ("gg4e08:000a", "gg4e08:0500", "gg4e08:0615", "gg4e08:0a00", "gg4e08:0b00")


def verify_text(image):
    s.verify_text(image, TEXT)
    if struct.unpack(">6I", image.read(TABLE, 24, "data")) != DISPATCH:
        raise ValueError("ordinary camera dispatch table changed")
    for i in range(WORDS):
        # lfs from the selected spec (r4), stfs into the loaded actor (r31).
        words = struct.unpack(">2I", image.read(SEED+12*i, 8, "text"))
        if words != (0xC0040000 | (SPEC_FIELD+4*i), 0xD01F0000 | (ACTOR_FIELD+4*i)):
            raise ValueError("actor camera operand copy changed")
    s.link(image, 0x8000CDE4, 0x8000FC2C)


def recover(image, afs, installers):
    copies, controls, stats, records = {}, {}, [], Counter()
    order = sha256()
    with s.open_regular(afs) as f:
        stamp = s.archive_stamp(f)
        s.verify_archive(f)
        archive = s.RetailArchive(f)
        for row in sorted(installers["borgs"], key=lambda r: r["id"]):
            borg, rec = row["id"], row["spec_record"]
            if not 0 <= rec < 8 or borg in copies:
                raise ValueError("camera operand actor record outside the selected normal scope")
            model = int(borg[7:], 16)
            member, = struct.unpack(">I", image.read(source_table(image, 0x802D0584, model), 4))
            actor, _ = archive.member(member, model)
            spec = actor.read(0, 8*432)[0]
            if len(spec)%432 or len(spec)<(rec+1)*432:
                raise ValueError(f"camera operand spec extent: {borg}")
            offset = rec*432+SPEC_FIELD
            raw = spec[offset:offset+4*WORDS]
            values = struct.unpack(">14f", raw)
            if not all(map(math.isfinite, values)):
                raise ValueError(f"nonfinite camera operand: {borg}")
            ordinary = (values[0], values[2], values[3])
            if not 0 < ordinary[0] or not 0 < ordinary[1] <= ordinary[2]:
                raise ValueError(f"ordinary camera range changed: {borg}")
            copies[borg] = sha256(raw).hexdigest()
            order.update(struct.pack(">HB", model, rec)+raw)
            records[rec] += 1
            stats.append(ordinary)
            if borg in CONTROLS:
                controls[borg] = {"target_height": ordinary[0], "minimum_distance": ordinary[1], "maximum_distance": ordinary[2]}
        if s.archive_stamp(f) != stamp:
            raise ValueError("camera operand source archive changed while reading")
    if (len(copies), len(set(copies.values())), set(controls)) != (206, 42, set(CONTROLS)):
        raise ValueError("camera operand census no longer covers the exact normal cohort")
    return {
        "kind": "gf-retail-normal-camera-operands", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "installer_sha256": shared.PRIOR[INSTALLERS],
        "copy": {"spec_offset": SPEC_FIELD, "actor_offset": ACTOR_FIELD, "word_count": WORDS, "first_load": f"{SEED:08X}"},
        "dispatch": {"entry": "8000C918", "source_state_field": "actor+3F1", "table": f"{TABLE:08X}",
                     "entries": [f"{e:08X}" for e in DISPATCH]},
        "normal_actors": len(copies), "distinct_operand_rows": len(set(copies.values())),
        "selected_spec_records": records, "all_operand_rows_sha256": order.hexdigest(),
        "ordinary_ranges": {name: [min(r[i] for r in stats), max(r[i] for r in stats)] for i, name in enumerate(
            ("target_height", "minimum_distance", "maximum_distance"))},
        "controls": controls, "scope": "static normal actor inputs; not a scheduled camera or a native binding",
    }


def export(dol, afs, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("normal camera operand output already exists")
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_text(image)
    receipt = recover(image, afs, s.read_metadata(s.MAPS/INSTALLERS, shared.PRIOR[INSTALLERS]))
    with output.open("xb") as stream:
        stream.write(s.encode(receipt, expanded=()))
    print("Camera operands: 206 exact normal actor records, 42 distinct rows")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
