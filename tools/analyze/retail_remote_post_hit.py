"""Join key-20 reaction seeding, airborne motion, pose and recovery clocks."""
import argparse
from dataclasses import dataclass
from hashlib import sha256
import json
import math
from pathlib import Path
import re
from subprocess import run

from tools.analyze import retail_remote_terminal_pose as terminal

s, geometry, receivers = terminal.s, terminal.geometry, terminal.receivers
TERMINAL = "gg4e08-remote-terminal-pose.json"
PRIOR = {**terminal.PRIOR, TERMINAL: "8b8ae872ec01cbcd7dfa1d0439bda95fb94336436b9c2da3347be70051d7f073"}
LAST = 100
HITS = {2: (1, 220, 4), 3: (2, 60, 4), 8: (0, 180, 17)}
TEXT = (
    (0x80055568, 292, "4ef4d2db70068dec76e280773b3d58c546452599966914bffd4f8cbaf56472c7"),
    (0x80065E24, 32, "9eeacde86f911fe17bd35c7b61866c80cf75f2b58b7152242c7dd5e0d7cf6745"),
    (0x8005C694, 348, "9bf7fda439176e6b1264d4f63736c71ea95b7478df8f00be3b08b77491a53814"),
    (0x8005CC00, 532, "2cf6dea5aa479d100ed1212b66c59a900f3c93d71414090f759ed8caa7d906b6"),
    (0x8005ED38, 212, "ad266c2e36ef530ec801b109743f6c35590f9b296329d11652c0b22ba0c8e2e6"),
    (0x80067310, 328, "cc123f004b6498c9df6beec59bfa70edc543dc2aa6981074c40be0f27f713a54"),
)
bits, f32, rounded, values = geometry.bits, geometry.f32, geometry.rounded, geometry.values
ZERO, ONE, TWO = "00000000", "3F800000", "40000000"
DECEL, GRAVITY, DAMP = "BDCCCCCD", "BF99999A", "3F4CCCCD"


@dataclass(frozen=True)
class State:
    words: tuple[str, ...]

    @property
    def hp(self):
        return int(self.words[0])

    @property
    def token(self):
        return int(self.words[1])

    @property
    def root(self):
        return self.words[2:5]

    @property
    def previous_root(self):
        return self.words[5:8]

    @property
    def velocity(self):
        return self.words[11:15]

    @property
    def motion_yaw(self):
        return self.words[22]

    @property
    def lower(self):
        return int(self.words[28], 16)

    @property
    def ground_mode(self):
        return int(self.words[31], 16)

    @property
    def subtype(self):
        return int(self.words[34], 16)

    @property
    def local_digest(self):
        return self.words[-1]

    @property
    def idle_lanes_live(self):
        return self.words[38] != ZERO and self.words[39] != ZERO


def state(report, visit, seat, phase):
    words = report.take("remote-post-hit", (visit, seat, phase), 50)
    if (any(not re.fullmatch(r"\d{1,5}", k) for k in words[:2])
            or any(not re.fullmatch(r"[0-9A-F]{4}", k) for k in words[16:23])
            or any(not re.fullmatch(r"[0-9A-F]{2}", k) for k in words[23:36])
            or any(not re.fullmatch(r"[0-9A-F]{8}", k) for k in words[36:49])
            or not re.fullmatch(r"[0-9A-F]{16}", words[49])):
        raise ValueError("post-hit state field domain")
    values(words[2:16]+words[40:49])
    return State(tuple(words))


def verify_source(image):
    terminal.idle.verify_source(image)
    s.verify_text(image, TEXT)
    for site, target in ((0x80065E30, 0x8005C694), (0x8005CC58, 0x8005ED38), (0x8005CD8C, 0x80067310),
                         (0x80067350, 0x80045204), (0x8006737C, 0x80045238)):
        s.link(image, site, target)
    for address, expected in ((0x802D38A0, "80065E24"), (0x802D35B8, "8005CC00"), (0x802D3674, "42200000"),
                              (0x804374CC, DECEL), (0x80437470, GRAVITY), (0x8043709C, DAMP)):
        if image.read(address, 4, "data").hex().upper() != expected:
            raise ValueError("post-hit selected path, launch table or scalar changed")


