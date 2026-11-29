"""Resolve the remaining normal type-3 candidates at their real installer branches."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

from tools.analyze import retail_cruise_boost_cohort as common

blue = common.blue
KIND = "gf-retail-cruise-boost-conditional"
TEST_KEY = "conditional_cruise_boost_test"
EVIDENCE = "docs/api-map/gg4e08-cruise-boost-conditional.json"
EVIDENCE_SHA256 = "f1961847d6413deb1b0c098c7476df0c086c99eda01b217a3d2bd97e9b8d5421"
API_MAP = "docs/api-map/gg4e08-borg-api-map.json"
API_MAP_SHA256 = "3cf95d15b42bf82bc3bd6552a60800c386bab9c44e83ec6e5dc7016520b5ec8a"
PRIOR = {
    common.EVIDENCE: common.EVIDENCE_SHA256,
    API_MAP: API_MAP_SHA256,
}
HEAD_INSTALLER = "e519681d5723d6bbf978abcefd32681c5261656fc7d7878b1498cfc3aaa532ab"
ICBM_INSTALLER = "d9468d72d2655a87b0ca12e22af72f53fc039636f687259fb6edcedd852170f3"
ROUTES = (
    common.Route(0x0505, 558, "1fe917b5439c48924451163cd4d4e62d6a4553a66d5cb2e4181a3e3d1a119f10",
                 "ca0c1b314b348a051a2f031fe932c8d31cb0b2da05bd768a103683be317c7ee6",
                 0x801E78C0, HEAD_INSTALLER, 0x80392570, "020303000700000000000000030404010107", 50, True,
                 refill=2000, delay=0, clock_seed=60, installer_bytes=260),
    common.Route(0x0511, 569, "b1dcaf32fe614214ff075db5ea6a15b1a898dcdc7c7f45fdeebf345c75502188",
                 "2f0f11ecc109322cc0a046be3fb35e5f60ff7fe7bc0a3fc15be4229479bed909",
                 0x801E78C0, HEAD_INSTALLER, 0x80392688, "020303000700000000000000030404010107", 50, True,
                 refill=2000, delay=0, clock_seed=60, installer_bytes=260),
    common.Route(0x061B, 593, "9b8eb3e6bd8869efdb19407ea9379f3338b938dfb2499d58b557a5bdbb5c40cc",
                 "e8a150316271d92c587661b0e4e91b47d9b4cf7fe04c09ab03f671ba30e36657",
                 0x8012AE74, "84dbf2d13eed7aa2c736afdd6b1f330f1eb1dcf1e478e1fa913fac0c3d2666cb",
                 0x803325A8, "0703070007000000000000000b141d020207", 50, True,
                 ordinal=1, records=2, installer_bytes=280, entry_clip="2:0"),
    common.Route(0x0620, 598, "b7cec7177c6d7a8ee0da7390b2c2514e3b76f0f542b2e383bd66df9e0177d723",
                 "7e2d2255bfb1e10c2bedad5fa3aefc16759725e7934f1c19e2250605df20a7f3",
                 0x8015BD74, "a42c27b6af7e8bc22e7e7f0b751b5ee9a4082876928d862e285828983cd0d197",
                 0x803464B8, "0803070007000000000000000b1420030307", 50, True,
                 ordinal=2, records=3, installer_bytes=316, entry_clip="4:6"),
    common.Route(0x0D06, 678, "f03723787183354cfcd04f808f62f2860378a65a8053a372bb7dc2dda2a33303",
                 "3e341a069f704801fe65e607e15429b23a59d830499ef2fccebea9698be6fa84",
                 0x801AE30C, ICBM_INSTALLER, 0x8037C010, "130303000700000000000000020303020107", 50, False,
                 installer_bytes=260),
    common.Route(0x0D07, 679, "c2bd72476d6d2e97fc175bc57bb1338d4720bd80eeed5745148eddfcb0844aac",
                 "2a93b7eb3afe51d92db948a30b3b6986f71b7da756c4a5770b388ac0d7b7b830",
                 0x801AE30C, ICBM_INSTALLER, 0x8037C128, "130a03000700000000000000020303020107", 50, False,
                 installer_bytes=260, movement_type=10),
)
BINDINGS = {r.model: r for r in ROUTES if r.bind}


def verify_source(image):
    blue.verify_source(image)
    common.verify_installers(image, ROUTES)


def metadata(path, digest, limit=32 << 10):
    raw = blue.read_bounded(path, limit)
    if sha256(raw).hexdigest() != digest:
        raise ValueError("unqualified conditional cruise boost metadata")
    return json.loads(raw)


def case(route, original):
    if route.movement_type != 3:
        if original != f"cruise-excluded: {route.model:04X} {route.ordinal} {route.config:08X} {route.movement_type}\n":
            raise ValueError("non-type-3 installer exclusion changed")
        return {"borg": route.borg, "installer": f"{route.installer:08X}", "record": route.ordinal,
                "member": route.member, "member_sha256": route.member_sha256, "record_sha256": route.record_sha256,
                "config": f"{route.config:08X}", "selected_movement_type": route.movement_type,
                "matched_visits": 0, "native_cruise_binding": False}
    result = common.case(route, original)
    rows = blue.decode(original, **route.timing)
    schedule = blue.route_schedule(**route.timing)
    first_inactive = rows[2][schedule.depleted+1]
    return {**result, "selected_movement_type": route.movement_type, "source_clock_seed": route.clock_seed,
            "spec_bank_records": route.records, "authored_entry_clip": route.entry_clip,
            "first_post_exit_visit": {
                "visit": first_inactive["visit"], "meter_after": first_inactive["meter_after"]},
            "refill_funded_repress": {"visit": schedule.repress,
                                    "meter_after": rows[2][schedule.repress-1]["meter_after"]},
            "second_exit_visit": schedule.second_exit}


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("conditional cruise boost output already exists")
    from tools.analyze.retail_action_input import AFS_SHA256
    from tools.analyze.retail_contact_pose_clock import fixture_report
    from tools.analyze.retail_projectile_census import encode

    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(blue.DolImage(blue.read_bounded(dol, 8 << 20), blue.SOURCE_SHA256))
    repository = Path(__file__).resolve().parents[2]
    prior = metadata(repository/common.EVIDENCE, common.EVIDENCE_SHA256)
    roster = metadata(repository/API_MAP, API_MAP_SHA256, 2 << 20)
    candidates = {b["id"] for b in roster["borgs"] if 3 in b["movement"]["candidate_types"]}
    observed = {r["borg"] for r in prior["cases"]} | {r.borg for r in ROUTES}
    if len(candidates) != 11 or candidates != observed:
        raise ValueError("type-3 static candidate census changed")

    traces = {50: common.native_trace(native),
              2000: common.native_trace(native, refill=2000, delay=0, clock_seed=60)}
    cases = []
    for route, payload in zip(ROUTES, common.read_records(afs, ROUTES), strict=True):
        original = fixture_report(fixture, dol, module, (f"{route.model:04x}",), payload)
        if route.movement_type == 3 and original != traces[route.refill]:
            raise ValueError(f"native conditional cruise boost mismatch: {route.borg}")
        cases.append(case(route, original))
    total = sum(c["matched_visits"] for c in cases)
    matched_borgs = sum(bool(c["matched_visits"]) for c in cases)+len(prior["cases"])
    with output.open("xb") as stream:
        stream.write(encode({"kind": KIND, "revision": 1, "prior_receipts": PRIOR,
                             "source_dol_sha256": blue.SOURCE_SHA256, "source_afs_sha256": AFS_SHA256,
                             "declared_rate": 1, "normal_static_candidates": len(candidates),
                             "combined_matched_borgs": matched_borgs, "matched_visits": total,
                             "combined_matched_visits": total+prior["source_native_matched_visits"], "cases": cases},
                            expanded=("cases",)))
    print(f"Conditional cruise: {total} new matched visits; all {len(candidates)} normal static candidates resolved")


def qualify(image, path=None):
    from tools.analyze.retail_action_input import AFS_SHA256

    evidence = metadata(path if path is not None else Path(__file__).resolve().parents[2]/EVIDENCE, EVIDENCE_SHA256)
    verify_source(image)
    if (evidence["kind"], evidence["revision"], evidence["declared_rate"], evidence["source_dol_sha256"],
            evidence["source_afs_sha256"], evidence["matched_visits"], evidence["normal_static_candidates"]) != (
            KIND, 1, 1, blue.SOURCE_SHA256, AFS_SHA256, 1889, 11):
        raise ValueError("conditional cruise boost receipt scope changed")
    return {"source_evidence": EVIDENCE, "source_evidence_sha256": EVIDENCE_SHA256, "declared_rate": 1,
            "retail_behavior_verified": False}


def bind(model, digest, record, gameplay, receipt, proof):
    route = BINDINGS.get(model)
    if route is None:
        return gameplay
    return common.bind_route(route, digest, record, gameplay, receipt,
                             {**proof, "source_spec_record": route.ordinal, "source_clock_seed": route.clock_seed,
                              "native_minimum_handler_visits": route.clock_seed+1}, TEST_KEY)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
