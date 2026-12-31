"""Timer-controlled ordinary air dashes with matching primary-lane programs."""
from hashlib import sha256
from struct import unpack, unpack_from

from tools.analyze import retail_air_dash, retail_p125_air_point_policy, retail_sasuke_air_point_policy
from tools.analyze.retail_air_motion import POINT_HANDLERS
from tools.analyze.gred_animation_controller import decode_program
from tools.analyze.retail_ground_audio import route
from tools.analyze.retail_ground_walk import local_choices, requests
from tools.analyze.retail_movement_operands import ACTOR_BYTES


def verify_points(image):
    # The caller checks ordinary selectors 15..17 independently.
    retail_sasuke_air_point_policy.verify_count_stores(image)
    for at, size, pin in (
            *POINT_HANDLERS,
            (0x8005F978, 280, "5a03af8ca6b2fd72aaa488dcb7f031c19860dd6de3522db7d9d7bacc4e610f6c"),
            (0x8006037C, 216, "54956aa6193a28e7ea7ed400f98cfdc875c62fa246dd6cc455332e2beb799b32")):
        if sha256(image.read(at, size)).hexdigest() != pin:
            raise ValueError(f"ordinary air point handler at {at:08X}")
    if (image.read(0x802D36A8+9*4,4) != bytes.fromhex("8006037c") or
            image.read(0x802D37A8+9*4,4) != bytes.fromhex("80060454")):
        raise ValueError("ordinary air point relaunch handlers")


def verify(image):
    verify_points(image)
    for at, size, pin in (
            (0x8004C050, 584, "1161d002aab162ea3506cd8a088d941fb362861f51cfae3f35ac6b57547d3ab0"),
            (0x80046510, 120, "8865986ff37bf5feb3a60b9a6efae47aa77b9118317a2966db083b4b3d3e4e06"),
            (0x80066AC0, 408, "e1866b8d8e1cbc31681a64aa7bc3c31622846596ba7a2c41d39ea553bc7f1484"),
            (0x80066E40, 128, "807b93b68a6d9f8c01955cc3577a4b5919ee2b0ebd5b6b1bf4cef223cbb761ac"),
            (0x80066EC0, 24, "f18a8b1390efd1596223654e9ccacfc7a8ccdfe04035ada3af8f9491e25f9c15"),
            (0x80066F1C, 212, "810d9d92c47f065f87635b21d1e83d5e6c9d4189c795bdee46265535999fe38d"),
            (0x80067310, 328, "cc123f004b6498c9df6beec59bfa70edc543dc2aa6981074c40be0f27f713a54"),
            (0x80067458, 204, "79022f4a765e7d2a039f2bb642bedfacd4d9e24e0182e1c13cccbb5a9dda257b"),
            (0x800676D8, 124, "e96e1cce4d0250a0fe62cd79f37735bd66a971bf1147ccd38f492d5feebace65"),
            (0x800677B0, 544, "09ab80886742547a9862056d729a3b23984007549f8cd636ea2d5cf3e63bf246"),
            (0x80065E64, 76, "639d986cce7856b16e4cc71c6a88e2b20df50b7561a816f3e90805d96f37281f")):
        if sha256(image.read(at, size)).hexdigest() != pin:
            raise ValueError(f"timed air dash handler at {at:08X}")
    if (image.read(0x80437258,4) != bytes.fromhex("3f800000") or
            image.read(0x80437534,4) != bytes.fromhex("3f000000") or
            image.read(0x80437524,4) != bytes.fromhex("3f7d70a4")):
        raise ValueError("timed air dash relaunch, rate or momentum")


def clip_end(clips, timing, choice):
    offsets = [at for g,c,at in clips if (g,c)==(0,choice)]
    if len(offsets)!=1:
        return None
    rows = [r for r in timing if r["archive_offset"]==offsets[0]]
    if len(rows)!=1:
        return None
    row = rows[0]
    ends = row.get("authored_end_frames",[])
    if (row.get("aobj_timing")!="indexed" or row.get("aobj_flags")!=[0] or
            not row.get("animated_joint_count") or row.get("strict_metadata_refusals") or
            len(ends)!=1 or not 1<=ends[0]<=120 or int(ends[0])!=ends[0]):
        return None
    return int(ends[0])


