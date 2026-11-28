"""Join the selected original flat landing probe and recovery handlers."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_remote_post_hit as post

s, geometry, receivers = post.s, post.geometry, post.receivers
POST = "gg4e08-remote-post-hit.json"
PRIOR = {**post.PRIOR, POST: "506d3ee1b7d562675bc177dc61e3ec7e4b7b1e468edf98865b42a1f9c2aa7cd8"}
TEXT = (
    (0x800677B0, 544, "09ab80886742547a9862056d729a3b23984007549f8cd636ea2d5cf3e63bf246"),
    (0x8003E0A8, 844, "4310809c29ad48750521ad16c4e2f47192b2c69b1d3dc357d613870af21d1708"),
    (0x8004D08C, 360, "ba2fb11f03cbfae5126e2f32f33bae5fe2b01840191bd77d8e7348a507ae97e7"),
    (0x8005D258, 572, "6d96107b6116383f462de4bea0ef5ab408276d1ec339bafb81984cc066238873"),
    (0x8005D494, 1348, "c5d1e3f07f83af0c3147de6754948fe062778cacea9e5a0e3ac1f54a5407a88d"),
    (0x800670DC, 564, "6c6a07dc509880f833baaa6e15c2115ba88791863783bf67d314910f4a856c22"),
)
bits, f32, rounded, values = post.bits, post.f32, post.rounded, post.values
ZERO, ONE = post.ZERO, post.ONE
HALF, DRAG, OFFSET_GAIN = "3F000000", "3F733333", "3F333333"
APPROACH_THRESHOLD = "2EDBE6FE"
UP = (ZERO, ONE, ZERO)


def verify_source(image):
    post.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x8005CDA0, 0x800677B0), (0x800677F0, 0x8003E0A8),
                         (0x80055ED0, 0x8004D08C), (0x80048700, 0x8004D08C),
                         (0x8005D308, 0x8003D6E4), (0x8005D474, 0x800670DC),
                         (0x8005D424, 0x8004CD24), (0x8005D448, 0x8005EC04), (0x8005D9B0, 0x8006A474)):
        s.link(image, site, target)
    for address, word in ((0x802D35CC, "8005D258"), (0x802D35D0, "8005D494"), (0x80437460, HALF),
                          (0x80437468, DRAG), (0x80437104, HALF), (0x80437134, OFFSET_GAIN),
                          (0x804375F8, APPROACH_THRESHOLD)):
        if image.read(address, 4, "data").hex().upper() != word:
            raise ValueError("landing dispatch or scalar operands changed")


def offset_writer(rows, visit, seat, consumed, incoming_y, offset_input):
    callers = ("80055ED4", "80048704") if (visit, seat) == (51, 2) else ("80055ED4",)
    out = []
    first_operands = None
    for i, caller in enumerate(callers):
        y, before, after = rows.take("remote-landing-offset", (visit, seat, i, caller), 3)
        a = rows.take("remote-landing-offset-operands", (visit, seat, i), 11)
        if i and a != first_operands:
            raise ValueError("Tau's second offset writer changed its pose input instead of just the root")
        first_operands = a
        bone_y, hip_y, adjustment, foot_clearance, weight = values([a[0], *a[2:6]])
        root_y = f32(y)
        # On these bounded binary32 operands the intermediate binary64
        # multiply/add represents the two selected source fused expressions.
        centre = rounded(bone_y-.5*adjustment)
        hip = rounded(.5*rounded(hip_y-root_y)+root_y)
        if a[6] != "2" or any(not re.fullmatch(r"\d{1,2}", n) or int(n)>=20 for n in (a[1], a[7], a[9])):
            raise ValueError("landing offset changed its logical joint probes")
        foot_points = values(a[8:11:2])
        lowest = min(centre, hip, *(rounded(foot-foot_clearance) for foot in foot_points))
        expected = bits(max(0, rounded(rounded(lowest-root_y)*rounded(f32(OFFSET_GAIN)*weight))))
        if expected != after or (out and out[-1]["offset_bits"] != before):
            raise ValueError("landing actor collider offset no longer matches its observed producer")
        if offset_input is not None:
            offset_input.append([y, a[0], *a[2:6], *a[8:11:2], after])
        out.append({"caller_return_pc": caller, "root_y_bits": y, "previous_bits": before, "offset_bits": after,
                    "hip_probe_joint": int(a[1]), "foot_probe_joints": [int(a[7]), int(a[9])]})
    if out[-1]["offset_bits"] != consumed or (len(out)>1 and out[-1]["root_y_bits"] != incoming_y):
        raise ValueError("landing comparison did not consume the writer's current offset")
    return out


def floor_case(rows, visit, seat, admitted, landing_input):
    a = rows.take("remote-landing-floor", (visit, seat), 17)
    candidate, prior_root = a[:3], a[3:6]
    clearance, offset, previous_offset = a[6:9]
    if tuple(a[9:]) != (ZERO, ZERO, "00", "00", ZERO, *UP):
        raise ValueError("landing cut is not the flat, unattached, no-callback query")
    y = f32(candidate[1])
    collider = rounded(y+f32(offset))
    if y>=0 or y>=f32(prior_root[1]) or (collider<=0) != admitted:
        raise ValueError("landing threshold does not match the scoped descending branch")
    result = rows.take("remote-landing-floor-result", (visit, seat, int(admitted)), 6)
    expected = [candidate[0], bits(0-f32(offset)) if admitted else candidate[1], candidate[2]]
    if result[:3] != expected or result[3:] != expected:
        raise ValueError("landing plane replay changed regular output or the end-visit position")

    def supply(start, offset_bits, verdict, observed):
        if landing_input is not None:
            landing_input[1].append([*candidate, *start, offset_bits, a[13], *a[14:17], str(verdict), *observed])

    supply(prior_root, offset, 1 if admitted else 2, result[:3])
    equal = bits(-y)
    just_above = f"{int(equal,16)+1:08X}"
    arms = ((ZERO, 1, ZERO), (equal, 1, candidate[1]), (just_above, 0, candidate[1]), (equal, 0, candidate[1]))
    for arm, (word, ret, result_y) in enumerate(arms):
        observed = rows.take("remote-landing-floor-control", (visit, seat, arm, word, ret), 3)
        if observed != [candidate[0], result_y, candidate[2]]:
            raise ValueError("landing flat-plane control changed its root")
        start = [prior_root[0], bits(y-1), prior_root[2]] if arm == 3 else prior_root
        supply(start, word, 1 if ret else 3 if arm == 3 else 2, observed)
    writers = offset_writer(rows, visit, seat, offset, candidate[1], None if landing_input is None else landing_input[0])
    early = None
    if visit == 51 and seat == 2:
        prefix = writers[0]["offset_bits"]
        if rounded(y+f32(prefix)) > 0:
            raise ValueError("Tau's earlier offset no longer distinguishes its landing")
        early = [candidate[0], bits(0-f32(prefix)), candidate[2]]
        observed = rows.take("remote-landing-early-offset-control", (visit, seat, prefix, 1), 3)
        if observed != early:
            raise ValueError("earlier offset control changed its accepted root")
        supply(prior_root, prefix, 1, observed)
    return {"visit_from_x": visit, "seat": seat, "candidate_root_bits": candidate, "clearance_bits": clearance,
            "floor_height_bits": ZERO, "world_y_offset_bits": offset, "previous_world_y_offset_bits": previous_offset,
            "collider_y_bits": bits(collider), "accepted": admitted, "published_root_bits": expected,
            "offset_writers": writers, "with_early_offset_root_bits": early,
            "controls": {"zero_offset_accepts": True, "descending_equality_accepts": True,
                                                  "one_ulp_above_refuses": True, "rising_equality_refuses": True}}


def recovery_case(rows, visit, seat, handoff, sin_yaw, cos_yaw):
    a = rows.take("remote-landing-state", (visit, seat, 0), 22)
    age = visit-handoff
    shortcut = None
    if age == 4:
        changed = rows.take("remote-landing-state", (visit, seat, 3), 22)
        if (a[19] != ZERO or a[:3] != ["03", "0A", "3E"] or changed[:3] != ["00", "0B", "3E"]
                or changed[16] != "00" or changed[19] != "00000200"):
            raise ValueError("held-word landing shortcut no longer selects recovery without returning idle")
        shortcut = {"visit_from_handoff": age, "held_word_bits": changed[19], "selected_subtype": 11}
    b, retained = [rows.take("remote-landing-state", (visit, seat, phase), 22) for phase in (1, 2)]
    for row in (a, b, retained):
        if (any(not re.fullmatch(r"[0-9A-F]{2}", w) for w in row[:5]+row[16:19])
                or any(not re.fullmatch(r"[0-9A-F]{8}", w) for w in row[5:16]+row[19:21])
                or not re.fullmatch(r"[0-9A-F]{4}", row[21])):
            raise ValueError("landing/recovery phase observation domain")
    if b != retained:
        raise ValueError("direct recovery leaf differs from full regular visit")
    phase = age if age < 4 else 0 if age in (8, 15) else 3
    expected_phase = [f"{phase:02X}", "0A" if age<8 else "0B", "3E" if age<15 else "01", "01" if age<10 else "00"]
    if b[:4] != expected_phase or b[6:9] != [ZERO]*3 or b[14] != ZERO or b[20] != ZERO:
        raise ValueError("landing or recovery changed its phase, speed, floor or offset")
    if age in (8, 15) and (a[16], b[16]) != ("00", "01"):
        raise ValueError("ordinary landing/recovery transition did not see its observed program end")
    vx = f32(b[5])
    if age in (1, 2):
        factor = HALF if age==1 else DRAG
        if b[5] != bits(f32(a[5])*f32(factor)) or b[11] != "3FC00000":
            raise ValueError("ground slide speed must be updated before travel")
    elif vx:
        raise ValueError("ground slide did not stop before recovery")
    x, _, z = values(a[13:16])
    if b[13:16] != [bits(x+rounded(vx*sin_yaw)), ZERO, bits(z+rounded(vx*cos_yaw))]:
        raise ValueError("landing root must use the changed planar speed")
    return ({"from_handoff": age, "phase": phase, "subtype": int(b[1],16), "lower_state": int(b[2],16),
             "pose_ground_mode": int(b[3],16), "speed_bits": b[5], "pose_rate_bits": b[11],
             "root_bits": b[13:16], "idle_lane_live": b[10]!=ZERO, "program_end": int(b[16],16)}, shortcut)


def decode(text, prior, descriptors, *, landing_input=None):
    if not text.isascii() or len(text)>250_000:
        raise ValueError("landing source report extent")
    old, extra = [], []
    for line in text.splitlines():
        (extra if line.startswith("remote-landing-") else old).append(line)
    landed = post.decode("\n".join(old), prior, descriptors)
    if json.dumps(landed, sort_keys=True) != json.dumps(prior[POST]["cases"], sort_keys=True):
        raise ValueError("landing observation changed the post-hit continuation")
    report = receivers.Report("\n".join(extra), 40_000)
    by_seat = {row["seat"]: row for row in prior[POST]["cases"]}
    probes, phases, shortcuts = [], {i: [] for i in range(3)}, []
    for visit in range(1, post.LAST+1):
        for seat, row in sorted(by_seat.items()):
            handoff = row["launch_to_landing_handoff_visit"]
            if visit in (handoff, row["first_nonpositive_ballistic_y_visit"]):
                probe = floor_case(report, visit, seat, visit==handoff, landing_input)
                if probe["accepted"] and probe["published_root_bits"][1] != row["handoff_y_bits"]:
                    raise ValueError("landing result did not reach the joined root")
                probes.append(probe)
            elif handoff < visit <= handoff+15:
                phase, shortcut = recovery_case(report, visit, seat, handoff, *values(row["source_axes_bits"][:2]))
                phases[seat].append(phase)
                if shortcut is not None:
                    shortcuts.append({"seat": seat, **shortcut})
    report.done()
    if len(probes) != 4 or len(shortcuts) != 3:
        raise ValueError("landing comparison changed its inlets")
    for seat, items in phases.items():
        if ([p["idle_lane_live"] for p in items] != [False]*9+[True]*6
                or items[-1]["root_bits"] != by_seat[seat]["root_at_return_bits"]):
            raise ValueError("recovery idle lane and lower state must rejoin independently")
    return probes, phases, shortcuts


def check_landing_probe(executable, offsets, contacts):
    executable = Path(executable).resolve(strict=True)
    packet = "\n".join(" ".join(row) for row in (*offsets, *contacts))+"\n"
    result = run([executable, "--source-landing"], input=packet, capture_output=True, text=True, timeout=20)
    if (result.returncode or result.stderr
            or result.stdout != "Flat landing: 5 exact offsets, 12 exact roots and 9 untouched refusals PASS\n"):
        raise ValueError("portable flat landing probe refused or failed: "+result.stderr.strip())


def export(dol, afs, fixture, module, output, *, landing_probe=None):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote landing output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-landing",), payload)
    landing_input = ([], []) if landing_probe is not None else None
    probes, phases, shortcuts = decode(trace, prior, descriptors, landing_input=landing_input)
    if landing_probe is not None:
        check_landing_probe(landing_probe, *landing_input)
    blob = s.encode({
        "kind": "gf-retail-remote-landing", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "floor_probes": probes,
        "recovery": [{"seat": seat, "visits": rows} for seat, rows in sorted(phases.items())],
        "landing_held_word_controls": shortcuts,
        "notes": [
            "The flat, unattached floor query and actual subtype-5 calls remain distinct. The probe consumes the current pose-derived collider offset, not just actor root height.",
            "Tau's extra offset producer at visit 51 uses the same sampled joints at the attempted root. Keeping the earlier offset lets the same floor probe accept.",
            "The landing and recovery leaves match the full visits on these inputs. The held-word control is a discarded direct handler call, not an authorized pad trace or generalized recovery timer.",
            "No native landing policy, runtime receiver or retail key 19/20 is bound.",
        ],
    }, expanded=("floor_probes", "recovery", "landing_held_word_controls"))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    result = {"sha256": sha256(blob).hexdigest(), "floor_probes": len(probes),
              "recovery_visits": sum(len(r) for r in phases.values()), "held_word_controls": len(shortcuts)}
    if landing_probe is not None:
        result["portable_flat_match"] = {"offsets": 5, "roots": 12, "untouched_refusals": 9}
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--landing-probe", type=Path, help="also compare the observed offset and floor rows to the portable test")
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output, landing_probe=args.landing_probe),
                     sort_keys=True))
