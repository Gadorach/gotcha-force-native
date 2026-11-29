"""Observe a loaded normal Patra X, its recipient and the live core radius."""
import argparse
from hashlib import sha256
from pathlib import Path
import struct
from subprocess import run

from tools.analyze import retail_dual_scene_entry as dual
from tools.analyze import retail_natural_ledge as ledge
from tools.analyze import retail_scaled_ledge as size
from tools.analyze import retail_size_lease as lease
from tools.analyze import retail_type60_contact as cast
from tools.analyze import retail_type60_scale as scale
from tools.extract.retail_borg_roster import levels, source_table

s, d = ledge.s, ledge.departure
PRIOR = {
    "gg4e08-dual-scene-entry.json": "7caed283865bedafac11776243ef37f7800aa698e369b78ab87cacaa4a27295b",
    "gg4e08-type60-contact.json": scale.CONTACT_SHA256,
    "gg4e08-type60-scale.json": "c0c83f075a4da714b320714c434b70db475ade3b08883e0d081da2dd76b6d4f0",
    "gg4e08-size-consumers.json": "88e9be7a9e45c338066c28be0bc235482afeebe41cad515bbc2814ce0de86902",
    "gg4e08-scaled-ledge.json": "c966f26629ed30259fa0997ed46c972bea595f74863a33f833f309acd870700c",
}
PAIR = (
    (*dual.MODELS[0][:2], 180, *dual.MODELS[0][2:]),
    (0x0902, 636, 150, "d04b4df7ea1be145b31d2c2fa5ea84dd49742646293c4c7ee49a5ac4283780b3", (
        (0, 432, cast.ROUTES[0].actor_sha256), (2, 7840, cast.ROUTES[0].hit_sha256),
        (3, 222304, "4f2c93a87a4791f321b283a12608770eec3a1ba96c63e8ffe8ee3c292b4b82af"),
        (4, 182700, "e6f7475cf1e9831c1c5d85019f0c7a42eb9ca477990f670fea6ae5bb2acb8fa5"),
    )),
)
ONE, TARGET = d.bits(1), size.GOALS[0]
OPENING, VISITS = 174, 63
CASES = (("early-position-miss", 1, None), ("grounded-contact", 12, 36), ("jumping-contact", 12, 41))


def verify_source(image):
    dual.verify_source(image)
    ledge.st42.verify_source(image)
    s.verify_text(image, (*cast.TEXT, *scale.TEXT))
    for site, target in ((0x80160294, 0x8004CD24), (0x801602FC, cast.FACTORY), (0x801446C4, 0x8008AC80),
                         (0x8002F1D8, 0x8003D344), (0x8002F848, 0x80176EC0), (0x8002C5D0, 0x800681E4)):
        s.link(image, site, target)
    row = image.read(cast.FACTORY_TABLE, 44)
    if (struct.unpack_from(">Bxhh", row)!=(7, 6, 1) or
            image.read(cast.ROUTES[0].program+44, 8) != bytes.fromhex("0200010100000000")):
        raise ValueError("Patra's program cue or type-60 binding changed")
    for model, member, hp, *_ in PAIR:
        if (image.read(source_table(image, 0x802D0584, model), 4) != struct.pack(">I", member)
                or levels(image, model)[0][0] != hp):
            raise ValueError("live size normal identity changed")


def actor_payload(afs):
    data = []
    with s.open_regular(afs) as stream:
        stamp = s.archive_stamp(stream)
        s.verify_archive(stream)
        archive = s.RetailArchive(stream)
        for model, index, _, digest, roles in PAIR:
            member, actual = archive.member(index, model)
            if actual != digest or member.entries[1]["size"]:
                raise ValueError("live size normal member changed")
            for role, size_bytes, signature in roles:
                chunk = member.read(role, size_bytes)[0]
                if len(chunk)!=size_bytes or sha256(chunk).hexdigest()!=signature:
                    raise ValueError("live size normal role changed")
                if model==0x000A and role==2 and chunk[32+9*80+24:32+9*80+28].hex().upper()!=d.bits(22):
                    raise ValueError("live size Sasuke sphere has a different authored radius")
                data.append(chunk)
        if s.archive_stamp(stream)!=stamp:
            raise ValueError("live size AFS changed while reading")
    return b"".join(data)


def payload(afs):
    actors = actor_payload(afs)
    grid = ledge.st42.source_inputs(afs)[-sum(r[0] for r in ledge.st42.GRIDS):]
    return actors+grid


