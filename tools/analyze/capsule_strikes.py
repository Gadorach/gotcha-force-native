"""Lower the vendored Capsule samurai plans to bounded native move operands.

Adapted from Capsule bd0c600, Copyright (c) 2026 Umihara Data Architects.
MIT; see third_party/capsule/LICENSE. Only the reviewed plans are accepted.
"""
from hashlib import sha256
from pathlib import Path
import struct


PLAN = Path(__file__).resolve().parents[2] / "third_party/capsule/samurai_strikes.toml"
PLAN_SHA256 = "5b44714b09fe0b132c407954fd73e3a3c935ccbb01ad20e3a5c55cdf2e2fd10d"
SONIC_SHA256 = "725a7ce3f34220704c3d003542b56cda4f2b8e74e195ce49b2816f4f944d002e"
SHOT_SHA256 = "2b09b72472701b43382fc8594b53dbb030357939b1cc514e214b60a68c0854a8"
DRIVE_UNIT = 1 / 16  # capsule_content/src/import/clip_writer.rs


def _reviewed(path, digest):
    # Local import: only conversion of a plan needs Python 3.11+.
    import tomllib
    with path.open("rb") as stream:
        raw = stream.read(8193).replace(b"\r\n", b"\n")
    if sha256(raw).hexdigest() != digest:
        raise ValueError(f"unreviewed Capsule samurai plan: {path.name}")
    return tomllib.loads(raw.decode("utf-8"))


def samurai_plans():
    return _reviewed(PLAN, PLAN_SHA256)["plans"]


def _stages(plan):
    """planned_strike.toml memory.stage: resolve a named stage once."""
    for stage in plan["stages"]:
        if "like" in stage:
            repeated, = (s for s in plan["stages"] if s.get("name") == stage["like"])
            stage = {**repeated, "sequence": stage["sequence"], "start": stage["start"],
                     "exits": stage.get("exits") or repeated["exits"]}
        yield stage


def _row(key, name, *values):
    return key + "=" + name + "|" + "|".join(f"{v:g}" for v in values)


def samurai_shot(name, *, airborne, joint, turn, ends, gravity, limit, height):
    """Lower the shared planned_shot roles and their retained travel rules."""
    source = _reviewed(PLAN.with_name("samurai_shot.toml"), SHOT_SHA256)
    plans = source["plans"]
    roles = ("shot_moving", "shot_in_step", "shot_in_air")
    if (plans["shot"].get("keeps_speed") or
            any(plans[role]["like"] != "shot" for role in roles) or
            any(source["actions"][role] != "planned_shot" for role in ("shot", *roles))):
        raise ValueError("unsupported Samurai shot inheritance")
    aim, release, fire, rest, fall = stages = tuple(_stages(plans["shot"]))
    clips = [s["sequences"]["airborne"] if airborne else s["sequence"] for s in (aim, release, rest)]
    if (clips != [f"shot_{i + (3 if airborne else 0)}" for i in range(3)] or
            any(s["heading"] != "kept" for s in stages) or release["exits"] != [{"signal": 5}] or
            fire["start"]["fires"] != "shot" or not fall["start"]["falls"] or fall["pace"]["usual"] != 0):
        raise ValueError("unsupported Samurai shot course")
    return [
        _row("shot-aim", name, joint, turn, aim["pitch_damping"]),
        _row("shot-phases", name, aim["exits"][1]["ticks"], *ends, fall["exits"][1]["ticks"],
             fall["exits"][0]["recovery"], gravity, rest["damping"]),
        _row("shot-travel", name, *(int(plans[role]["keeps_speed"]) for role in roles), limit, height),
    ]


