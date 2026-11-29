"""Compare five exact normal type-3 boost prefixes and bind three authored cruisers."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
import json
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_blue_striker_boost as blue

KIND = "gf-retail-cruise-boost-cohort"
EVIDENCE = "docs/api-map/gg4e08-cruise-boost-cohort.json"
EVIDENCE_SHA256 = "27d651ee6dda99ba323a7c30d2976b1dbb105f52a58e0a75bb7157755e83b20d"
NATIVE_CONTROLS = "blue-control: 240 4 5 14\nblue-control: 10000 30 31 48\n"


@dataclass(frozen=True)
class Route:
    model: int
    member: int
    member_sha256: str
    record_sha256: str
    installer: int
    installer_sha256: str
    config: int
    config_prefix: str
    cost: int
    bind: bool
    ordinal: int = 0
    records: int = 1
    refill: int = 50
    delay: int = 16
    clock_seed: int = 30
    installer_bytes: int = 224
    movement_type: int = 3
    entry_clip: str | None = None

    @property
    def borg(self):
        return f"gg4e08:{self.model:04x}"

    @property
    def native_fields(self):
        return (240, 10000, self.cost, self.refill, self.delay, self.clock_seed+1)

    @property
    def timing(self):
        return dict(cost=self.cost, refill=self.refill, delay=self.delay, clock_seed=self.clock_seed)


ROUTES = (
    Route(blue.MODEL, blue.MEMBER, blue.MEMBER_SHA256, blue.RECORD_SHA256,
          blue.TEXT[0][0], blue.TEXT[0][2], 0x8031CD78, "0f03030007000000000000000d0e0e020107", 50, False),
    Route(0x0D01, 673, "f9498867cab7b517ba78fc48df1372d8d733e10b4615a7476d2729fe10121efe",
          "f3a4ff1a78b3bbc60f92d0ac7d29efff275e1d85c056bb341263700ab23fe843",
          0x8018882C, "88da755c13160ba4529c1621b586c8e9727a8eb5b6aefd7a963f209be680b74f",
          0x803626A0, "100303000700000000000000080909060107", 50, False),
    Route(0x0D04, 676, "e6ec6beb2865e9cbb56f76fb64b1041d98eb85f36ee6ed2866decfaf5ecf72a7",
          "ae63371a27ff2925e26d85c09f5c9a10c1bc45ffb1ed36dc35673b420b8018a5",
          0x800F7660, "b6ad18843df24319c704e00f757bd638cd35f6d7c92184b2adabb343b3cb311a",
          0x8031CD78, "0f03030007000000000000000d0e0e020107", 50, True),
    Route(0x0D05, 677, "19d408b32b1400a3a5b497bd8f256eb0e2520cd2e4075780464b41727347a969",
          "ac4170fd453bf06f235f121ba397d3d5f1469de879c261b20c9d42d6ace2e953",
          0x8018890C, "96491581d0a5c2100f347b8ecc0a7415d4ede577cfca1cebf832d5f718db304f",
          0x803626A0, "100303000700000000000000080909060107", 50, True),
    Route(0x0F00, 686, "1e86c6cc97ff447957e15866a4b2382fc057fd68047c7915c10fcd845173290b",
          "eb33c25d97c2bff8af265fcf89f803e59a1448ec277e5e0ef50fb50b4b8ec134",
          0x801B289C, "6d7a4be6cf31d1eb45e22eba19a38978c6d9d80095e0bb7be095d665ec2dd259",
          0x80380AA0, "1a0303000700000000000000020303020107", 60, True),
)
BINDINGS = {route.model: route for route in ROUTES if route.bind}


def verify_installers(image, routes):
    from tools.analyze.retail_type32_roster import verify_text
    from tools.extract.retail_borg_roster import source_table
    verify_text(image, sorted({(r.installer, r.installer_bytes, r.installer_sha256) for r in routes}))
    for route in routes:
        member, installer = (struct.unpack(">I", image.read(source_table(image, t, route.model), 4))[0]
                             for t in (0x802D0584, 0x802D3224))
        if (member, installer, image.read(route.config, 18).hex()) != (
                route.member, route.installer, route.config_prefix):
            raise ValueError(f"unqualified type-3 installer mapping: {route.borg}")


def verify_source(image):
    blue.verify_source(image)
    verify_installers(image, ROUTES)


def verify_record(route, digest, data):
    if digest != route.member_sha256 or len(data) != 432*route.records or not 0 <= route.ordinal < route.records:
        raise ValueError(f"unqualified type-3 normal record bank: {route.borg}")
    row = data[432*route.ordinal:432*(route.ordinal+1)]
    if (sha256(row).hexdigest() != route.record_sha256
            or struct.unpack_from(">3h", row, 4) != (10000, route.delay, route.refill)
            or struct.unpack_from(">h", row, 0x10) != (route.cost,)
            or struct.unpack_from(">f", row, 0x64) != (route.clock_seed,)):
        raise ValueError(f"unqualified type-3 normal record: {route.borg}")


def native_trace(binary, *, cost=50, refill=50, delay=16, clock_seed=30):
    blue.route_schedule(cost, refill=refill, delay=delay, clock_seed=clock_seed)
    option = ("--cost-60",) if cost == 60 else ("--zero-delay-2000",) if delay == 0 else ()
    proc = run([Path(binary).resolve(strict=True), *option],
               capture_output=True, text=True, timeout=20)
    if proc.returncode or proc.stderr or not proc.stdout.isascii() or len(proc.stdout) > 24000:
        raise ValueError("native type-3 boost witness failed")
    if not option:
        if not proc.stdout.endswith(NATIVE_CONTROLS):
            raise ValueError("missing native authored or literal-clock controls")
        return proc.stdout.removesuffix(NATIVE_CONTROLS)
    return proc.stdout


def case(route, original):
    rows = blue.decode(original, **route.timing)
    blue.summarize(rows, **route.timing)
    schedule = blue.route_schedule(**route.timing)
    empty, repress = schedule.depleted, schedule.repress
    depleted = rows[2][empty-1]
    return {"borg": route.borg, "member": route.member, "member_sha256": route.member_sha256,
            "record": route.ordinal, "record_sha256": route.record_sha256, "installer": f"{route.installer:08X}",
            "config": f"{route.config:08X}", "debit": route.cost, "refill": route.refill, "delay": route.delay,
            "native_minimum_handler_visits": route.clock_seed+1,
            "matched_visits": sum(map(len, rows)),
            "normalized_trace_sha256": sha256(original.encode("ascii")).hexdigest(),
            "depleted": {"visit": empty, "meter_before": depleted["meter_before"], "meter_after": depleted["meter_after"]},
            "exit_visit": empty+1, "first_refill_funded_repress": repress,
            "first_release_exit": next(r["visit"] for r in rows[0] if r["selector_before"] == 28 and r["selector_after"] == 27),
            "native_cruise_binding": route.bind}


def read_records(afs, routes):
    from tools.analyze.retail_action_input import archive_stamp, verify_archive
    from tools.extract.retail_borg_placeholders import open_regular
    from tools.extract.retail_borg_roster import RetailArchive

    payloads = []
    with open_regular(afs) as stream:
        stamp = archive_stamp(stream)
        verify_archive(stream)
        archive = RetailArchive(stream)
        for route in routes:
            member, digest = archive.member(route.member, route.model)
            record = member.read(0, 432*route.records)[0]
            verify_record(route, digest, record)
            payloads.append(record)
        if archive_stamp(stream) != stamp:
            raise ValueError("type-3 boost AFS changed during extraction")
    return payloads


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-3 boost receipt output already exists")
    from tools.analyze.retail_action_input import AFS_SHA256
    from tools.analyze.retail_contact_pose_clock import fixture_report
    from tools.analyze.retail_projectile_census import encode

    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    verify_source(blue.DolImage(blue.read_bounded(dol, 8 << 20), blue.SOURCE_SHA256))
    traces = {cost: native_trace(native, cost=cost) for cost in (50, 60)}
    payloads = read_records(afs, ROUTES)
    baseline = Path(__file__).resolve().parents[2] / blue.EVIDENCE
    raw = blue.read_bounded(baseline, 32 << 10)
    if sha256(raw).hexdigest() != blue.EVIDENCE_SHA256:
        raise ValueError("unqualified Blue Striker predecessor")
    cases = []
    for route, record in zip(ROUTES, payloads, strict=True):
        original = fixture_report(fixture, dol, module, (f"{route.model:04x}",), record)
        if original != traces[route.cost]:
            raise ValueError(f"native type-3 boost mismatch: {route.borg}")
        cases.append(case(route, original))
    if cases[0]["normalized_trace_sha256"] != json.loads(raw)["normalized_trace_sha256"]:
        raise ValueError("type-3 comparison changed the Blue Striker witness")
    total = sum(c["matched_visits"] for c in cases)
    with output.open("xb") as stream:
        stream.write(encode({"kind": KIND, "revision": 1, "source_dol_sha256": blue.SOURCE_SHA256,
                             "source_afs_sha256": AFS_SHA256, "prior_blue_striker_sha256": blue.EVIDENCE_SHA256,
                             "declared_rate": 1, "source_clock_seed": 30,
                             "source_native_matched_visits": total, "cases": cases}, expanded=("cases",)))
    print(f"Normal type-3 boost: {len(cases)} Borgs, {total} matched unit-rate visits")


def qualify(image, path=None):
    from tools.analyze.retail_action_input import AFS_SHA256

    raw = blue.read_bounded(path if path is not None else Path(__file__).resolve().parents[2]/EVIDENCE, 32 << 10)
    if sha256(raw).hexdigest() != EVIDENCE_SHA256:
        raise ValueError("unqualified type-3 boost receipt")
    verify_source(image)
    evidence = json.loads(raw)
    if (evidence["kind"], evidence["revision"], evidence["declared_rate"], evidence["source_dol_sha256"],
            evidence["source_afs_sha256"], evidence["source_clock_seed"], evidence["source_native_matched_visits"]) != (
            KIND, 1, 1, blue.SOURCE_SHA256, AFS_SHA256, 30, 1732):
        raise ValueError("type-3 boost receipt scope changed")
    return {"source_evidence": EVIDENCE, "source_evidence_sha256": EVIDENCE_SHA256, "source_clock_seed": 30,
            "native_minimum_handler_visits": 31, "declared_rate": 1, "retail_behavior_verified": False}


def bind_route(route, digest, record, gameplay, receipt, proof, test_key):
    verify_record(route, digest, record)
    if (not receipt or receipt.get("source_level") != 1 or receipt.get("retail_behavior_verified") is not False
            or receipt.get("native_cruise") != blue.OLD or test_key in receipt):
        raise ValueError("type-3 boost opt-in needs an exact authored cruise profile")
    body = f"cruise-entry={route.entry_clip}\n".encode("ascii") if route.entry_clip else b"body-motion=static-cruise\n"
    lines = gameplay.splitlines(keepends=True)
    body_rows = [line for line in lines if line.startswith((b"body-motion=", b"cruise-entry="))]
    if (body_rows != [body] or any(lines.count(line) != 1 for line in (b"variant=normal\n", b"body-record=0\n", blue.row(blue.OLD)))
            or sum(line.startswith(b"cruise-boost=") for line in lines) != 1):
        raise ValueError("type-3 boost opt-in cannot replace grounded, edited or alternate bodies")
    receipt["native_cruise"] = route.native_fields
    receipt[test_key] = {**proof, "source_boost_debit": route.cost}
    return b"".join(blue.row(route.native_fields) if line == blue.row(blue.OLD) else line for line in lines)


def bind(model, digest, record, gameplay, receipt, proof):
    route = BINDINGS.get(model)
    return gameplay if route is None else bind_route(route, digest, record, gameplay, receipt, proof, "cruise_boost_cohort_test")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
