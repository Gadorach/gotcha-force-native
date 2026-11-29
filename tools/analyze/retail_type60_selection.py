"""Separate admitted narrow pairs from the original type-60 rank and choice."""
import argparse
from hashlib import sha256
from math import dist, isfinite
from pathlib import Path
from subprocess import run

from tools.analyze import retail_type60_turn_contact as contact

flight, s, d = contact.flight, contact.s, contact.d
TURN = "gg4e08-type60-turn-contact.json"
PRIOR = {TURN: "d9bc043852eaf1b8c54058cec7d41b7d7ddb3f1363a9306f6748e40b8152ccd9", **contact.PRIOR}
TEXT = (
    (0x8020BC88, 40, "a5dc9dd558d92f78fdebc97036e9c4e9b250a0f57eed1b449a8515f13c029e74"),
    (0x80031E50, 224, "b9787b69550f502fe5cda0e433a80ee1b1eb949399575b921287b52d40a72d7b"),
    (0x80030490, 112, "a395c9c1f3da5874d3ddfc9b2a710408a80620ba356a16412fc1c5aa1d8b8716"),
    (0x80039F6C, 240, "ea15e86d0428a669821b13e9d6131da6e5c4947d84970604cea6527186912e23"),
    (0x80030A3C, 500, "1ff2ec862efab07116aec009d66069576989fabac84f30bdeb2473c5b6472a63"),
    (0x8002FD7C, 832, "88d85748f4401cc2a4be18a7c321b2051d29f8e8d284525a611aa91cefa71247"),
)
SITES = {
    "st42": (("unlocked-miss", 0, 27), ("grounded-contact", 1, 35), ("grounded-contact", 1, 36),
             ("jumping-contact", 2, 40), ("jumping-contact", 2, 41)),
    "st03": (("ledge-contact", 1, 35), ("ledge-contact", 1, 36)),
}
ROW_COUNTS = {"st42": 35, "st03": 21}


