"""Replay normal B stock timing in a bounded loaded original duel."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_live_type60 as scene, retail_stock_lifecycle as lifecycle
from tools.analyze import retail_type0_contact as type0

s, d = scene.s, scene.d
PRIOR = {
    "gg4e08-stock-lifecycle.json": "c696d3cdb8fd6e906a43470c8cb7f38baea5462a2b1fba6727973ccaa1b345e3",
    "gg4e08-type0-contact.json": "062a675dcf556775f610789cade7069fd0a355a9eab7828891c5fec0e0d3d337",
}
OPEN_REFUSAL = "pc=800BDA08 write=00000144 lr=800BD954\nunexpected external write\n"
FILES = (
    (620, "a46ff3f12c1ceffc0c8ee51981060b1df35ac1b151a5f3384caa4972051c449b",
     (432, type0.PILOTS[0].spec_digest), (189280, "331e6429892ece2e4bbfb34d685f8aeca9b3da5292cd7376f087c6eb1340cfc6"),
     (205456, "24f4c241d6eeeb766a33d9460df614235f0212bbbf35ce9292d6b2b03645280f")),
    (621, "8f1b062abff2cbee164545b04f0334b9f124801cd624251f36aec1457b66bcd1",
     (432, type0.PILOTS[1].spec_digest), (198656, "2ad598f6512a578346fa5e7e593ff15e121ff1e92b8046cd6ca59f35ec2129a3"),
     (183636, "f89037af3cca12c94114f75f6502d74f861c10b3d62e90e7769cb431127abd05")),
    (622, "60cdc85a8b4b3f09da6b669cce05a315e0946140bea1023391a96d1f3159f57d",
     (864, "bb8e3c48fb3f9388fdf1cce7242ace754bff48f0b540daec635299c7ab41369f"),
     (308864, "2efd07c69f1e3953c15cc0b19b8da01f1579060e2e4072d91fc813e21d3836ba"),
     (158128, "018ccc4c6ae5b4ca938692e8cc00d33da4c9355390a641eaac910fb2ac2974c3")),
)
DEBITS = (0x80076BFC, 0x800A4028, 0x8013D74C)
WINDOW = 900
ONE, ZERO = d.bits(1), d.bits(0)
DECIMAL, WORD = re.compile(r"\d{1,5}"), re.compile(r"[0-9A-F]{8}")


def verify_source(image):
    scene.verify_source(image)
    s.verify_text(image, (*lifecycle.startup.TEXT, *lifecycle.startup.stock.TEXT, *lifecycle.TEXT,
                         (0x800BD918, 268, "c12d65701808273226324580e2c3afad1f560124ce7039be53294fc533b7eae8")))
    for site, target in ((0x80055D08, 0x8006DCC0), (0x800BD950, 0x80088AA0),
                         (0x8006A37C, 0x8006DBE0), (0x8013CEB4, 0x8006DBE0)):
        s.link(image, site, target)
    for index, pilot in enumerate(type0.PILOTS):
        s.link(image, DEBITS[index], 0x8006DBE0)
        s.link(image, pilot.site, type0.FACTORY)
        cap, mode = (5, 1) if index<2 else (10, 0)
        if (image.read(pilot.site-4, 4, "text")!=bytes.fromhex(f"{0x38800000|pilot.key:08X}")
                or type0.levels(image, pilot.model)[0][:5]!=(pilot.body_hp, cap, cap, mode, 300)):
            raise ValueError("live stock source factory selection or level-one channel changed")


def payloads(afs):
    base = scene.payload(afs)
    receiver = base[:sum(row[1] for row in scene.PAIR[0][-1])]
    grid = base[-sum(row[0] for row in scene.ledge.st42.GRIDS):]
    out = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for pilot, (member, digest, spec, motion, view) in zip(type0.PILOTS, FILES, strict=True):
            source, actual = archive.member(member, pilot.model)
            if actual!=digest or source.entries[1]["size"]:
                raise ValueError("stock pilot source member changed")
            body = []
            for role, (size, expected) in zip((0, 2, 3, 4), (spec, (7840, pilot.block_digest), motion, view), strict=True):
                part = source.read(role, size)[0]
                if len(part)!=size or sha256(part).hexdigest()!=expected:
                    raise ValueError("stock pilot source archive role changed")
                body.append(part)
            if sha256(body[0][:432]).hexdigest()!=pilot.spec_digest:
                raise ValueError("stock pilot's normal spec changed")
            out.append(receiver+b"".join(body)+grid)
        if s.archive_stamp(stream)!=stamp:
            raise ValueError("stock pilot archive changed while reading")
    return out


def fields(line, tag, shape):
    words = line.split()
    if (words[:1]!=[tag+":"] or len(words)!=len(shape)+1 or not all(
            (DECIMAL if kind=="d" else WORD).fullmatch(word) for kind, word in zip(shape, words[1:], strict=True))):
        raise ValueError(f"malformed live stock {tag}")
    return tuple(int(word) if kind=="d" else word for kind, word in zip(shape, words[1:], strict=True))


def pressed(index, visit, suppressed):
    if index==1:
        return visit in (12, 52, 720)
    return visit in ((612,) if suppressed else (612, 831)) or (
        12<=visit<=532 and (visit-12)%120 in (0, 40))


def decode(text, index, suppressed, packet):
    if not text.isascii() or len(text)>170_000:
        raise ValueError("live B stock report extent")
    mode, capacity, config = (1, 5, "802F79B0") if index==1 else (0, 10, "80339B80")
    pilot = type0.PILOTS[index]
    lines = iter(text.splitlines())
    if next(lines, "").split()!=["stock-open:", f"{pilot.model:04X}", "174", str(mode), str(capacity), "300", config,
                                  str(int(suppressed))]:
        raise ValueError("live B stock opening scope changed")
    snapshots, payment, failed, empty_checks, refill_counts = [], [], [], [], []
    all_frames = {}
    for visit in range(1, WINDOW+1):
        n, pad, count, shapes, *sample = fields(next(lines, ""), "stock-visit", "ddddddhddh")
        if (n, pad, shapes)!=(visit, int(pressed(index, visit, suppressed)), 0) or not 1<=count<=6:
            raise ValueError("live B stock world/press or unpublished-carrier boundary changed")
        before, after = tuple(sample[:3]), tuple(sample[3:])
        packet.append((count, *before))
        events, sequence = [], []
        for _ in range(count):
            kind, caller, current, previous, clock, base, fast, inhibit = fields(next(lines, ""), "stock-call", "dhddhhdd")
            known = ("80055D08", ("8006A37C", "8013CEB4"), f"{DEBITS[index]:08X}", f"{pilot.site:08X}")
            if (not 0<=kind<=3 or (caller not in known[1] if kind==1 else caller!=known[kind])
                    or (base, fast, inhibit)!=(ONE, 0, 0) or max(current, previous)>capacity):
                raise ValueError("live stock caller, mode, actor step or inhibit changed")
            packet.append((kind, current, previous, clock, base, fast, inhibit))
            sequence.append(kind)
            if kind:
                events.append({"kind": ("check", "debit", "factory")[kind-1], "current": current, "previous": previous,
                               "clock": clock, "caller": caller})
                if kind==1 and not current:
                    empty_checks.append(visit)
                if kind==2 and not current:
                    failed.append(visit)
                if kind==3:
                    payment.append(visit)
        packet.append(after)
        if sequence not in ([0], [0, 1], [0, 2, 3], [0, 2]):
            raise ValueError("refill no longer precedes the live checks, debits or factory request")
        if after[0]>before[0]:
            refill_counts.append(visit)
        if events or pad or after[0]!=before[0] or visit==WINDOW:
            snapshots.append({"visit": visit, "pressed": bool(pad), "before": before, "after": after, "calls_after_refill": events})
        all_frames[visit] = (before, after)
    if next(lines, None) is not None:
        raise ValueError("excess live B stock rows")
    if index==1:
        expected = ([23, 63, 731], [], [], [324, 623])
    else:
        expected = ([21, 53, 141, 173, 261, 293, 381, 413, 501, 533]+([] if suppressed else [840]),
                    [621], [612] if suppressed else [612, 831], [833])
    if (payment, failed, empty_checks, refill_counts)!=expected:
        raise ValueError(f"stock visits changed: {payment}/{failed}/{empty_checks}/{refill_counts}")
    if index==2 and (all_frames[833] != ((0, 1, ONE), (10, 10, ZERO)) or
                     all_frames[WINDOW][1] != ((10, 10, ZERO) if suppressed else (9, 10, ZERO))):
        raise ValueError("pre-refill press control changed")
    return {
        "borg": f"gg4e08:{pilot.model:04x}", "mode": mode, "capacity": capacity, "refill_preset": 300,
        "press_before_refill_suppressed": suppressed, "paid_factory_visits": payment,
        "failed_debit_visits": failed, "empty_check_visits": empty_checks, "stock_restored_visits": refill_counts,
        "source_report_sha256": sha256(text.encode("ascii")).hexdigest(), "snapshots": snapshots,
    }


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live B stock output already exists")
    dol, module, fixture = (p.resolve(strict=True) for p in (dol, module, fixture))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    data = payloads(afs)
    blocked = run([fixture, dol, module, "--live-b-stock-0"], input=data[0], capture_output=True, timeout=30)
    if blocked.returncode!=2 or blocked.stdout or blocked.stderr.decode("ascii")!=OPEN_REFUSAL:
        raise ValueError("Kung-Fu Master unavailable opening effect did not stop at the known boundary")
    packet, cases = [], []
    for index, suppressed in ((1, False), (2, False), (2, True)):
        mode = "--live-b-stock-retry-control" if suppressed else f"--live-b-stock-{index}"
        cases.append(decode(s.fixture_report(fixture, dol, module, (mode,), data[index]), index, suppressed, packet))
    native_result = run([native.resolve(strict=True), "--source"], input="".join(" ".join(map(str, row))+"\n" for row in packet),
                        capture_output=True, text=True, timeout=20)
    if (native_result.returncode or native_result.stderr
            or native_result.stdout!="Live stock schedule: 2700 world visits, 24 paid requests PASS\n"):
        raise ValueError("portable stock schedule did not match: "+native_result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-b-stock", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "stage": "st42",
            "matched_world_visits": WINDOW*3, "paid_factory_requests": 24, "admitted_carriers": 0,
            "kung_fu_master_opening_stop": {"actor": "gg4e08:0800", "entry": "800BD918", "write_pc": "800BDA08",
                                            "write_address": "00000144", "return_site": "800BD954"},
            "cases": cases,
        }, expanded=("cases",)))
    print(native_result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