def _sequence(commands):
    """ClipWriter::step and SequenceState::follow for finite frame waits.

    Commands come from the verified single-clip program, with no branches
    or blends. An absent drive/aim/control keeps its preceding value.
    """
    if not 1 <= len(commands) <= 40 or commands[-1] != "0001ffff":
        raise ValueError("driven strike extent or terminal wait")
    frame = 0
    controls, signals, links = [], [], []
    selected = False
    for command in commands[:-1]:
        if len(command) not in (8, 16):
            raise ValueError("invalid driven strike operation")
        op = bytes.fromhex(command)
        if len(op) != {0: 4, 1: 8, 2: 8, 3: 8, 10: 4, 17: 4}.get(op[0]):
            raise ValueError("unsupported driven strike operation")
        if op[0] == 0:
            threshold = struct.unpack_from(">h", op, 2)[0]
            if op[1] != 2 or not frame <= threshold < 599:
                raise ValueError("unsupported driven strike wait")
            # A step reads the old frame, then plays one sample.
            frame = threshold + 1
        elif op[0] == 1:
            if frame or selected or any(op[3:]):
                raise ValueError("driven strike requires a single unblended clip")
            selected = True
        elif op[0] == 2 and op[3]:
            if op[3] < 128 or not frame:
                raise ValueError("unsupported strike link")
            links.append(frame-1)  # combo-next tests the preceding clip sample
        elif op[0] == 3:
            drive, aims = struct.unpack_from(">bB", op, 1)
            controls.append((frame, drive * DRIVE_UNIT, bool(aims)))
        elif op[0] == 17:
            signals.append((frame, op[2]))
    if not selected:
        raise ValueError("missing driven strike clip")
    return controls, signals, links


def driven_steps(commands):
    controls, signals, links = _sequence(commands)
    if (links or len(controls) != 3 or len(signals) != 2 or controls[0][0] or
            controls[0][1] <= 0 or not controls[0][2] or controls[1][1:] != (0, False) or
            controls[2][1] >= 0 or controls[2][2] or not 0 < controls[1][0] < controls[2][0] or
            not 0 < signals[0][0] < signals[1][0]):
        raise ValueError("unsupported driven strike sequence")
    return controls, signals


