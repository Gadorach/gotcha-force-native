"""Verify the other six normal type-4 wing pairs and Cosmic's live token refresh."""
import argparse
from pathlib import Path

from tools.analyze import retail_dragon_air_cohort as cohort, retail_live_dragon_fall as fall
from tools.analyze.retail_live_dragon_fall import ExpectedHit, Route, ShapeBank

air, s = cohort.air, cohort.s
PRIOR = {**cohort.PRIOR,
         "gg4e08-dragon-air-cohort.json": "dbfb71dc5d82c2a53fb96b16999ff01ebfd3625657c5d50bda676f3e546759bf",
         "gg4e08-live-dragon-fall.json": "94b91ad06b676cf78ca10838819f9b75e9979099ce047b7ccf72b10eabfd057b"}
CYBER = ShapeBank(6, (7, 6), 0x802FEF98, 50, 0., 140., 380., 30)
MACHINE = ShapeBank(6, (7, 6), 0x802FF040, 25, 0., 70., 190., 30)
COSMIC = ShapeBank(4, (5, 4), 0x803258C0, 50, -60., 160., 390., 38)
SPACE = ShapeBank(4, (5, 4), 0x80325950, 25, -30., 80., 195., 38)
BANKS = {"p068": CYBER, "p073": CYBER, "p074": MACHINE, "p075": MACHINE, "p069": COSMIC, "p070": SPACE}
LAYOUTS = (*fall.LAYOUTS, "wide-left", "air-right", "air-left", "air-right-grounded", "air-left-grounded")


def routes(pilot):
    first = pilot.first_fall_shape
    tokens = tuple((first+elapsed, i) for i, elapsed in enumerate((0, 1, 30, 31), 1))

    def route(layout, contact, *hits, y=air.FLOOR):
        return Route(layout, LAYOUTS[layout], first, contact, tokens, hits, y, layout in (4, 5))

    offset = route(0, 194)
    bank = BANKS[pilot.profile]
    if bank == CYBER:
        return (offset, route(1, 199, ExpectedHit(188, 7, 6, 44)),
                route(3, 199, ExpectedHit(185, 6, 6, 44), y="4120FDE8"))
    if bank == MACHINE:
        return (offset, route(1, 199, ExpectedHit(186, 7, 6, 22), y="4126A244"),
                route(2, 199, ExpectedHit(182, 6, 6, 22), y="41210608"))
    if bank == SPACE:
        return offset, route(1, 199, ExpectedHit(190, 5, 6, 22)), route(2, 199, ExpectedHit(191, 4, 6, 22))

    def cosmic(wing, body):
        return tuple(ExpectedHit(visit, wing, body, amount, token)
                     for visit, amount, token in ((185, 44, 2), (189, 35, 3), (190, 22, 4)))

    return (offset, route(4, 204, *cosmic(5, 6)), route(5, 204, *cosmic(4, 12)),
            route(6, 194, ExpectedHit(194, 5, 6, 44)), route(7, 199, ExpectedHit(193, 4, 6, 44)))


def verify_cosmic_controls(cases):
    offset, right, left, grounded_right, grounded_left = cases
    if offset["accepted_hits"]:
        raise ValueError("Cosmic offset control did not miss")
    for airborne, grounded in ((right, grounded_right), (left, grounded_left)):
        if airborne["opened_xz_receiver_then_caster"] != grounded["opened_xz_receiver_then_caster"]:
            raise ValueError("Cosmic receiver jump control changed the opening placement")
        samples = {r["visit"]: r for r in airborne["receiver_samples"]}
        if ((samples[170]["selector"], samples[170]["airborne_cache"]) != (4, 0)
                or any(samples[h["visit"]]["airborne_cache"] != 1 for h in airborne["accepted_hits"])):
            raise ValueError("Cosmic re-hit observations did not use the scheduled airborne receiver")


def export(dol, afs, fixture, module, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("normal Dragon fall cohort output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    cohort.verify_source(image, prior)
    fall.verify_contact_source(image)
    pilots = []
    for i, (pilot, payload) in enumerate(zip(cohort.PILOTS, cohort.payloads(afs), strict=True)):
        bank = BANKS[pilot.profile]
        evidence = fall.qualify_shape_bank(image, payload, pilot, bank)
        for shape in evidence["shapes"]:
            shape.update(local_y=bank.local_y, lifetime_operand=bank.duration)
        cases = []
        for route in routes(pilot):
            text = s.fixture_report(fixture, dol, module, (f"--dragon-fall-{route.name}", f"h{i}"), payload)
            cases.append(fall.decode_route(text, pilot, pilot.hp, pilot.config, pilot.costs, bank, route))
        if bank == COSMIC:
            verify_cosmic_controls(cases)
        pilots.append({"borg": pilot.borg, "profile": pilot.profile, "source": evidence, "cases": cases})
    visits = sum(len(p["cases"]) for p in pilots)*air.WINDOW
    hits = sum(len(c["accepted_hits"]) for p in pilots for c in p["cases"])
    if (visits, hits) != (5200, 18):
        raise ValueError("normal Dragon fall cohort extent changed")
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-dragon-fall-cohort", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
            "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "stage": "st42", "receiver": "gg4e08:000a",
            "observed_world_visits": visits, "accepted_hits": hits, "pilots": pilots,
        }, expanded=("pilots",)))
    print("Dragon fall cohort: 5200 visits, 18 HP calls and six offset controls")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
