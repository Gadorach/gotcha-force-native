"""Compare three exact normal p125 B cues with shared carrier/shape controls."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_live_b_carrier as carrier, retail_type0_contact_cohort as cohort
from tools.analyze.retail_projectile_census import ATLAS_SHA256, INSTALLERS_SHA256

s, t = carrier.s, carrier.t
PRIOR = {
    "gg4e08-code-atlas.json": ATLAS_SHA256,
    "gg4e08-standalone-installers.json": INSTALLERS_SHA256,
    "gg4e08-type0-contact-cohort.json": "64a93a1058988c4e3d20162354f9752c94d98edd9f1d00beb7f54931d09df83e",
    "gg4e08-live-b-carrier.json": cohort.PRIOR["gg4e08-live-b-carrier.json"],
}
PROFILE, CONFIG, DEBIT = "p125", "802D6710", 0x80079C8C
LAUNCH = ("439F81A1", "428B3B7E", "43C390FD")
MOTION = (204096, "d8b37e7340f2180bdb0bc8f654a5eca09dec14dc6b804d9b8bf1e4bf2c00bcc8")


@dataclass(frozen=True)
class Inlet:
    model: int
    member: int
    hp: int
    key: int
    site: int
    member_digest: str
    view: tuple[int, str]
    steering: int

    @property
    def borg(self):
        return f"gg4e08:{self.model:04x}"

    @property
    def schedule(self):
        return carrier.Schedule(self.model, self.key, DEBIT, self.site, 0, 10, CONFIG, 19, 41, 36, 0, LAUNCH)


INLETS = (
    Inlet(0x0900, 634, 150, 24, 0x80079CC8, "4c6e3c73caf7640ca7b119644c96dd8fcc44304717dcaf1509d367e8f5902f16",
          (214208, "c8cd0b42ef7972efb4424c70c7a0a63dd1665027a1b6a38512475da5fb737c08"), 1),
    Inlet(0x0908, 641, 180, 99, 0x80079CD8, "796171e881e077397262dbe6448487f9d8c5372d86bfb9582e375d279073cb03",
          (215596, "be0235dcfbd1a423b31c5af52f7223b37fae0af89deb0aa113bb99f1ec35b7d3"), 1),
    Inlet(0x090D, 646, 180, 100, 0x80079CE8, "2db5f9a71a12d767fe72dfb085b41de8a674b09ca3c2903276c42f08392dff86",
          (215912, "2d698ca2bf2e0e23809c743a44e9161e73490e8c277cccc355b691da0a46696b"), 2),
)


def verify_source(image, prior):
    rows = carrier.verify_source(image)
    s.verify_text(image, ((0x80079C3C, 196, "0ff1172a9b9997a882bbc9b6116c7dba8338412599a7fb0ddaf1e0b4687c4218"),))
    s.link(image, DEBIT, 0x8006DBE0)
    profiles = prior["gg4e08-code-atlas.json"]["profiles"]
    installed = {x["id"]: x for x in prior["gg4e08-standalone-installers.json"]["borgs"]}
    detached = {(x["borg"], x["key"]): x for x in prior["gg4e08-type0-contact-cohort.json"]["cases"]}
    if profiles[PROFILE]["config"] != CONFIG:
        raise ValueError("the loaded p125 class config changed")
    for inlet in INLETS:
        normal = installed[inlet.borg]
        row, witness = rows[inlet.key], detached[inlet.borg, inlet.key]
        site = f"{inlet.site:08X}"
        member_row = carrier.stock.scene.source_table(image, 0x802D0584, inlet.model)
        if ((normal["profile"], normal["spec_record"]) != (PROFILE, 0)
                or image.read(member_row, 4) != struct.pack(">I", inlet.member)
                or t.levels(image, inlet.model)[0][:5] != (inlet.hp, 10, 10, 0, 300)
                or image.read(inlet.site-4, 4, "text") != struct.pack(">I", 0x38800000 | inlet.key)
                or (row["collision_group_selector"], row["steering_operand"]) != (0, inlet.steering)
                or (witness["opening_group"], witness["descriptor"], witness["raw_power"], witness["reaction_mode"],
                    witness["amount_record"]) != (0, 15, 20, 2, "802D6930")
                or site not in witness["static_call_sites"]):
            raise ValueError(f"p125 normal installer, stock, key or type-0 queue changed: {inlet.borg}")
        s.link(image, inlet.site, t.FACTORY)
    return detached


def payloads(afs, detached):
    scene = carrier.stock.scene
    base = scene.payload(afs)
    receiver = base[:sum(r[1] for r in scene.PAIR[0][-1])]
    grid = base[-sum(r[0] for r in scene.ledge.st42.GRIDS):]
    common = carrier.common_assets(afs)
    out = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        a = s.RetailArchive(stream)
        for inlet in INLETS:
            block = detached[inlet.borg, inlet.key]
            actor, digest = a.member(inlet.member, inlet.model)
            if digest != inlet.member_digest or actor.entries[1]["size"]:
                raise ValueError("p125 normal archive member changed")
            body = []
            roles = ((432, block["normal_spec_sha256"]), (7840, block["hit_block_sha256"]), MOTION, inlet.view)
            for role, (size, expected) in zip((0, 2, 3, 4), roles, strict=True):
                data = actor.read(role, size)[0]
                if len(data) != size or sha256(data).hexdigest() != expected:
                    raise ValueError(f"p125 archive role changed: {inlet.borg}/{role}")
                body.append(data)
            if t.reaction_emit.read_group(body[1], 0) != [(15, 0)]:
                raise ValueError("p125 exact normal sphere queue changed")
            out.append(receiver+b"".join(body)+common+grid)
        if s.archive_stamp(stream) != stamp:
            raise ValueError("p125 normal archive changed while reading")
    return out


def normalized_report(report, inlet):
    # The full original report is qualified first. Ignore only the model
    # header and the three paid factory sites when comparing the observations.
    model = f"stock-open: {inlet.model:04X} "
    site = f"stock-call: 3 {inlet.site:08X} "
    if not report.startswith(model) or report.count("\n"+site) != 3:
        raise ValueError("p125 exact identity rows changed")
    return "stock-open: MODEL "+report[len(model):].replace("\n"+site, "\nstock-call: 3 FACTORY ")


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live p125 B output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    inputs = payloads(afs, verify_source(image, prior))
    packet, pilots = [], []
    reference = None
    for i, (inlet, data) in enumerate(zip(INLETS, inputs, strict=True)):
        report = s.fixture_report(fixture, dol, module, (f"--live-b-p125-{i}",), data)
        outcome = carrier.decode_pilot(report, inlet.schedule, packet)
        candidate = normalized_report(report, inlet)
        if reference is not None and candidate != reference:
            raise ValueError(f"p125 nonidentity observations differ: {inlet.borg}")
        reference = candidate
        pilots.append({"factory_site": f"{inlet.site:08X}", "static_steering_operand": inlet.steering, **outcome})
    result = run([native.resolve(strict=True), "--carrier-p125"], input="".join(" ".join(map(str, row))+"\n" for row in packet),
                 capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "Live p125 B: 3060 visits and nine paid requests PASS\n":
        raise ValueError("portable p125 B stock schedule did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-b-p125", "revision": 1, "controller_profile": PROFILE,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
            "stage": "st42", "receiver": "gg4e08:000a", "press_visit": 12, "stock_debit_site": f"{DEBIT:08X}",
            "matched_stock_world_visits": 9*carrier.WINDOW, "paid_requests": 9, "admitted_hits": 3,
            "shared_observed_report_sha256": sha256(reference.encode("ascii")).hexdigest(), "pilots": pilots,
        }, expanded=("pilots",)))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
