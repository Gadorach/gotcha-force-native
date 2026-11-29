"""Qualify an opt-in authored size carrier in the installed native duel."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import native_posed_size_ledge as posed

s = posed.s
PRIOR = "83a3bcd81074c42a027724bf7d47704d520203e6ef963758df5e6c6b0b4e23d6"


def export(afs, root, art, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("installed size carrier output already exists")
    prior = s.read_metadata(s.MAPS/"gg4e08-native-posed-size-ledge.json", PRIOR)
    actors = posed.installed_inputs(root)
    grid = posed.short.stage_inputs(afs)[446][0]
    if actors!=prior["actors"] or sha256(grid).hexdigest()!=prior["primary_grid_sha256"]:
        raise ValueError("installed carrier does not share the qualified legacy receivers and stage")
    exe, borgs, stage = (p.resolve(strict=True) for p in (native, root, art))
    reports = []
    for mode in ("--posed-ledge", "--carrier-ledge"):
        result = run([exe, mode, borgs, stage], input=grid, capture_output=True, timeout=45)
        if result.returncode or result.stderr or len(result.stdout)>4096:
            raise ValueError("installed carrier comparison failed: "+result.stderr.decode("utf-8", "replace").strip())
        reports.append(result.stdout)
    if sha256(reports[0]).hexdigest()!=prior["native_report_sha256"]:
        raise ValueError("the legacy size path changed without the opt-in row")
    rows, geometry = posed.decode(reports[1].decode("ascii"), powered=True)
    for row, old in zip(rows, prior["cases"], strict=True):
        for field in ("crossing_visit", "entering_root_y", "entering_xz", "accepted_xz", "used_limit", "first_lower_ground_visit"):
            if row[field]!=old[field]:
                raise ValueError("the authored carrier changed the installed approach or support decision")
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-native-authored-size-carrier", "revision": 1, "prior_posed_size_ledge_sha256": PRIOR,
            "actors": actors, "primary_stage_member": 446, "primary_grid_sha256": prior["primary_grid_sha256"],
            "secondary_grids_used": False, "legacy_report_sha256": prior["native_report_sha256"],
            "powered_report_sha256": sha256(reports[1]).hexdigest(),
            "carrier": {"lane": "sphere-sweep-v1", "initial_speed": 15, "max_speed": 45, "gain": 5, "turn_degrees": 3,
                        "refresh_period": 2, "stop_clearance": 50, "closed_slot_visits": 3, "lifetime": 30,
                        "local_clip": [4, 1], "release_frame": 18, "socket": 7, "offset": [-10, 0, 90],
                        "radius": 50, "geometry": geometry},
            "cases": rows,
        }, expanded=("actors", "cases")))
    print(f"Installed native size carrier: contact on {rows[1]['contact_visit']}, "
          f"slot return on {geometry['closed_slot_return_visit']}, legacy report unchanged")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("afs", "root", "art", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