def recovery_followup(image, profile, ends):
    """Program 12 selects a second clip before the lower completion byte."""
    if (ends.get(23),ends.get(25),ends.get(24))!=(20,14,1):
        return None
    if profile["configured_lanes"]!=3 or image.read(int(profile["config"],16)+12,3)!=bytes((11,20,20)):
        return None
    programs,_,descriptors,_ = (int(s,16) for s in profile["program_and_descriptor_roots"])
    programs = local_choices(image.read,programs)
    descriptors = local_choices(image.read,descriptors)
    if len(programs)<=13 or len(descriptors)<=14:
        return None
    for index,clip in ((11,23),(12,25),(14,24)):
        lane = bytes((0,clip,1,0))
        if image.read(descriptors[index],20)!=b"\xff\0\0\0"+lane+b"\xff\xff\xff\0"+lane+b"\xff\x03\x05\0":
            return None
    controls = ("02ff000000000000","03000000000000c0")
    falling = ("02ff000000000000","0300000000000040")
    for selector,choice,upper,lower,expected in (
            (15,10,"80061318","80061454",("01000b0105000000",*controls,"00010005")),
            (16,11,"80061534","80061644",("01000b0000000000",*controls,"0001ffff")),
            (17,12,"800617C4","80061880",("01000c0000000000",*falling,"0000ffff","01000e0114000000","0001ffff")),
            (6,13,"8005FE5C","8005FF6C",("01000e010a000000",*falling,"0001ffff"))):
        if not requests(profile,selector,choice,((upper,13),(lower,2))):
            return None
        program = decode_program(image.read,programs[choice])
        if program["status"]!="terminal_wait" or tuple(c["raw"] for c in program["commands"])!=expected:
            return None
    # Phase rows are clip, start, last sampled frame, mode-1 duration.
    # Wind-up waits for elapsed 5 and holds frame zero thereafter.
    return ((23,0,0,5),(23,0,20,0),(25,0,14,0),(24,0,1,10))


def phases(image, profile, ends):
    programs,_,descriptors,_ = (int(s,16) for s in profile["program_and_descriptor_roots"])
    programs = local_choices(image.read,programs)
    descriptors = local_choices(image.read,descriptors)
    result = []
    for selector,choice,upper,lower in ((15,10,"80061318","80061454"),(16,11,"80061534","80061644"),
                                        (17,12,"800617C4","80061880"),(6,13,"8005FE5C","8005FF6C")):
        if len(programs)<=choice or not requests(profile,selector,choice,((upper,13),(lower,2))):
            return None
        program = decode_program(image.read,programs[choice])
        commands = program["commands"]
        if program["status"]!="terminal_wait" or len(commands)!=4:
            return None
        first,controls,flags,wait = (bytes.fromhex(c["raw"]) for c in commands)
        if (len(first)!=8 or first[:2]!=b"\x01\x00" or first[5] or
                controls!=bytes.fromhex("02ff000000000000") or flags not in
                (bytes.fromhex("03000000000000c0"),bytes.fromhex("0300000000000040"))):
            return None
        index,mode,duration = first[2:5]
        start = int.from_bytes(first[6:],"big")
        if index>=len(descriptors) or not ((mode,duration)==(0,0) or mode==1 and 1<=duration<=60):
            return None
        # Exact local, unmirrored descriptor. With the loop bit clear
        # the loop-start byte has no effect on either lane.
        desc = image.read(descriptors[index],20)
        clip = desc[5]
        if (not ends.get(clip) or start>=ends[clip] or desc[:5]!=bytes.fromhex("ff00000000") or
                desc[6]!=1 or desc[8:16]!=bytes.fromhex("ffffff00")+desc[4:8] or
                desc[16:]!=bytes.fromhex("ff030500")):
            return None
        if wait==bytes.fromhex("0001ffff"):
            stop = ends[clip]
        elif selector==16 and wait[:2]==b"\x00\x03":
            stop = int.from_bytes(wait[2:],"big")
            if not start<stop<ends[clip]:
                return None
        else:
            return None
        result.append((clip,start,stop,duration))
    wind,active,recovery,fall = result
    if (wind[:2]!=(14,0) or active[:2]!=(23,0) or fall[:2]!=(24,0) or
            (recovery[:2]!=(24,0) and recovery[:2]!=(23,active[2]+1))):
        return None
    return tuple(result)


