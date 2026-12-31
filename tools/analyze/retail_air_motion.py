"""Optional ordinary air dash presentation and Normal Ninja airborne bindings."""
from hashlib import sha256

from tools.analyze import retail_air_dash, retail_sasuke_air_point_policy
from tools.analyze.gred_animation_controller import decode_program
from tools.analyze.lane_descriptors import descriptor_lanes
from tools.analyze.retail_ground_walk import local_choices, requests
from tools.analyze.retail_movement_operands import ACTOR_BYTES
from tools.analyze.retail_ninja_bomb_test import MOTION_SHA256, PILOTS


def active_clip(image, profile, clips, timing):
    """Select just the initial clip. No mirror inheritance, root drive or script playback."""
    if not requests(profile, 16, 11, (("80061534", 13), ("80061644", 2))):
        return None
    programs, _, descriptors, _ = (int(v, 16) for v in profile["program_and_descriptor_roots"])
    program = local_choices(image.read, programs)
    table = local_choices(image.read, descriptors)
    if len(program) <= 11 or len(table) <= 11:
        return None
    decoded = decode_program(image.read, program[11])
    commands = decoded["commands"]
    if decoded["status"] != "terminal_wait" or not commands:
        return None
    first = commands[0]
    if (first["opcode"] != 1 or first["group"] != 0 or first["choice"] != 11 or
            first["mode"] not in (0, 1) or first["reserved"] or
            any(c["opcode"] == 1 for c in commands[1:])):
        return None
    descriptor = descriptor_lanes(image.read, table[11], 3)
    upper, lower = descriptor["lanes"]
    if (descriptor["root_selector"] != -1 or upper["model_bytes"] != [255, 255] or
            lower["control_bytes"] != [3, 5, 0] or
            any(lane["flags"] != 1 or lane["event"] != -1 for lane in (upper, lower)) or
            (upper["group"], upper["index"]) != (lower["group"], lower["index"])):
        return None
    group, choice, start = lower["group"], lower["index"], first["start_frame"]
    offsets = [at for g, c, at in clips if (g, c) == (group, choice)]
    if len(offsets) != 1 or not (0 <= group < 16 and 0 <= choice < 128 and 0 <= start <= 600):
        return None
    matches = [r for r in timing if r["archive_offset"] == offsets[0]]
    if len(matches) != 1:
        return None
    row = matches[0]
    ends = row.get("authored_end_frames", ())
    if (row.get("aobj_timing") != "indexed" or not row.get("animated_joint_count") or
            row.get("strict_metadata_refusals") or row.get("aobj_flags") != [0] or
            len(ends) != 1 or not start < ends[0] <= 8192 or int(ends[0]) != ends[0]):
        return None
    return group, choice, start, first["mode"], first["duration"]


def bind_clip(image, model, profiles, binding, clips, timing, files):
    rules = files["gameplay.txt"]
    # Both active handlers advance the preceding program on group 5.
    if (model >> 8 == 5 or any(r.startswith(b"air-dash=") for r in rules.splitlines()) or
            retail_air_dash.ordinary_route(image, profiles, binding, rules) is None):
        return None
    candidates = {active_clip(image, p, clips, timing) for p in profiles}
    if len(candidates) != 1 or None in candidates:
        return None
    group, choice, start, mode, duration = candidates.pop()
    rules += f"air-dash={group}:{choice}|{start}\n".encode("ascii")
    if len(rules) > 16 << 10:
        raise ValueError("air dash clip gameplay byte budget")
    files["gameplay.txt"] = rules
    return dict(selector=16, program=[0, 11], descriptor=[0, 11], clip=[group, choice], start=start,
                source_blend=[mode, duration], scope="active clip only, native burst duration and transition",
                retail_behavior_verified=False)