def verify_source(image):
    contact.verify_source(image)
    s.verify_text(image, TEXT)
    for site, entry in ((0x8002DC58, 0x8002FD7C), (0x8002DCEC, 0x80039F6C),
                        (0x8002DD68, 0x80030348), (0x8002DD8C, 0x80030490), (0x8002DDB8, 0x8020BC88)):
        s.link(image, site, entry)
    for address, data in ((0x80436F98, "4DBEBC20"), (0x802CFF78, "82"), (0x802CFF7A, "07"),
                          (0x802CFF34, "80030A3C"), (0x802CFF48, "80031E50")):
        if image.read(address, len(data)//2, "data").hex().upper() != data:
            raise ValueError("the swept nearest sentinel or category dispatch changed")


def indices(mask):
    return [i for i in range(18) if mask&(1<<i)]


def decode(text, stage, prior, packet):
    if not text.isascii() or len(text)>65_536:
        raise ValueError("type-60 selection report extent")
    old, new = [], []
    for line in text.splitlines(keepends=True):
        (new if line.startswith(("type60-select:", "type60-candidate:", "type60-rank:")) else old).append(line)
    if sha256("".join(old).encode("ascii")).hexdigest() != prior["source_reports"][stage]:
        raise ValueError("selection sampling altered the previous turn/contact report")
    trace = d.Report("".join(new), ROW_COUNTS[stage])
    expected = {(r["case"], r["visit"]): r for r in prior["contacts"] if r["stage"]==stage}
    results = []
    for name, arm, visit in SITES[stage]:
        hit, *fields = trace.take("type60-select", (arm, visit), "d"+"h"*5+"dd")
        *masks, winner, count = fields
        relation, broad, broad_pass, narrow, ranked = (int(m, 16) for m in masks)
        earlier = expected.get((name, visit))
        if (max(relation, broad, broad_pass, narrow, ranked) >= 1<<18 or broad & ~relation or broad_pass & ~broad
                or broad_pass!=narrow or narrow.bit_count()!=count or ranked & ~narrow
                or hit!=int(bool(earlier)) or bool(winner)!=bool(hit) or winner>18 or (winner and not ranked&(1<<(winner-1)))):
            raise ValueError("the bounded original shape gates or selected handle changed")
        candidates = {}
        for i in indices(narrow):
            side, descriptor, kind, admitted, *words = trace.take("type60-candidate", (arm, visit, i), "d"*4+"h"*20)
            selected, radius, start, end = words[:3], words[3], words[4:7], words[7:10]
            core, centre, p0, p1 = words[10], words[11:14], words[14:17], words[17:20]
            if (not all(isfinite(d.scalar(w)) and abs(d.scalar(w))<=20_000 for w in words)
                    or side!=1 or descriptor>15 or kind not in (0, 2) or admitted!=int(bool(ranked&(1<<i)))
                    or radius!=d.bits(50) or not 0<d.scalar(core)<=300 or (not admitted and selected!=[d.ZERO]*3)
                    or (kind==0 and (p0!=[d.ZERO]*3 or p1!=[d.ZERO]*3))):
                raise ValueError("the captured Patra/Sasuke kernel geometry changed")
            candidates[i] = {"slot": i, "receiver_descriptor": descriptor, "receiver_kind": kind,
                             "attack_core_radius": radius, "sweep_start": start, "sweep_end": end,
                             "receiver_core_radius": core, "receiver_centre": centre,
                             "receiver_endpoints": [p0, p1] if kind==2 else None, "narrow_accepted": bool(admitted),
                             "kernel_selected_point": selected if admitted else None}
        rank_order, rows = indices(ranked), []
        wrong_point_slot = None
        wrong_score = 400_000_000.
        for i in rank_order:
            score, *words = trace.take("type60-rank", (arm, visit, i), "h"*7)
            receiver, start = words[:3], words[3:]
            candidate = candidates[i]
            selected_point = candidate["kernel_selected_point"]
            if (receiver!=candidate["receiver_centre"] or start!=candidate["sweep_start"]
                    or not 0<=d.scalar(score)<=400_000_000):
                raise ValueError("the ranking call did not consume receiver centre and sweep start")
            alternate = dist(tuple(map(d.scalar, selected_point)), tuple(map(d.scalar, start)))**2
            if alternate<=wrong_score:
                wrong_point_slot, wrong_score = i, alternate
            candidate["live_squared_score"] = score
            rows.append((f"{i:08X}", score, *words, *selected_point))
        selected = candidates[winner-1] if winner else None
        if earlier and ((selected["receiver_descriptor"], selected["kernel_selected_point"]) != (
                earlier["contact_receiver_descriptor"], earlier["selected_point"]) or winner-1==wrong_point_slot):
            raise ValueError("the winning shape and point no longer distinguish centre-based rank from point-distance")
        packet.append((f"{len(rows):08X}", f"{winner:08X}", f"{0 if wrong_point_slot is None else wrong_point_slot+1:08X}"))
        packet.extend(rows)
        results.append({"stage": stage, "case": name, "visit": visit, "relation_eligible": masks[0],
                        "broad_reached": masks[1], "broad_accepted": masks[2], "narrow_reached": masks[3],
                        "narrow_accepted": masks[4], "rank_order": rank_order, "candidates": list(candidates.values()),
                        "selected_slot": winner-1 if winner else None,
                        "selected_descriptor": selected["receiver_descriptor"] if selected else None,
                        "point_distance_substitute_descriptor": (candidates[wrong_point_slot]["receiver_descriptor"]
                                                                if wrong_point_slot is not None else None)})
    return results


def export(dol, afs, fixture, module, native, output):
    if output.exists() or output.is_symlink():
        raise FileExistsError("type-60 selection output already exists")
    dol, module = (p.resolve(strict=True) for p in (dol, module))
    verify_source(s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256))
    prior = s.read_metadata(s.MAPS/TURN, PRIOR[TURN])
    stages = (("st42", "--type60-selection", flight.live.payload(afs)),
              ("st03", "--type60-ledge-selection",
               flight.live.actor_payload(afs)+b"".join(flight.ledge.short.stage_inputs(afs)[446])))
    packet, cases, reports = [], [], {}
    for stage, mode, payload in stages:
        text = s.fixture_report(fixture, dol, module, (mode,), payload)
        reports[stage] = sha256(text.encode("ascii")).hexdigest()
        cases.extend(decode(text, stage, prior, packet))
    result = run([native.resolve(strict=True), "--source"], capture_output=True, text=True, timeout=20,
                 input="".join(" ".join(row)+"\n" for row in packet))
    if (result.returncode or result.stderr or
            result.stdout!="Carrier selection: seven live rankings, three selected receivers PASS\n"):
        raise ValueError("portable carrier selection did not match: "+result.stderr.strip())
    with output.open("xb") as stream:
        stream.write(s.encode({
            "kind": "gf-retail-type60-selection", "revision": 1, "prior_receipts": PRIOR,
            "source_dol_sha256": s.SOURCE_SHA256, "source_afs_sha256": s.AFS_SHA256, "source_reports": reports,
            "live_key": 0, "nearest_initial_score": d.bits(400_000_000), "narrow_replays": sum(len(r["candidates"]) for r in cases),
            "portable_scores": sum(len(r["rank_order"]) for r in cases), "cases": cases,
        }, expanded=("cases",)))
    print("Original type-60 selection: seven visits, 37 narrow probes, 12 scored candidates and three matched winners")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for arg in ("dol", "afs", "fixture", "module", "native", "output"):
        parser.add_argument(arg, type=Path)
    export(**vars(parser.parse_args()))