def point_record(image, profiles, binding, actor, rules):
    if (binding.get("selected_record")!=0 or
            retail_air_dash.ordinary_route(image,profiles,binding,rules)!=0):
        return None
    for p in profiles:
        config = int(p["config"],16)
        if (image.read(config+0x11,1)!=b"\0" or image.read(int(p["selector_table"],16)+16,2)!=b"\x09\x09" or
                not route(image,p,4,{5:(0x8005F920,0x8005F978)}) or
                not route(image,p,5,{6:(0x8005FA90,0x8005FAF0)}) or
                not route(image,p,6,{7:(0x8005FE04,0x8005FECC)}) or
                not route(image,p,7,{8:(0x800601D0,0x80060228)})):
            return None
    record = actor[:ACTOR_BYTES]
    digest = sha256(record).hexdigest()
    if (len(record)!=ACTOR_BYTES or not binding.get("return_candidates") or
            any(r.get("record_sha256")!=digest for r in binding["return_candidates"])):
        raise ValueError("timed air dash movement record mismatch")
    return record


def point_rows(limit):
    return (f"air-jump-points={limit}\nair-dash-point=seed-if-zero\n"
            "air-point-reset=next-grounded-update\n").encode()


def budget_receipt(limit):
    return {"operand":"09F","value":limit,"source":"combined jump and air-dash cap",
            "retail_behaviour_verified":False}


def bind_points(image, profiles, binding, actor, files, receipt, *, placement=False):
    """Qualify the count independently of the movement and clip adapters."""
    rules = files["gameplay.txt"]
    if b"\nair-action-budget=" not in rules:
        return None
    record = point_record(image,profiles,binding,actor,rules)
    if record is None:
        return None
    limit = record[0x9f]
    lines = rules.splitlines()
    old = f"air-action-budget={limit}\n".encode()
    if (not 1<=limit<=8 or rules.count(old)!=1 or lines.count(b"body-record=0")!=1 or
            sum(l.startswith(b"air-action-budget=") for l in lines)!=1 or
            any(l.startswith((b"air-jump-points=",b"air-dash-point=",b"air-point-reset=")) for l in lines) or
            not receipt or receipt.get("retail_behavior_verified") is not False):
        raise ValueError("ordinary air point policy mismatch")
    # The placement producer validates its own level and emits a literal
    # budget after the general movement pass. Keep its ownership separate.
    if placement:
        if (limit!=3 or receipt.get("variant")!="normal" or "installed_role_sha256" not in receipt or
                "air_action_budget" in receipt):
            raise ValueError("ordinary air point placement mismatch")
    elif receipt.get("air_action_budget")!=budget_receipt(limit):
        raise ValueError("ordinary air point budget receipt mismatch")
    updated = rules.replace(old,point_rows(limit))
    if len(updated)>16<<10:
        raise ValueError("ordinary air point gameplay byte budget")
    files["gameplay.txt"] = updated
    if not placement:
        receipt.pop("air_action_budget")
    return dict(record=0,point_limit=limit,configs=sorted({p["config"] for p in profiles}),
                dash_policy="seed-if-zero",reset_policy="next-grounded-update",
                scope="ordinary count only; native input and movement",retail_behavior_verified=False)


