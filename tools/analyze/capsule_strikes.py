"""Lower the vendored Capsule samurai plans to bounded native move operands.

Adapted from Capsule bd0c600, Copyright (c) 2026 Umihara Data Architects.
MIT; see third_party/capsule/LICENSE. Only the reviewed plans are accepted.
"""
from hashlib import sha256
from pathlib import Path
import struct


PLAN = Path(__file__).resolve().parents[2] / "third_party/capsule/samurai_strikes.toml"
PLAN_SHA256 = "5b44714b09fe0b132c407954fd73e3a3c935ccbb01ad20e3a5c55cdf2e2fd10d"
DRIVE_UNIT = 1 / 16  # capsule_content/src/import/clip_writer.rs


def samurai_plans():
    # Local import: only conversion of a plan needs Python 3.11+.
    import tomllib
    with PLAN.open("rb") as stream:
        raw = stream.read(8193).replace(b"\r\n", b"\n")
    if sha256(raw).hexdigest() != PLAN_SHA256:
        raise ValueError("unreviewed Capsule samurai strike plan")
    return tomllib.loads(raw.decode("utf-8"))["plans"]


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


def driven_steps(commands):
    """ClipWriter::step and SequenceState::follow for finite frame waits.

    Commands come from the verified single-clip program, with no branches
    or blends. An absent drive/aim/control keeps its preceding value.
    """
    if not 1 <= len(commands) <= 40 or commands[-1] != "0001ffff":
        raise ValueError("driven strike extent or terminal wait")
    frame = 0
    controls, signals = [], []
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
        elif op[0] == 1 and (frame or any(op[3:])):
            raise ValueError("driven strike requires a single unblended clip")
        elif op[0] == 3:
            drive, aims = struct.unpack_from(">bB", op, 1)
            controls.append((frame, drive * DRIVE_UNIT, bool(aims)))
        elif op[0] == 17:
            signals.append((frame, op[2]))
    if (len(controls) != 3 or len(signals) != 2 or controls[0][0] or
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
        _, *self.chain = _stages(plans["near"])
        self.landing = tuple(_stages(plans["near_landing"]))
        self.air = tuple(_stages(plans["near_in_air"]))

    def slide(self, name, index, drive, renew=0):
        stage = self.chain[index]
        start = stage["start"]
        return _row("strike-slide", name, drive * DRIVE_UNIT / start["way_ticks"],
                    self.extra[start["highest_speed"]], self.turn * 360 / 65536, stage["near_reach"],
                    stage["damping"], stage["near_damping"], renew)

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