class SamuraiStrikes:
    """Compile the shared plan once with the importing Borg's own data."""
    def __init__(self, *, turn, strike_speed):
        plans = samurai_plans()
        self.extra = {"strike_speed": strike_speed}
        self.turn = turn
        self.aim, *self.chain = _stages(plans["near"])
        self.landing = tuple(_stages(plans["near_landing"]))
        self.air = tuple(_stages(plans["near_in_air"]))

    @classmethod
    def sonic(cls, *, turn):
        borg = _reviewed(PLAN.with_name("pl0703.toml"), SONIC_SHA256)
        if (borg["projectiles"]["shot"] != {"table": "blade_wave", "volleys": [[2]]} or
                borg["projectiles"]["special"] != {"table": "placed_swing", "volleys": [[0]], "is_free": True} or
                borg["plans"]["special_in_air"]["like"] != "special" or
                any(borg["actions"][role] != "planned_special" for role in ("special", "special_in_air"))):
            raise ValueError("unsupported Samurai projectile or special inheritance")
        strikes = cls(turn=turn, strike_speed=borg["extra"]["strike_speed"])
        strikes.step = tuple(_stages(borg["plans"]["near_in_step"]))
        strikes.special = tuple(_stages(borg["plans"]["special"]))
        return strikes

    def special_drive(self, name, *, airborne, mark_wait, land_mark, rest_end, gravity, lift):
        """Lower the planned_special thrust and both paths to the common rest."""
        aim, prepare, fire, drive, miss, through, rest = self.special
        clips = tuple(s["sequences"]["airborne"] if airborne else s["sequence"] for s in (aim, prepare, rest))
        if (clips != tuple(f"special_{i + (3 if airborne else 0)}" for i in range(3)) or
                not aim["start"]["waits"] or not aim["glide"] == prepare["glide"] == fire["glide"] or
                prepare["exits"] != [{"signal": 6}] or fire["start"]["fires"] != "special" or
                fire["exits"] != [{"mark": "any"}] or drive["exits"][0] != {"touched": True, "to": ["through"]} or
                through["start"]["camera"] != "duel_from_below" or not rest["start"]["falls"] or
                rest["pitch_damping"] != .5 or rest["exits"][0]["recovery"] != rest["exits"][1]["recovery"]):
            raise ValueError("unsupported Samurai special course")
        # Capsule's first through visit combines the hit response with
        # braking. GG4E08 writes the response before the next damping visit.
        damping = miss["damping"]
        share = through["start"]["speed_share"]
        if (not damping == through["damping"] == miss["pitch_damping"] == through["pitch_damping"] or
                through["start"]["lifts"] != [{"share": share*damping, "adds": lift*damping}]):
            raise ValueError("Samurai special lift differs from the US response and first brake")
        aim_ticks = aim["exits"][0]["ticks"]
        travel = drive["exits"][1]["ticks"]
        brake = miss["exits"][0]["ticks"]
        # Entry is counted in the aim budget. The mark reads the old frame.
        release = aim_ticks - 1
        mark = release + mark_wait + 1
        rush = _row("rush", name, mark, travel, drive["start"]["thrust"], brake, miss["start"]["speed_share"],
                    through["exits"][0]["ticks"], share, lift, damping, aim_ticks, self.turn*360/65536, aim["glide"])
        tail = _row("rush-rest", name, land_mark, rest_end, gravity, rest["exits"][0]["recovery"])
        return aim["start"]["blend_ticks"], release, mark+travel+brake, rush, tail

    def step_strike(self, name, *, mark, restart, brake):
        aim, approach, spin, exit_clip, slow = self.step
        if (aim["sequence"] != "near_6" or exit_clip["sequence"] != "near_7" or
                approach["start"]["way"] != "farthest_gap" or not spin["exits"][0]["repeated"] or
                not spin["damping"] == exit_clip["damping"] == slow["damping"]):
            raise ValueError("unsupported step strike course")
        return _row("step-strike", name, self.turn, aim["exits"][1]["ticks"],
                    approach["start"]["way_ticks"], approach["exits"][0]["ticks"],
                    approach["exits"][1]["reach"], spin["start"]["speed"], spin["damping"],
                    spin["exits"][0]["ticks"], slow["start"]["speed_share"], mark, restart, brake)

    def chain_strike(self, name, index, commands, successor=None):
        """Resolve the signed link, drive renewals and event waits from the clip."""
        stage = self.chain[index]
        start = stage["start"]
        sequence = stage if index else self.aim
        controls, signals, links = _sequence(commands)
        if (sequence["sequence"] != f"near_{index}" or not stage["listens"] or
                not stage["exits"][0]["stays"] or stage["exits"][0]["link"] != "negative" or
                not controls or controls[0][0] or not controls[0][2] or controls[0][1] <= 0 or
                len(links) != int(successor is not None)):
            raise ValueError("unsupported strike chain")
        renew = stop = 0
        for frame, drive, aims in controls[1:]:
            if drive == controls[0][1] and aims and not renew and not stop and frame > 1:
                renew = frame
            elif drive == 0 and not aims and not stop and frame > renew:
                stop = frame
            else:
                raise ValueError("unsupported chain drive change")
        rows = [_row("chain-strike", name, self.turn, 0 if index else self.aim["exits"][1]["ticks"],
                     start["way_ticks"], controls[0][1], start["blind_share"], self.extra[start["highest_speed"]],
                     stage["near_reach"], stage["damping"], stage["near_damping"], stop, renew)]
        if successor is not None:
            rows.append(f"combo-next={name}|{successor}|{links[0]}")
        return rows, signals

    def landing_strike(self, name, controls):
        aim, slide, slow = self.landing
        start = slide["start"]
        # This portable form shares the two stages' damping operands.
        if any(slide[k] != slow[k] for k in ("near_reach", "damping", "near_damping")):
            raise ValueError("unsupported change in strike damping")
        if controls[2][1] != slow["start"]["acceleration_share"]:
            raise ValueError("sequence brake differs from Capsule acceleration share")
        return _row("landing-strike", name, self.turn, aim["exits"][1]["ticks"], start["way_ticks"],
                    controls[0][1], start["blind_share"], self.extra[start["highest_speed"]],
                    slide["near_reach"], slide["damping"], slide["near_damping"], controls[1][0], controls[2][0],
                    slow["start"]["acceleration_share"])

    def air_strike(self, name, *, joint, hold, renew, fall, gravity, limit, height):
        aim, fly, strike, thrust, drop = self.air
        if (thrust["start"]["thrust"] != fly["flight"]["speed"] or
                not strike["damping"] == thrust["damping"] == drop["damping"]):
            raise ValueError("unsupported change in flight thrust or damping")
        return _row("air-strike", name, joint, self.turn, aim["exits"][1]["ticks"], fly["exits"][0]["ticks"],
                    self.extra[fly["flight"]["speed"]], fly["exits"][1]["gap"], strike["start"]["speed_share"],
                    strike["damping"], aim["glide"], hold, renew, fall, gravity, limit, height,
                    drop["exits"][0]["recovery"])
