"""Compare four installed normal size-cast overlays and native lease expiry."""
import argparse
from hashlib import sha256
from math import isfinite
from pathlib import Path
from subprocess import run

from tools.analyze import native_posed_size_ledge as posed

s, d = posed.s, posed.d
CARRIER = "gg4e08-native-authored-size-carrier.json"
CAST = "gg4e08-type60-contact.json"
SCALE = "gg4e08-type60-scale.json"
PRIOR = {
    CARRIER: "24c4b8ff143e8c7a1573bbf02f158e3774f0c19b707d9de085ec7d54c9f3e932",
    CAST: "9f2a1a2a0ae13faa8b2d82a759850bc4fef14a83213fb7d4f968a1886c584b9d",
    SCALE: "c0c83f075a4da714b320714c434b70db475ade3b08883e0d081da2dd76b6d4f0",
}
MODELS = (("0902", 0, 1), ("0907", 1, -1), ("0909", 2, 2), ("090c", 3, -2))
COMMON = posed.ASSETS["0902"]
DOUBLE = "acd16b9ce08ce784f4e61f2e8abf927e49c799df6b70f7e0cf7e1f1ba685ab9e"
SHRINK_POSE = "7d53bdcf8495bebee8d762d18657a4e6a0675b600db6706c6d11f0ff67811d77"
NEW = {
    "0907": (640, 150, "a178b441d228d0410b106ec8cae06a30f7aef376d07b1d5a3cdf7f28c7765f80",
             (COMMON[0], "242543dc9110d9bd7af7587abd9f3fbbe83535a31a2600513107e84f2e08b535",
              COMMON[2], SHRINK_POSE, COMMON[4])),
    "0909": (642, 180, "fd340635aa8b6c449dab375e67d5e4d73216f7efc748348973b4ed0c456a71a8",
             (DOUBLE, "40596622c741fb475af7c940c9e933e1945473b6fca1c54f76a08498327b01ad", *COMMON[2:])),
    "090c": (645, 180, "5befd7a76ca76dde6da445d900695ce9c35660c38ed1000a1b90cadc9e4c393f",
             (DOUBLE, "d2b359d13f8a0d72d471da3cdbb2a141573f4b97b012056298b468d7b55efd30",
              COMMON[2], SHRINK_POSE, COMMON[4])),
}
ONE = d.bits(1)


def actors(afs, root, earlier):
    anchor, receiver = posed.installed_inputs(root)
    if [anchor, receiver]!=earlier["actors"]:
        raise ValueError("cohort does not share the earlier Patra and Sasuke inputs")
    installed = [anchor]
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for model, (member, hp, digest, roles) in NEW.items():
            _, actual = archive.member(member, int(model, 16))
            if actual!=digest:
                raise ValueError(f"cohort source member changed: {model}")
            identity = d.actor((int(model, 16), member, hp, digest, None))
            installed.append(posed.installed_actor(root, model, identity, roles, [4, 1, 178208]))
        if s.archive_stamp(stream)!=stamp:
            raise ValueError("cohort archive changed while reading")
    return [*installed, receiver]


def decoder(text, prior):
    report = d.Report(text, 8)
    rows = []
    older = prior[CARRIER]
    old_arm = older["cases"][1]
    for model, key, steps in MODELS:
        borg = "gg4e08:"+model
        source = next(r for r in prior[CAST]["sources"] if r["borg"]==borg)
        detached = next(r for r in prior[SCALE]["cases"] if r["borg"]==borg and r["case"]=="opponent-no-effect-cell")
        if (source["key"], source["socket"], source["radius"], source["raw_hp_operand"],
                detached["queued_signed_delta"], detached["timer_after_scene"])!=(key, 7, 50, 0, steps, 900):
            raise ValueError("cohort scope differs from detached signed-size evidence")
        values = detached["float_bits"]
        accepted = None
        for masked in (0, 1):
            release, contact, returned, refreshes, cross, lower, expiry, restored, target, applied, first_return, limit, *root = report.take(
                "installed-size-cohort", (model, masked), "d"*8+"h"*7)
            grows = steps>0 and not masked
            desired = ONE if masked else values["target_after_scene"]
            if (release!=30 or not release<contact<55 or returned!=contact+3 or not 0<refreshes<=contact-release
                    or cross!=old_arm["crossing_visit"] or lower!=(cross if grows else older["cases"][0]["first_lower_ground_visit"])
                    or (target, limit)!=(desired, d.bits(40*d.scalar(desired)))
                    or not all(isfinite(d.scalar(w)) and abs(d.scalar(w))<7500 for w in root)):
                raise ValueError(f"installed size route or support boundary changed: {model}/{masked}")
            ramps = (ONE, ONE) if masked else (values["applied_on_first_tick"], values["applied_on_expiry_tick"])
            if (applied, first_return)!=ramps:
                raise ValueError("installed first application or first expiry ramp word differs")
            valid_expiry = not expiry and not restored if masked else expiry==contact+900 and expiry<=restored<expiry+20
            if not valid_expiry:
                raise ValueError("installed lease did not keep the full world expiry and neutral return")
            contact_key = (release, contact, returned, refreshes, root)
            if masked and contact_key!=accepted:
                raise ValueError("the authored receiver mask changed this caster's stock, contact or custody")
            if model=="0902" and not masked:
                geo = older["carrier"]["geometry"]
                if contact_key!=(old_arm["paid_release_visit"], old_arm["contact_visit"], geo["closed_slot_return_visit"],
                                 geo["scheduled_refreshes"], geo["carrier_terminal_position"]):
                    raise ValueError("the cohort changed the formerly installed Patra control")
            accepted = contact_key
            rows.append({
                "caster": borg, "detached_source_key": key, "size_steps": steps,
                "case": "masked" if masked else "allowed", "paid_release_visit": release, "contact_visit": contact,
                "carrier_return_visit": returned, "scheduled_refreshes": refreshes, "terminal_root": root,
                "target_scale": target, "first_applied_scale": applied, "expiry_visit": expiry or None,
                "first_expired_scale": first_return, "neutral_return_visit": restored or None,
                "crossing_visit": cross, "used_support_limit": limit, "first_lower_ground_visit": lower,
            })
    return rows


def export(afs, root, art, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("installed size cohort output already exists")
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    models = actors(afs, root, prior[CARRIER])
    grid = posed.short.stage_inputs(afs)[446][0]
    grid_digest = sha256(grid).hexdigest()
    if grid_digest!=prior[CARRIER]["primary_grid_sha256"]:
        raise ValueError("cohort changed the qualified primary st03 floor")
    exe, borgs, stage = (p.resolve(strict=True) for p in (native, root, art))
    result = run([exe, "--size-cohort", borgs, stage], input=grid, capture_output=True, timeout=75)
    if result.returncode or result.stderr:
        raise ValueError("installed size cohort failed: "+result.stderr.decode("utf-8", "replace").strip())
    cases = decoder(result.stdout.decode("ascii"), prior)
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-native-size-carrier-cohort", "revision": 1, "prior_receipts": PRIOR, "normal_actors": models,
            "primary_stage_member": 446, "primary_grid_sha256": grid_digest,
            "native_report_sha256": sha256(result.stdout).hexdigest(), "authored_stock": {"capacity": 2, "cost": 1, "refill": 600},
            "authored_local_clip": [4, 1], "authored_marker_frame": 18, "authored_support_coefficient": 40,
            "installed_cases": cases,
        }, expanded=("normal_actors", "installed_cases")))
    print("Installed size cohort: four signed casts, four masked controls, four full native lease expiries")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("afs", "root", "art", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