def verify_blends(image):
    # Program request, operand overrides, held frame, completion re-request
    # and the old-motion wait test. The final two handlers select fall 0:13.
    for at, size, pin in (
            (0x8004BEB8, 0x168, "af8c9bb8f3fa6387ee864411f266f0757d936550f2ac0cfa50bfc3b2e35390a2"),
            (0x8004C298, 0x18c, "42c560d248bf6cdff40bb3e0f93a73b6ce65af55eaef0fd4874a521daa6a2188"),
            (0x800487EC, 0x140, "89ff3f5e42d9fb00cbb2b9cd09864c30a2de70f0539ca93245827a290548571d"),
            (0x80049E58, 0xb8, "373e73e020a9bdcb8900885a993e6efdf782aa8f79cb9b3a3a3bb02406f25b76"),
            (0x8004A00C, 0xd4, "943a91557593db9ea74d25db6555ccde8ada24fa808aa1dbb944ec4522be2f3f"),
            (0x8004CD24, 0x2d0, "0d8fdecb40f550e2003f0a28a40d4399178851ca4f1901ba73d9039701267c80"),
            (0x8005FE04, 0xc8, "f2d6aeefb15a3af9a436d899ffa87def37c2d970a70e1f2cd565aa4b0483ec3d"),
            (0x8005FECC, 0x304, "32a4f703f32fac7eae3625b95009e0d9cabddbc9241e68c7d8eee1eb174220ff")):
        if sha256(image.read(at, size)).hexdigest() != pin:
            raise ValueError(f"air dash blend handler changed at {at:08X}")


def ninja_blends(image, profiles):
    # Only after ninja_dash_rows has checked the exact motion bank, loops,
    # offset and recovery end. Fall here means +590 == 1 after recovery.
    phases = ((15, 10, 10, 14, 2, "80061318", "80061454"),
              (16, 11, 11, 23, 4, "80061534", "80061644"),
              (17, 12, 13, 25, 4, "800617C4", "80061880"),
              (6, 13, 14, 24, 10, "8005FE5C", "8005FF6C"))
    for profile in profiles:
        programs, _, descriptors, _ = (int(v, 16) for v in profile["program_and_descriptor_roots"])
        program = local_choices(image.read, programs)
        table = local_choices(image.read, descriptors)
        for selector, choice, index, clip, duration, upper, lower in phases:
            if (len(program) <= choice or len(table) <= index or
                    not requests(profile, selector, choice, ((upper,13),(lower,2)))):
                raise ValueError("Ninja air transition lane disagreement")
            select = bytes((1, 0, index, 1, duration, 0, 0, 0))
            if image.read(program[choice], 8) != select:
                raise ValueError("Ninja air transition mode or duration")
            descriptor = descriptor_lanes(image.read, table[index], 3)
            expected = (0, clip, 5, 5) if choice == 11 else (0, clip, 1, 0)
            if descriptor["root_selector"] != -1 or any(
                    (r["group"], r["index"], r["flags"], r["loop_start"]) != expected for r in descriptor["lanes"]):
                raise ValueError("Ninja air transition clip disagreement")
        recovery = decode_program(image.read, program[12])
        if [row["raw"] for row in recovery["commands"]] != [
                "01000d0104000000", "02ff000000000000", "03000000000000c0", "0800000c", "0001ffff"]:
            raise ValueError("Ninja air recovery terminal wait")
    return [row[4] for row in phases]


def bind_blends(image, model, profiles, binding, active, files):
    rules = files["gameplay.txt"]
    if active:
        mode, duration = active["source_blend"]
        if (mode, duration) == (0, 0):
            return None
        if mode != 1 or not 1 <= duration <= 60:
            raise ValueError("unsupported active air dash blend")
        durations = [0, duration, 0, 0]
    elif model in PILOTS and b"\nair-dash-drive=" in rules:
        if (retail_air_dash.ordinary_route(image, profiles, binding, rules) != 0 or
                b"\nair-dash-recovery=0:25|5|" not in rules or b"\nair=0:24\n" not in rules):
            raise ValueError("unqualified Ninja air transition")
        durations = ninja_blends(image, profiles)
    else:
        return None
    if b"air-dash-blend=" in rules:
        raise ValueError("duplicate air dash blend")
    rules += ("air-dash-blend="+"|".join(map(str, durations))+"\n").encode("ascii")
    if len(rules) > 16 << 10:
        raise ValueError("air dash blend gameplay byte budget")
    files["gameplay.txt"] = rules
    if active:
        active["scope"] = "active clip and mode-1 blend, native burst duration"
    return dict(mode=1, durations=durations, unit_rate=True, retail_behavior_verified=False)


