"""Follow each paid normal p076 rifle across two loaded opposing actors."""
import argparse
from hashlib import sha256
from pathlib import Path
from subprocess import run

from tools.analyze import retail_live_b_p076 as rifle

s = rifle.s
PRIOR = {**rifle.PRIOR, "gg4e08-live-b-p076.json": "3e0e6789913f22efef6b25d704d34f26bd7e2c1ed7d7c4d9b82983cfd0455d47"}
WINDOW, CUE, PRESS = rifle.WINDOW, rifle.CUE, rifle.PRESS
RECEIVERS = ("81020000", "81023C00")


def decode(text, pilot, on_ray, packet):
    if not text.isascii() or len(text) > 120_000:
        raise ValueError("live rifle team report extent")
    lines = iter(text.splitlines())

    def take(tag, shape):
        return rifle.carrier.stock.fields(next(lines, ""), tag, shape)

    if next(lines, "").split() != ["stock-open:", f"{pilot.model:04X}", "174", "0", "5", "300", rifle.CONFIG, "0"]:
        raise ValueError("live rifle team normal opening changed")
    keys = [key for _, key in pilot.calls]
    length = len(keys)
    if length == 1:
        desc, first, second, unpublish, retired = 26, 55, 58, 109, 144
    else:
        desc, first, second = 28, 68, 72
        unpublish, retired = (135, 163) if on_ray else (134, 162)
    if take("rifle-arm", "dd") != (2, desc):
        raise ValueError("live rifle team opening pool changed")
    events, shots, samples = [], [], []
    last_roots = None
    for n in range(1, WINDOW+1):
        visit, pressed, count, attacks, *state = take("stock-visit", "ddddddhddh")
        calls = [(0, "80055D08")]
        if n == PRESS:
            calls += [(1, "8006A37C")]
        if n == CUE:
            calls += [(2, f"{rifle.DEBIT:08X}"), *((3, f"{pc:08X}") for pc, _ in pilot.calls)]
        if (visit, pressed, count) != (n, int(n == PRESS), len(calls)):
            raise ValueError("live rifle team stock or input extent changed")
        packet.append((count, *state[:3]))
        for kind, site in calls:
            k, pc, *cut = take("stock-call", "dhddhhdd")
            if (k, pc) != (kind, site) or tuple(cut[3:]) != (rifle.carrier.stock.ONE, 0, 0):
                raise ValueError("live rifle team debit, fanout or refill inlet changed")
            packet.append((k, *cut))
        packet.append(tuple(state[3:]))
        landed = n == first or (on_ray and n == second)
        accepted = (int(n >= first), int(on_ray and n >= second))
        if landed:
            seat = int(n == second)
            for i, key in enumerate(keys):
                if take("rifle-hp", "dhhdh") != (i, "8002F1D8", RECEIVERS[seat], 8, rifle.CARRIER_ADDRESSES[i]):
                    raise ValueError("live rifle team HP call lost its carrier or receiver")
                events.append({"visit": n, "key": key, "token": i+1, "receiver_seat": (0, 2)[seat], "hp_requested": 8})
        row = take("rifle-visit", "d"*9+2*("d"*7+"h"*4))
        mask, cells, shapes, descriptors, hp, token, cursor, credit, loss, *objects = row
        active = length if CUE <= n < retired else 0
        published = length if CUE <= n < unpublish else 0
        damage = tuple(8*length*z for z in accepted)
        if (attacks, mask, cells, shapes, descriptors, hp, token, cursor, credit, loss) != (
                published, (1 << published)-1, 2-active, 2-published, desc-active,
                180-damage[0], accepted[0], length*accepted[0], sum(damage), damage[0]):
            raise ValueError(f"live rifle team first HP, total credit, or custody changed: {pilot.borg}/{n}")
        roots = []
        for i in range(2):
            cell = objects[i*11:(i+1)*11]
            if n < CUE or i >= length:
                if cell != [0]*7+[rifle.ZERO]*4:
                    raise ValueError("unexpected live rifle team cell")
                continue
            phase = 1 if n < unpublish else 2 if n < retired-1 else 3
            timer = 300-(min(n, unpublish-1)-CUE)
            if cell[:7] != [int(n < retired), phase, 2 if n >= unpublish else 0,
                            timer, 16*int(landed), i+1, keys[i]]:
                raise ValueError(f"live rifle team key, token or stage tail changed: {pilot.borg}/{n}")
            roots.append(cell[7:10])
        if n in (first+1, second+1) and any(a == b for a, b in zip(roots, last_roots, strict=True)):
            raise ValueError("live rifle team carrier did not move after contact")
        last_roots = roots
        if n <= rifle.CLOSE_WINDOW:
            rifle.action_observation(take, n, False)
        seen, hp2, token2, cursor2, loss2, x, y, z = take("rifle-team", "dddddhhh")
        if (seen, hp2, token2, cursor2, loss2) != (n, 180-damage[1], accepted[1], length*accepted[1], damage[1]):
            raise ValueError("live rifle team second HP or token history changed")
        if n == 1 and (x, y, z) != (("44700000", "43F15FAF", "453DB000") if on_ray else ("44AF0000", "43F0CB27", "453DB000")):
            raise ValueError("live rifle team declared receiver layout changed")
        if n == CUE:
            shots = [{"key": key, "token": i+1, "launch_root": roots[i]} for i, key in enumerate(keys)]
        if n in (CUE, first, first+1, second, second+1, unpublish, retired):
            samples.append({"visit": n, "published_attacks": attacks, "receiver_hp": [hp, hp2],
                            "received": [loss, loss2], "credit": credit, "free_carriers": cells,
                            "free_descriptors": descriptors, "stock": state[3:]})
    if next(lines, None) is not None:
        raise ValueError("excess live rifle team report rows")
    return {"layout": "on-ray" if on_ray else "offset", "paid_visit": CUE, "carriers": shots, "hp_calls": events,
            "shape_return_visit": unpublish, "carrier_and_descriptor_return_visit": retired, "samples": samples,
            "source_report_sha256": sha256(text.encode("ascii")).hexdigest()}


