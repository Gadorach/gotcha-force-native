"""Ordinary grounded turn/travel on the extractor's digest-checked GG4E08 DOL."""
from hashlib import sha256
import struct

from tools.analyze.gred_animation_controller import decode_program, signed_table
from tools.analyze.lane_descriptors import descriptor_lanes
from tools.analyze.retail_motion_roles import TURN_TO_TRAVEL_TEXT


HANDLERS = (["8005F318", "8005F3A0"], ["8005F554", "8005F578"], ["8005F624", "8005F6C0"])
STICK_TEXT = (
    (0x8010D450, 0x8010D97C, "6510ce9fac938979f6018b7501156c6534c9d9e6d1ceb2b5241b1cb344d22e69"),
    (0x8008B73C, 0x8008B7B0, "2bd123ab703e075e515d9b70d0029723e523eb86d60ca2cd3553796b59296908"),
    (0x80068F9C, 0x80069038, "6a835009971a984a3c67acedbae3e1d6b2e19f7ba23f913314cdb2a82656ac3e"),
    (0x80066AC0, 0x80066E40, "a4350d1a5e048bf20e2ab8cd773161e720b89610d39b0a40ea63f51014b87638"),
)


def walk_stick_row(dol):
    """Main stick in post-clamp signed pad units; no flick or CPU inputs."""
    if any(sha256(dol.read(lo, hi-lo, "text")).hexdigest() != digest for lo, hi, digest in STICK_TEXT):
        raise ValueError("ground walk stick handler changed")
    octants = dol.read(0x80433928, 8)
    indices = dol.read(0x802DA770, 16)
    # Right through up, left and down; the direction index is one-based.
    if (any(not 0 < bits < 16 for bits in octants) or
            [indices[bits] for bits in octants] != [7, 8, 1, 2, 3, 4, 5, 6] or indices[0]):
        raise ValueError("ground walk octant mapping changed")
    load, radius = struct.unpack(">HH", dol.read(0x8010D71C, 4, "text"))
    if load != 0x38A0 or radius != 30:
        raise ValueError("ground walk stick radius changed")
    return f"walk-stick={radius}"


WALK_TEXT = TURN_TO_TRAVEL_TEXT + (
    (0x8004BEB8, 0x8004C050, "7048d291e190ea34880d211028e188e69d7e69aac09089f85def12eaa0e47fb9"),
    (0x8004C050, 0x8004C298, "1161d002aab162ea3506cd8a088d941fb362861f51cfae3f35ac6b57547d3ab0"),
    (0x8004C298, 0x8004C424, "42c560d248bf6cdff40bb3e0f93a73b6ce65af55eaef0fd4874a521daa6a2188"),
    (0x8004C424, 0x8004C488, "be8ac95c75902d94a0afcbb214ac797ca8f501e0676336d015a424da509cc839"),
    (0x8004C488, 0x8004C4DC, "f0408efcd1b500c334e09862a1a4f0209c4aab0205b2184750565a043cbe6eb3"),
    (0x8004C52C, 0x8004C594, "feecd421e36b8cd62e310b5a54a39666b691ab2861f3ffebea2883edf93bb8cb"),
    (0x8004CD24, 0x8004CFF4, "0d8fdecb40f550e2003f0a28a40d4399178851ca4f1901ba73d9039701267c80"),
    (0x80046510, 0x80046588, "8865986ff37bf5feb3a60b9a6efae47aa77b9118317a2966db083b4b3d3e4e06"),
    (0x8005F23C, 0x8005F318, "3f481f0e2ac31a2baa3907b3feaaccff1da1c3f446201b6c8f6db79e3e325297"),
    (0x8005F624, 0x8005F6C0, "aa2be6f7d69e92be3b6078566200e257b6cae5ac859cbc4cc51c85ae11379556"),
    (0x8005F6C0, 0x8005F920, "0ca2378950e3dadf2aa6d007be5695e8d1eb1fd37337a6cd25c6abbd998feacb"),
    (0x80066E40, 0x80066EC0, "807b93b68a6d9f8c01955cc3577a4b5919ee2b0ebd5b6b1bf4cef223cbb761ac"),
    (0x80066EC0, 0x80066ED8, "f18a8b1390efd1596223654e9ccacfc7a8ccdfe04035ada3af8f9491e25f9c15"),
    (0x80066F1C, 0x80066FF0, "810d9d92c47f065f87635b21d1e83d5e6c9d4189c795bdee46265535999fe38d"),
    (0x800670DC, 0x80067310, "6c6a07dc509880f833baaa6e15c2115ba88791863783bf67d314910f4a856c22"),
    (0x8006A474, 0x8006A4F4, "254ebfce2f18acfac6e7f3ba7fc926366c46d18bb2a1552513a0be08218b95ac"),
    (0x8006A750, 0x8006A7B4, "0512ba29e89a10d5dc9786ce20496633ed39f7b752b7c0313fa5afa0673e7233"),
)