def airborne_position(body, sin_yaw, cos_yaw):
    x, y, z = values(body.root)
    speed, vertical = values(body.velocity[:2])
    return tuple(map(bits, (x+rounded(speed*sin_yaw), y+vertical, z+rounded(speed*cos_yaw))))


def decode(text, prior, descriptors, *, airborne_input=None, damped_input=None):
    if not text.isascii() or len(text) > 220_000:
        raise ValueError("post-hit report extent")
    old, motion = [], []
    for line in text.splitlines():
        (motion if line.startswith(("remote-post-hit:", "post-hit-")) else old).append(line)
    retained = geometry.decode("\n".join(old), prior, descriptors)
    if any(v != prior[receivers.GEOMETRY][k] for k, v in retained.items()):
        raise ValueError("post-hit trace changed the original area observations")
    report = receivers.Report("\n".join(motion), 185_000)
    end, pair, controls = {}, {}, {}
    for visit in range(1, LAST+1):
        for seat in range(3):
            end[visit, seat] = state(report, visit, seat, 2)
        if visit in HITS:
            seat = HITS[visit][0]
            pair[visit] = [state(report, visit, seat, phase) for phase in (0, 1)]
            axes = report.take("post-hit-launch-join", (visit, seat, "8005CC00", 4, "42200000"), 4)
            origins = [report.take("post-hit-move-control", (visit, seat, arm), 3) for arm in range(3)]
            report.take("post-hit-route", (visit, seat, 1))
            controls[visit] = axes, origins
    report.done()

    for row in prior[TERMINAL]["poses"]:
        visit, seat = row["visit_from_x"], row["seat"]
        body = pair[visit][0] if visit in HITS and HITS[visit][0] == seat else end[visit, seat]
        if list(body.root) != row["root_bits"] or body.hp != row["hp"]:
            raise ValueError("post-hit root/HP not at the corresponding retained terminal inlet")
    expected_air = [46, 47, 48]
    expected_hold = [27, 33, 31]  # subsequent visits; exclude the hit itself
    cases = []
    for hit, (seat, health, loss) in HITS.items():
        pre, after = pair[hit]
        seed = end[hit, seat]
        if not (pre.hp == health and after.hp == seed.hp == health-loss and pre.token == 0
                and after.token == seed.token == 3 and pre.lower == after.lower == 1 and seed.lower == 0x3E
                and pre.root == after.root == seed.root and pre.velocity == after.velocity == (ZERO,)*4
                and pre.local_digest == after.local_digest == seed.local_digest
                and pre.idle_lanes_live and after.idle_lanes_live and not seed.idle_lanes_live
                and after.words[19:21] == seed.words[19:21] and seed.motion_yaw == seed.words[20]
                and after.words[25:27] == seed.words[25:27] == ("04", "04")
                and seed.subtype == 5 and seed.ground_mode == 3):
            raise ValueError("post-hit HP, reaction input and motion seed crossed a phase boundary")
        axes, branches = controls[hit]
        sin_yaw, cos_yaw, cos_pitch, sin_pitch = values(axes)
        if seed.velocity != (bits(40*cos_pitch), bits(40*sin_pitch), DECEL, GRAVITY):
            raise ValueError("post-hit source trig/magnitude seed mismatch")
        next_root = end[hit+1, seat].root
        if (tuple(branches[0]) != next_root or branches[1] != branches[0]
                or branches[2][1] != branches[0][1] or branches[2] == branches[0]
                or math.dist(values(branches[2]), values(airborne_position(seed, cos_yaw, -sin_yaw))) > .00005):
            raise ValueError("changing only body yaw and changing the motion yaw no longer separate")

        air, hold, damped = [], [], 0
        before = pre
        bounded = [end[n, seat] for n in range(hit, LAST+1)]
        for i, body in enumerate(bounded):
            gate = f"{max(0, 4-i):02X}"
            if body.hp != seed.hp or body.token != 3 or body.words[25:27] != (gate, gate):
                raise ValueError("post-hit HP, token or separate four-visit contact gate changed")
            if body.ground_mode == 3:
                vel = bits(f32(before.words[42])*f32(DAMP))
                if body.words[42] != vel or body.words[41] != bits(f32(body.words[47])+f32(vel)):
                    raise ValueError("mode-3 pose spring must damp then add to current local Y")
                damped += 1
                if damped_input is not None:
                    damped_input.append([before.words[42], body.words[47], body.words[42], body.words[41]])
            if i and len(hold) == i-1 and body.local_digest == seed.local_digest:
                if body.idle_lanes_live:
                    raise ValueError("retained reaction local appeared to advance an idle lane")
                hold.append(i)
            if i and len(air) == i-1:
                predicted = airborne_position(before, sin_yaw, cos_yaw)
                if f32(predicted[1]) > 0:
                    speed, vertical = values(before.velocity[:2])
                    if (body.root != predicted or body.previous_root != before.root or body.motion_yaw != seed.motion_yaw
                            or before.words[37] != ONE or before.words[45] != ONE
                            or body.velocity != (bits(speed+f32(DECEL)), bits(vertical+f32(GRAVITY)), DECEL, GRAVITY)):
                        raise ValueError("unclipped unit-rate airborne update ceased to match")
                    air.append(i)
            before = body
        first_floor_probe = hit+len(air)+1
        landing = hit+next(i for i, body in enumerate(bounded) if body.subtype == 10)
        idle = hit+next(i for i, body in enumerate(bounded) if body.lower == 1)
        landing_slice = [end[n, seat] for n in (landing, landing+1, landing+3, landing+8, landing+10, idle)]
        if (not 0 <= landing-first_floor_probe <= 1 or idle != landing+15
                or [b.subtype for b in landing_slice] != [10, 10, 10, 11, 11, 11]
                or [b.ground_mode for b in landing_slice] != [3, 1, 1, 1, 0, 0]
                or landing_slice[0].velocity[1] != ZERO or landing_slice[2].velocity[:2] != (ZERO, ZERO)
                or any(b.velocity[:2] != (ZERO, ZERO) or b.lower != 1 or not b.idle_lanes_live or b.root != landing_slice[-1].root
                       for b in bounded[idle-hit:])
                or len(air) != expected_air[len(cases)] or len(hold) != expected_hold[len(cases)]):
            raise ValueError("post-hit flight/retention/landing schedule changed")
        if airborne_input is not None:
            # Feed the portable consumer the original seed operands and
            # observed per-visit destinations. It must integrate one
            # continuous sequence; do not substitute analytical endpoints.
            airborne_input.append([*seed.root, *axes[:2], "42200000", *axes[2:],
                                   DECEL, GRAVITY, ZERO, seed.words[48], *seed.velocity[:2]])
            airborne_input.extend([*bounded[i].root, *bounded[i].velocity[:2]] for i in air)
        cases.append({
            "hit_visit": hit, "seat": seat, "hp_after": seed.hp, "reaction_yaw_bits": seed.motion_yaw,
            "reaction_pitch_bits": seed.words[19], "body_yaw_at_seed_bits": seed.words[17],
            "source_axes_bits": axes, "launch_velocity_bits": seed.velocity[:2],
            "first_air_root_bits": next_root, "body_yaw_only_control_root_bits": branches[1],
            "motion_yaw_control_root_bits": branches[2], "exact_airborne_updates": len(air),
            "held_following_visits": len(hold), "mode3_damped_pose_updates": damped,
            "first_nonpositive_ballistic_y_visit": first_floor_probe, "launch_to_landing_handoff_visit": landing,
            "handoff_y_bits": landing_slice[0].root[1], "first_planar_stop_visit": landing+3,
            "recovery_subtype_visit": landing+8, "two_foot_mode_returns_visit": landing+10, "idle_lower_returns_visit": idle,
            "root_at_return_bits": landing_slice[-1].root,
            "trace_sha256": sha256("\n".join(" ".join(body.words) for body in bounded).encode("ascii")).hexdigest(),
        })
    return cases