def bind(image, model, profiles, binding, actor, clips, timing, active, blend, files, receipt, *, followup=False):
    rules = files["gameplay.txt"]
    existing = b"\nair-dash-drive=" in rules
    # The three exceptional fall branches at 8006006C have their own
    # additional program requests. They can still use ordinary counts.
    if (not active and not existing) or not receipt or model in (0x205,0x207,0x209):
        return None
    record = point_record(image,profiles,binding,actor,rules)
    if record is None:
        return None
    turns = {tuple(n>>1 for n in unpack(">5H",image.read(int(p["config"],16)+0xc0,10))) for p in profiles}
    if len(turns)!=1 or not all(1<=n<=59 for n in next(iter(turns))):
        return None
    gain, = unpack_from(">f",record,0x38)
    if not 0<=gain<=1 or record[0x41]:
        return None
    lines = rules.splitlines()
    if any(line.startswith(b"air-dash-turn=") for line in lines):
        raise ValueError("duplicate timed air dash turn")
    rows = [f"air-dash-turn={gain:.9g}"]
    proof = dict(record=0,turn_gain=gain,unit_rate=True,retail_behavior_verified=False)
    if existing:
        # The independently qualified looping programs already own all
        # four phases, the floor offset and the separate point policy.
        if active or not blend or b"air-dash-point=seed-if-zero" not in lines:
            return None
        proof["scope"] = "active steering only"
    else:
        ends = {c:clip_end(clips,timing,c) for c in (14,23,24,25)}
        candidates = {phases(image,p,ends) for p in profiles}
        continuation = followup and candidates=={None}
        if continuation:
            candidates = {recovery_followup(image,p,ends) for p in profiles}
        if len(candidates)!=1 or None in candidates:
            return None
        plan = candidates.pop()
        durations = [r[3] for r in plan]
        wind,drive,recovery,_ = plan
        steer,speed,change,vertical,count = unpack_from(">5f",record,0x54)
        gravity,burst = unpack_from(">2f",record,0x6c)
        limit = record[0x9f]
        if (not 0.4<=speed<=32 or not -4<=change<=0 or vertical or not 1<=count<=59 or
                int(count)!=count or speed+change*count<=0 or not -8<=burst<=-.01 or
                not -8<=gravity<=-.01 or not 0<=steer<=16 or not 1<=limit<=8):
            return None
        old = f"air-action-budget={limit}\n".encode()
        # The optional p125 replay can already own these three rows. Keep
        # its independently validated receipt and require exact agreement.
        prior = receipt.get(retail_p125_air_point_policy.KEY)
        if prior is not None:
            if (not continuation or model not in retail_p125_air_point_policy.MODELS or
                    prior.get("point_limit")!=limit or prior.get("normal_spec_sha256")!=sha256(record).hexdigest() or
                    prior.get("source_evidence_sha256")!=retail_p125_air_point_policy.EVIDENCE_SHA256 or
                    rules.count(point_rows(limit))!=1 or "air_action_budget" in receipt or
                    any(l.startswith(b"air-action-budget=") for l in lines)):
                raise ValueError("timed air dash p125 policy mismatch")
        elif rules.count(old)!=1 or receipt.get("air_action_budget")!=budget_receipt(limit):
            raise ValueError("timed air dash budget mismatch")
        points = (b"air-jump-points=",b"air-dash-point=",b"air-point-reset=")
        if (lines.count(b"air=0:24")!=1 or lines.count(b"air-dash=0:23|0")!=1 or
                lines.count(b"body-record=0")!=1 or sum(l.startswith(points) for l in lines)!=(3 if prior else 0) or
                any(l.startswith((b"air-dash-windup=",b"air-dash-recovery=",b"air-dash-floor-offset=",
                                  b"air-dash-recovery-followup=")) for l in lines) or
                receipt.get("source_level")!=1 or receipt.get("retail_behavior_verified") is not False or
                bool(blend)!=bool(drive[3]) or active["source_blend"]!=[int(bool(drive[3])),drive[3]]):
            raise ValueError("timed air dash policy or active clip mismatch")
        if blend:
            previous = f"air-dash-blend=0|{drive[3]}|0|0\n".encode()
            if rules.count(previous)!=1 or blend["durations"]!=[0,drive[3],0,0]:
                raise ValueError("timed air dash blend mismatch")
            rules = rules.replace(previous,b"")
        if b"air-dash-blend=" in rules:
            raise ValueError("conflicting timed air dash blend")
        if prior is None:
            rules = rules.replace(old,point_rows(limit))
        carry, = unpack(">f",image.read(0x80437534,4))
        retention, = unpack(">f",image.read(0x80437524,4))
        wind_clip = f"0:{wind[0]}" + ("@5" if continuation else "")
        rows.extend([f"air-dash-drive={int(count)+1}|{speed:.9g}|{-change:.9g}|{-burst:.9g}|hold:{drive[2]}",
                     f"air-dash-windup={wind_clip}|{carry:.9g}|"+"|".join(map(str,turns.pop())),
                     f"air-dash-recovery=0:{recovery[0]}|{recovery[1]}:{recovery[2]}|{retention:.9g}|{-gravity:.9g}|{steer:.9g}",
                     "air-dash-blend="+"|".join(map(str,durations))])
        if continuation:
            rows.append("air-dash-recovery-followup=1|20")
            proof.update(windup_elapsed_wait=5,recovery_followup=[24,0,1,20])
        proof.update(scope="timed movement and poses; native admission, jump and floor contact",
                     phases=plan,point_limit=limit,drive_visits=int(count)+1)
    rules += ("\n".join(rows)+"\n").encode("ascii")
    if len(rules)>16<<10:
        raise ValueError("timed air dash gameplay byte budget")
    if not existing:
        receipt.pop("air_action_budget",None)
        active["scope"] = "timed drive with terminal pose hold"
    files["gameplay.txt"] = rules
    return proof