def local_choices(read, root):
    groups = signed_table(read, root, 16)
    choices = signed_table(read, groups[0]) if groups else []
    if len(choices) < 2:
        raise ValueError("missing walk program or descriptor")
    return choices


def requests(profile, selector, choice, sites):
    roles = [r for r in profile["roles"] if r["selector"] == selector]
    return len(roles) == 1 and sorted(
        (r["site"], r["lanes"], r["program_group"], r["program_choice"])
        for r in roles[0].get("program_candidates", ())) == [(site, mask, 0, choice) for site, mask in sites]


def stop_handlers(profile):
    idle = [r for r in profile["roles"] if r["selector"] == 0]
    return (len(idle) == 1 and idle[0]["states"] == [1, 1] and
            idle[0]["handler_addresses"] == ["8005F23C", "8005F2A4"] and
            requests(profile, 3, 31, (("8005F680", 13), ("8005F6A0", 13),
                                      ("8005F784", 2), ("8005F7B4", 2), ("8005F7E4", 2))))


def cycle(dol, profile, clips, timing, declared, *, stop=False):
    programs, _, descriptors, _ = (int(v, 16) for v in profile["program_and_descriptor_roots"])
    choices = local_choices(dol.read, programs)
    index = 0 if stop else 1
    if stop:
        # Both lanes must re-enter idle by continuing the *same* looping
        # program when the lower blend clears. No later selector is inferred.
        if len(choices) <= 31 or choices[0] != choices[31] or not stop_handlers(profile):
            return None
    program = decode_program(dol.read, choices[index])
    rows = program["commands"]
    select = "010000020a000000" if stop else "010001020a000000"
    controls = "0300000000000000" if stop else "0300000000000010"
    if (len(rows) < 4 or rows[0]["raw"] != select or rows[1]["opcode"] != 2 or
            rows[2]["raw"] != controls):
        return None
    # A negative, non-rewind wait stays on a looping descriptor. The other
    # qualified program tests the old sample, reselects the same nonlooping
    # descriptor instantly, and branches directly to the same frame wait.
    reselect = rows[3]["raw"] != "0000ffff"
    if reselect and (stop or profile.get("configured_lanes") != 7 or
                     program["status"] != "yielding_loop" or program["next_address"] != rows[3]["address"] or
                     [r["raw"] for r in rows] != [select, "02ff000000010000", controls, "00020063",
                         "0100010000000000", "02ff000000010000", controls, "0600001e"]):
        return None
    descriptor = local_choices(dol.read, descriptors)[index]
    data = descriptor_lanes(dol.read, descriptor, 7 if reselect else 3)
    pair = {(r["group"], r["index"], r["flags"], r["loop_start"]) for r in data["lanes"]}
    # 4AAE0 can scale the derived root delta for selectors 1 and 2. With
    # +1D9B clear it does not apply that delta to position. Neither walk
    # handler consumes saved root speed; the descriptor clock is independent.
    if (data["root_selector"] not in (-1, 1, 2) or len(pair) != 1
            or data["lanes"][1]["control_bytes"][2] != 0):
        return None
    group, choice, flags, loop = pair.pop()
    if (stop or reselect) and (loop or data["lanes"][0]["model_bytes"] != [255, 255] or
                               any(r["event"] != -1 for r in data["lanes"])):
        return None
    if reselect and (data["root_selector"] not in (-1, 1) or data["lanes"][1]["control_bytes"] != [3, 5, 0]
                     or (group, choice) != (0, 1)):
        return None
    offsets = [at for g, c, at in clips if (g, c) == (group, choice)]
    if flags != (1 if reselect else 5) or declared != f"{group}:{choice}" or len(offsets) != 1:
        return None
    matches = [r for r in timing if r["archive_offset"] == offsets[0]]
    if len(matches) != 1 or matches[0].get("aobj_timing") != "indexed":
        return None
    row = matches[0]
    ends = row["authored_end_frames"]
    if (not row["animated_joint_count"] or set(row.get("strict_metadata_refusals", ())) - {"aobj-flags"}
            or not set(row["aobj_flags"]) <= {0, 0x20000000} or len(ends) != 1
            or not loop < ends[0] <= 8192 or ends[0] != int(ends[0])):
        return None
    if reselect:
        if ends != [140] or row["aobj_flags"] != [0] or row.get("authored_loop_joint_count") != 0:
            return None
        return f"walk-reselect={rows[3]['threshold']}|{int(ends[0])}"
    return f"walk-stop={rows[0]['duration']}|{int(ends[0])}" if stop else f"walk-cycle={loop}|{int(ends[0])}"