def receipt(pilots):
    return s.encode({
        "kind": "gf-retail-live-rifle-team", "revision": 1, "controller_profile": rifle.PROFILE,
        "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR,
        "stage": "st42", "receiver_seats": [0, 2], "receiver": "gg4e08:000a",
        "matched_stock_world_visits": WINDOW*8, "paid_debits": 8, "factory_requests": 12, "pilots": pilots,
    }, expanded=("pilots",))


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("live rifle team output already exists")
    dol = dol.resolve(strict=True)
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    prior = {name: s.read_metadata(s.MAPS/name, digest) for name, digest in PRIOR.items()}
    rifle.verify_source(image, prior)
    packet, pilots = [], []
    for i, (pilot, payload) in enumerate(zip(rifle.INLETS, rifle.payloads(afs), strict=True)):
        cases = []
        for mode in ("team", "offset"):
            report = s.fixture_report(fixture, dol, module, (f"--live-rifle-{mode}-{i}",), payload)
            cases.append(decode(report, pilot, mode == "team", packet))
        pilots.append({"borg": pilot.borg, "member_sha256": pilot.member_sha,
                       "ordered_requests": [{"key": key, "site": f"{pc:08X}"} for pc, key in pilot.calls], "cases": cases})
    result = run([native.resolve(strict=True), "--rifle-team"], input="".join(" ".join(map(str, r))+"\n" for r in packet),
                 capture_output=True, text=True, timeout=20)
    if result.returncode or result.stderr or result.stdout != "Live p076 team B: 1760 visits, 8 debits and 12 requests PASS\n":
        raise ValueError("portable rifle team stock did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(receipt(pilots))
    print(result.stdout, end="")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