def check_airborne_probe(executable, words):
    executable = Path(executable).resolve(strict=True)
    packet = "\n".join(" ".join(row) for row in words)+"\n"
    result = run([executable, "--source-airborne"], input=packet, capture_output=True, text=True, timeout=20)
    if (result.returncode or result.stderr
            or result.stdout != "Airborne reaction: 141 exact updates, 3 seeds and 3 untouched floor handoffs PASS\n"):
        raise ValueError("portable airborne probe refused or failed: "+result.stderr.strip())


def check_damped_probe(executable, words):
    packet = "\n".join(" ".join(row) for row in words)+"\n"
    result = run([Path(executable).resolve(strict=True), "--source-damped"], input=packet,
                 capture_output=True, text=True, timeout=20)
    if (result.returncode or result.stderr or result.stdout != "Reacting spring: 148 exact source samples PASS\n"):
        raise ValueError("portable damping probe refused or failed: "+result.stderr.strip())


def export(dol, afs, fixture, module, output, *, airborne_probe=None, damped_probe=None):
    output = Path(output)
    if output.exists() or output.is_symlink():
        raise FileExistsError("Remote post-hit output already exists")
    dol, module = (Path(p).resolve(strict=True) for p in (dol, module))
    image = s.DolImage(s.read_bounded(dol, 8 << 20), s.SOURCE_SHA256)
    verify_source(image)
    prior = {name: s.read_metadata(s.MAPS / name, digest) for name, digest in PRIOR.items()}
    payload, _ = geometry.policy.qualify_payload(image, afs)
    descriptors = geometry.descriptor_rows(payload, prior[geometry.REGISTRY])
    trace = s.fixture_report(fixture, dol, module, ("--world-remote-post-hit",), payload)
    airborne_input = [] if airborne_probe is not None else None
    damped_input = [] if damped_probe is not None else None
    cases = decode(trace, prior, descriptors, airborne_input=airborne_input, damped_input=damped_input)
    if airborne_probe is not None:
        check_airborne_probe(airborne_probe, airborne_input)
    if damped_probe is not None:
        check_damped_probe(damped_probe, damped_input)
    blob = s.encode({
        "kind": "gf-retail-remote-post-hit", "revision": 1, "source_dol_sha256": s.SOURCE_SHA256,
        "source_afs_sha256": s.AFS_SHA256, "prior_receipts": PRIOR, "returning_visits": LAST,
        "shared_lower_state": 62, "shared_launch_subtype": 5, "source_travel_rate": 1, "cases": cases,
        "notes": [
            "The unedited key-20 cascade supplies the three launch inlets and a neutral continuation after area resources return. Contact and late reaction activation are separate cuts.",
            "Initial source sine/cosine operands are retained explicitly. Only unit-rate airborne updates whose un-clipped endpoint stays above the floor are compared to the scalar formula.",
            "Ground mode, local-pose retention, movement heading, body yaw, landing handoff and idle return are distinct. Landing is observed, not simulated by the scalar comparison.",
            "No generalized stage contact, reaction variant, native movement, package defaults or key 19/20 binding is implied.",
        ],
    }, expanded=("cases",))
    output.parent.mkdir(parents=True, exist_ok=True)
    with output.open("xb") as stream:
        stream.write(blob)
    result = {"sha256": sha256(blob).hexdigest(), "hits": len(cases), "matched_airborne_updates":
              sum(c["exact_airborne_updates"] for c in cases), "visits": LAST}
    if airborne_probe is not None:
        result["portable_above_floor_match"] = {"seeds": 3, "updates": result["matched_airborne_updates"],
                                                 "untouched_handoffs": 3}
    if damped_probe is not None:
        result["portable_mode3_matches"] = len(damped_input)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("dol", "afs", "fixture", "module", "output"):
        parser.add_argument(name, type=Path)
    parser.add_argument("--airborne-probe", type=Path, help="also replay the exact seed and above-floor rows through the portable test")
    parser.add_argument("--damped-probe", type=Path, help="also compare mode-3 operands through the portable ground test")
    args = parser.parse_args()
    print(json.dumps(export(args.dol, args.afs, args.fixture, args.module, args.output, airborne_probe=args.airborne_probe,
                            damped_probe=args.damped_probe),
                     sort_keys=True))