def brake_rows(dol, profile, clips, timing, walk, idles):
    """Program 31 owns the stop. Program 0 is a separate looping idle."""
    if (profile.get("configured_lanes") != 7 or not stop_handlers(profile) or
            not requests(profile, 0, 0, (("8005F284", 13), ("8005F2F8", 2))) or
            not requests(profile, 1, 1, (("8005F380", 13), ("8005F4FC", 2)))):
        return None
    programs, _, descriptors, _ = (int(v, 16) for v in profile["program_and_descriptor_roots"])
    choices = local_choices(dol.read, programs)
    slots = local_choices(dol.read, descriptors)
    if len(choices) <= 31:
        return None
    idle = decode_program(dol.read, choices[0])["commands"]
    stop = decode_program(dol.read, choices[31])
    rows = stop["commands"]
    if (stop["status"] != "terminal_wait" or [r["raw"] for r in idle[:4]] !=
            ["010000020a000000", "02ff000000010000", "0300000000000000", "0000ffff"]):
        return None

    def matches(slot, index, flags, loop, offset, end, animated, public):
        if len(slots) <= slot:
            return False
        data = descriptor_lanes(dol.read, slots[slot], 7)
        lanes = data["lanes"]
        if (data["root_selector"] not in (-1, 1) or lanes[0]["model_bytes"] != [255, 255] or
                lanes[1]["control_bytes"] != [3, 5, 0] or any(
                    (r["group"], r["index"], r["flags"], r["loop_start"], r["event"]) !=
                    (0, index, flags, loop, -1) for r in lanes)):
            return False
        found = [t for t in timing if t["archive_offset"] == offset]
        if [a for g, c, a in clips if (g, c) == (0, index)] != [offset] or len(found) != 1:
            return False
        t = found[0]
        return (t.get("aobj_timing") == "indexed" and t.get("aobj_flags") == [0] and
                not t.get("strict_metadata_refusals") and t.get("authored_loop_joint_count") == 0 and
                t.get("authored_end_frames") == [end] and t.get("animated_joint_count") == animated and
                t.get("public_joint_count") == public)

    raw = [r["raw"] for r in rows]
    if (idles == ["0:1"] and walk == "walk-reselect=99|140" and raw ==
            ["010001020a000064", "02ff000000010000", "0300000000000010", "0001ffff"] and
            matches(0, 0, 5, 0, 672, 65, 27, 28) and matches(1, 1, 1, 0, 8192, 140, 27, 28)):
        idle_end = 65
        binding = f"walk-brake={rows[0]['start_frame']}|{rows[0]['duration']}"
    elif (idles == ["0:21"] and raw == ["010024020a000000", "02ff000000010000", "0300000000000010",
                                        "0000ffff", "010000020a000000", "0001003c"] and
          [r["raw"] for r in decode_program(dol.read, choices[1])["commands"][:4]] ==
          ["010001020a000000", "02ff000000010000", "0300000000000010", "0000ffff"]):
        # Exact bank shapes: joint count, idle end, walk offset/loop/end, stop offset/end.
        for count, idle_end, at, loop, end, stop_at, stop_end in (
                (28, 127, 9600, 25, 65, 145504, 25), (23, 128, 6208, 12, 60, 104512, 15),
                (28, 88, 6656, 12, 44, 129984, 15), (29, 108, 7136, 25, 118, 147808, 12)):
            if (walk == f"walk-cycle={loop}|{end}" and matches(0, 0, 5, 0, 640, idle_end, count, count)
                    and matches(1, 1, 5, loop, at, end, count, count)
                    and matches(36, 21, 1, 0, stop_at, stop_end, count, count)):
                break
        else:
            return None
        binding = f"walk-brake-clip=0:21|{stop_end}|{rows[0]['duration']}|{rows[5]['threshold']}"
    else:
        return None
    # 8005F6C0: multiplier = base + coefficient * (one - actor time).
    constants = dol.read(0x80437508, 12)
    if (constants != bytes.fromhex("3f75c28f 3d23d710 3f800000") or
            dol.read(0x804374E8, 8) != bytes.fromhex("bf800000 00000000")):
        raise ValueError("ground braking constants changed")
    retention, = struct.unpack_from(">f", constants)
    return f"{binding}|{retention:.9g}", f"walk-stop={idle[0]['duration']}|{idle_end}", "idle-wrap=end-exclusive"