def normal_ninja_points(image, member, digest, actor, motion, profiles, binding, rules, receipt):
    """Check the model-zero arm independently of the Sasuke count replay."""
    if ((member, digest) != PILOTS[0][:2] or binding["installer"] != "8006F4F8" or
            binding["selected_record"] != 0 or len(actor) < ACTOR_BYTES or
            sha256(actor[:ACTOR_BYTES]).hexdigest() != "bd5c6a7611df76737868e6d34580ff4e8dc464e288d23340c753e3f45cfec6c5" or
            sha256(motion).hexdigest() != MOTION_SHA256 or actor[0x9f] != 3 or
            retail_air_dash.ordinary_route(image, profiles, binding, rules) != 0):
        raise ValueError("Normal Ninja air needs its exact member, record and handlers")
    for at, size, pin in (
            (0x8006F4F8, 0x114, "9bedc00559917b9e5fa76d02977c59be604bed473605fc394e3df7af750ee800"),
            (0x800562B8, 0x5a4, "f2cd0805aa1b4be0c29b96adf31b92c0f289b243496d863c0262909316ad7e95"),
            (0x8005FAF0, 0x314, "c0b779ce414959e90194cd49da7613628ad1ccc06db304cbd2d8a181b53a7afa"),
            (0x80060454, 0x2dc, "2f2095fbc4692187046c7bf34405d9acf7581cc1e4e6dd4b3c0e98496bc8bfa3"),
            (0x80069210, 0xac, "3e71a3acd38a50573c3a0b2ab3958a687210a5971ffa61cc351e677f28560d9e"),
            (0x800692BC, 0x98, "bb66d3a88be5c04b91c643e45b811f8a265ead84b004f2c19ba3f09fda4ff6ca"),
            (0x80055DCC, 0x118, "7f60ab140ba8c7261c2ad34d87e1f41962e0c870e435a5c0efc12f216e6fb4a2"),
            (0x8005568C, 0x740, "0f964164be0f7581e45a26f8acd1113b414d13ecdbefeb94be72acde53c156ac"),
            (0x80060228, 0x154, "6aea155fb310e59309a9ded7745296119e2933376552ba2331cdcd0973b289cf"),
            (0x802D3FF8, 96, "e9ff6c780b9a7b136019f24bef7461ccc14a999ea59d485c8aad2f901c553c78")):
        if sha256(image.read(at, size)).hexdigest() != pin:
            raise ValueError(f"Normal Ninja air source changed at {at:08X}")
    # 8006F5CC installs 3DC8; only model 10 takes the 3EE0 override.
    # +11 zero selects point policy 0 at 800565AC. The selected movement
    # table, including turn counts, is byte-identical in the two arms.
    config = image.read(0x802D3DC8, 0x118)
    if (config[17] or config != image.read(0x802D3EE0, 0x118) or
            sha256(config).hexdigest() != "b4492aee59a9da358c9cefddde420a47bba06d35c1f720b2c2bae95803a33b58" or
            {p["config"] for p in profiles} != {"802D3DC8", "802D3EE0"} or
            any(p["selector_table"] != "802D3FF8" for p in profiles) or
            image.read(0x802D37A8+9*4, 4) != bytes.fromhex("80060454")):
        raise ValueError("Normal Ninja air configuration or relaunch mismatch")
    proof = dict(config="802D3DC8", selector_table="802D3FF8", point_limit=3, dash_policy="seed-if-zero",
                 reset_policy="next-grounded-update", normal_member_sha256=digest,
                 scope="verified common operands; native input, relaunch motion and surface contact",
                 retail_behavior_verified=False)
    return retail_sasuke_air_point_policy.bind_rows(rules, receipt, proof, "normal_ninja_air_test")