def decode(text, packet=None, *, key=0, goal=TARGET):
    route = next(r for r in cast.ROUTES if r.key==key)
    steps = (2 if key>=2 else 1)*(-1 if key%2 else 1)
    config = "803811E0" if key%2 else "803486A8"
    effect_site, effect_selector = ("8002F798", 2) if steps<0 else ("8002F848", 1)
    trace = d.Report(text, 199)
    for layout, start_x in enumerate((150, 320)):
        if trace.take("live-size-open", (layout,), "dddhhhh") != (
                OPENING, 2, 32, d.bits(start_x), d.bits(280), config, d.ZERO):
            raise ValueError("live size did not open the two exact normal scene bodies")
    rows = []
    for arm, (name, press, hit) in enumerate(CASES):
        release = press+18
        last_scale = ONE
        samples = []
        bind = None
        for n in range(1, VISITS+1):
            if n==release:
                if trace.take("live-size-release", (arm,), "ddddhd") != (1, 1, 2, 1, f"{route.release_sites[0]:08X}", key):
                    raise ValueError("source VM cue, stock debit or selected carrier key changed")
                site, group, step, radius, *centre = trace.take("live-size-bind", (arm,), "hddhhhh")
                if (site, group, step, radius) != ("801446C4", 6, 7, d.bits(50)):
                    raise ValueError("the original carrier did not publish the bound sphere")
                bind = {"visit": n, "group": group, "descriptor": step, "radius": radius, "centre": centre}
            if n==hit:
                if trace.take("live-size-hit", (arm, n), "hdhdddhidhh") != (
                        "8002F1D8", 0, effect_site, effect_selector, 1, 0, "8002C5D0", steps, 1, ONE, ONE):
                    raise ValueError("live pair, zero-HP writer, missing effect or size-consumer boundary changed")
            stock, x_selector, release_phase, active, carrier_phase, attack_count, token, queued, timer, *words = (
                trace.take("live-size-visit", (arm, n), "d"*9+"h"*13))
            applied, target, collider_scale, limit, radius, broad, root_y, *points = words
            expected_token = int(hit is not None and n>=hit)
            active_expected = release<=n and (hit is None or n<=hit+2)
            phase_expected = 0 if n<release else 1 if hit is None or n<=hit else 2 if n==hit+1 else 3
            if (stock, active, carrier_phase, attack_count, token, queued, timer) != (
                    2-int(n>=release), int(active_expected), phase_expected,
                    int(n>=release and (hit is None or n<=hit)), expected_token, steps&255 if n==hit else 0,
                    900-n+hit if expected_token else 0):
                raise ValueError("live size stock, carrier, contact, or timer ownership changed")
            if n==press and (x_selector, release_phase) != (44, 1):
                raise ValueError("fresh X did not enter the installed ordinary cast program")
            if n==release and (x_selector, release_phase) != (44, 3):
                raise ValueError("release did not consume the installed X subphase")
            expected_scale = size.advance(last_scale, goal) if hit is not None and n>hit else ONE
            if (applied, target, collider_scale, limit, radius) != (
                    expected_scale, goal if expected_token else ONE, expected_scale,
                    d.bits(40*d.scalar(last_scale)), d.bits(22*d.scalar(expected_scale))):
                raise ValueError("dimension refresh and current sphere radius did not keep their separate inputs")
            if not d.scalar(broad)>=d.scalar(radius):
                raise ValueError("live broad radius went below its current core")
            if n==hit and ((arm==1 and root_y!=ledge.DOWN) or (arm==2 and d.scalar(root_y)<200)):
                raise ValueError("the grounded and moving receiver cases no longer discriminate the pose")
            if packet is not None:
                packet.append((steps if n==hit else 0, timer, target, applied, collider_scale, limit, radius))
            last_scale = applied
            named = {press, release, VISITS}
            if hit is not None:
                named.update((hit-1, hit, hit+1, hit+2, hit+3, hit+9))
            if n in named:
                samples.append({"visit": n, "cast_selector": x_selector, "carrier_phase": carrier_phase if active else None,
                                "target_scale": target, "applied_scale": applied, "collider_scale": collider_scale,
                                "step_limit": limit, "core_radius": radius, "broad_radius": broad, "size_timer": timer,
                                "receiver_root_y": root_y, "receiver_sphere_centre": points[:3],
                                "carrier_root": points[3:] if active else None})
        rows.append({"case": name, "spawn_layout": int(arm!=0), "fresh_x_visit": press, "release_visit": release,
                     "receiver_jump_held_visits": 32 if arm==2 else 0,
                     "size_contact": None if hit is None else {"visit": hit, "receiver": "gg4e08:000a",
                                                                "requested_hp": 0, "receiver_hp": 180,
                                                                 "token": 1, "size_delta": steps,
                                                                "recipient_effect_requested": True,
                                                                "recipient_effect_allocated": False},
                     "bind": bind, "samples": samples})
    return rows


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live type-60 output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    for name, digest in PRIOR.items():
        s.read_metadata(s.MAPS/name, digest)
    text = s.fixture_report(fixture, dol, module, ("--live-size",), payload(afs))
    packet = []
    cases = decode(text, packet)
    result = run([Path(native).resolve(strict=True), "--live-size"],
                 input="".join(" ".join(map(str, row))+"\n" for row in [lease.profile_words(image), *packet]),
                 capture_output=True, text=True, timeout=20)
    if (result.returncode or result.stderr or
            result.stdout != "Live size consumers: 189 step limits and 189 sphere core radii PASS\n"):
        raise ValueError(f"portable live size lease or dimensions did not match: {result.stderr.strip()}")
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-live-type60", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256,
            "source_stage_member": ledge.st42.MEMBER, "source_report_sha256": sha256(text.encode("ascii")).hexdigest(),
            "opening": OPENING, "stock_channel": 2,
            "actors": [d.actor(r) for r in PAIR], "world_visits": len(packet),
            "portable_step_limits": len(packet), "portable_core_radii": len(packet), "cases": cases,
        }, expanded=("actors", "cases")))
    print("Live type-60: two zero-HP size contacts, one miss, 189 world visits")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(name, type=Path)
    export(**vars(parser.parse_args()))