def walk_rows(dol, record, clips, timing, roles, gameplay):
    profiles = (roles or {}).get("profiles", ())
    lines = gameplay.decode("ascii").splitlines()
    walks = [line[5:] for line in lines if line.startswith("walk=")]
    if (not profiles or len(walks) != 1 or not any(line.startswith("movement=grounded-v1|") for line in lines)
            or any(line.startswith(("cruise-boost=", "powered-flight=", "fly-toggle=")) for line in lines)):
        return []
    if (any(sha256(dol.read(lo, hi-lo, "text")).hexdigest() != digest for lo, hi, digest in WALK_TEXT)
            or struct.unpack(">f", dol.read(0x804374F0, 4)) != (32768.,)):
        raise ValueError("ground walk handler or turn divisor changed")
    speeds = struct.unpack_from(">7f", record, 0x18)
    if not (all(0 <= v <= 25 for v in speeds[:5]) and .4 <= speeds[5] <= 25 and 0 < speeds[6] <= 1):
        raise ValueError("ground walk operands outside the portable range")
    idles = [line[5:] for line in lines if line.startswith("idle=")]
    drives, cycles, stops, brakes = set(), set(), set(), set()
    for profile in profiles:
        for selector, handlers in enumerate(HANDLERS, 1):
            rows = [r for r in profile["roles"] if r["selector"] == selector]
            if len(rows) != 1 or rows[0]["states"] != [selector+1]*2 or rows[0]["handler_addresses"] != handlers:
                return []
            if selector == 2:
                requests = rows[0]["program_candidates"]
                if (len(requests) != 2 or {(r["site"], r["lanes"]) for r in requests} !=
                        {("8005F380", 13), ("8005F4FC", 2)} or any(
                            r.get("request_scope") != "carried-from-ground-turn" or r.get("source_selector") != 1
                            or (r["program_group"], r["program_choice"]) != (0, 1) for r in requests)):
                    return []
        config = int(profile["config"], 16)
        flags, = struct.unpack(">I", dol.read(config + 8, 4))
        first, *_, last = struct.unpack(">5H", dol.read(config + 0xC0, 10))
        if not 1 <= first <= last <= 120:
            raise ValueError("ground walk turn counts outside the portable range")
        # 800562F8 and 8006A924 copy configuration byte 1 to actor +661.
        clear = not (flags & 1) and profile["movement_type"] != 4
        drives.add((first, last, "clear" if clear else "native"))
        walk = cycle(dol, profile, clips, timing, walks[0])
        if walk and walk.startswith("walk-reselect=") and last > 99:
            walk = None  # A reselect during the entry blend needs separate handling.
        cycles.add(walk)
        brake = None
        if (walk and flags == 13 and profile["movement_type"] == 2 and (first, last) == (11, 19)
                and not any(line.startswith(("idle-wrap=", "idle-loop=", "walk-brake")) for line in lines)):
            brake = brake_rows(dol, profile, clips, timing, walk, idles)
        brakes.add(brake)
        if walk and clear and len(idles) == 1:
            stops.add(cycle(dol, profile, clips, timing, idles[0], stop=True))
    if len(drives) != 1:
        return []
    front, back, policy = drives.pop()
    brake = brakes.pop() if len(brakes) == 1 and len(cycles) == 1 else None
    if brake:
        policy = "damp"
    result = ["ground-walk=" + "|".join(f"{v:.9g}" for v in speeds) + f"|{front}|{back}|{policy}"]
    if len(cycles) == 1 and None not in cycles:
        result.append(cycles.pop())
        if brake:
            result.extend(brake)
        if len(stops) == 1 and None not in stops:
            result.append(stops.pop())
    return result
