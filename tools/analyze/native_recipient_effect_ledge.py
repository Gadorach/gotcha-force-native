"""Qualify authored recipient waves through the installed shared impact view."""
import argparse
from hashlib import sha256
from math import isfinite
from pathlib import Path
from subprocess import run

from tools.analyze import native_carrier_ledge as carrier
from tools.analyze import retail_contact_effect_source_art as effect

s, d = carrier.s, carrier.posed.d
CARRIER = "gg4e08-native-authored-size-carrier.json"
TYPE33 = "gg4e08-live-type33.json"
PRIOR = {
    CARRIER: "24c4b8ff143e8c7a1573bbf02f158e3774f0c19b707d9de085ec7d54c9f3e932",
    TYPE33: "0d5aec6b0ce8f893bfa19579f58ad253025af82f8580d97c226cd814645ebd92",
}


def decode(text, prior):
    if not text.isascii() or len(text)>4096:
        raise ValueError("recipient effect report extent")
    main, fx = [], []
    for line in text.splitlines(keepends=True):
        (fx if line.startswith("installed-recipient-effect:") else main).append(line)
    if sha256("".join(main).encode("ascii")).hexdigest()!=prior["powered_report_sha256"]:
        raise ValueError("recipient effects altered the authored carrier or support report")
    reserved, anchored, returned, first, second, *point = d.Report("".join(fx), 1).take(
        "installed-recipient-effect", (), "dddddhhh")
    if ((reserved, anchored, returned)!=(36, 37, 68) or not 1<=first<=256 or not 2<=second<=512
            or not all(isfinite(d.scalar(w)) and abs(d.scalar(w))<=7500 for w in point)):
        raise ValueError("installed effect anchor or mesh submissions changed")
    return {"reservation": reserved, "anchor_visit": anchored, "anchor": point,
            "first_wave_visit": anchored, "first_wave_draws": first, "second_wave_visit": reserved+16,
            "second_wave_draws": second, "hidden_visit": returned-1, "return_visit": returned}


def export(afs, root, art, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("installed recipient effect output already exists")
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    grid = carrier.posed.short.stage_inputs(afs)[446][0]
    slot, archive = next(effect.source_blocks(afs))
    bank = sha256(archive).hexdigest()
    expected = prior[CARRIER]
    if (slot!=1 or bank!=prior[TYPE33]["common_view_sha256"] or sha256(grid).hexdigest()!=expected["primary_grid_sha256"]
            or carrier.posed.installed_inputs(root)!=expected["actors"]):
        raise ValueError("recipient effect changed the qualified common model or installed stage/body inputs")
    exe, borgs, stage = (p.resolve(strict=True) for p in (native, root, art))
    base = run([exe, "--carrier-ledge", borgs, stage], input=grid, capture_output=True, timeout=45)
    if base.returncode or base.stderr or sha256(base.stdout).hexdigest()!=expected["powered_report_sha256"]:
        raise ValueError("recipient effect-free authored carrier changed")
    rendered = run([exe, "--recipient-effect-ledge", borgs, stage], input=grid+archive, capture_output=True, timeout=45)
    if rendered.returncode or rendered.stderr:
        raise ValueError("installed recipient effect failed: "+rendered.stderr.decode("utf-8", "replace").strip())
    row = decode(rendered.stdout.decode("ascii"), expected)
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-native-size-recipient-effect", "revision": 1, "prior_receipts": PRIOR,
            "primary_grid_sha256": expected["primary_grid_sha256"], "common_model_sha256": bank,
            "unchanged_carrier_report_sha256": expected["powered_report_sha256"],
            "effect_report_sha256": sha256(rendered.stdout).hexdigest(),
            "authored_binding": {"bone": 1, "local": [0, 20, 0], "first_record": 21, "second_record": 3,
                                 "scale_percent": 100, "delay": 15, "first_life": 15, "second_life": 15,
                                 "side": 8, "shared_records": 3},
            "installed_effect": row,
        }))
    print("Installed recipient effect: both waves submit, separate return on 68, carrier report unchanged")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("afs", "root", "art", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
