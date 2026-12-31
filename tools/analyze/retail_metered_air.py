"""Ordinary policy-1 air movement. Keep the controller and clip evidence together."""
from hashlib import sha256
from struct import unpack, unpack_from

from tools.analyze import retail_air_dash, retail_timed_air_dash as timed
from tools.analyze.gred_animation_controller import decode_program
from tools.analyze.retail_ground_audio import route
from tools.analyze.retail_ground_walk import local_choices, requests
from tools.analyze.retail_movement_operands import ACTOR_BYTES


def verify(image):
    # Shared handlers, turn/acceleration and motion clocks are already
    # checked by the timed movement and clip passes.
    for at, size, digest in (
            (0x800555C4,88,"c1eda1bc03a543c036484419ed62732c29c59a056a5ef3c3a3b8f2d81237c8d0"),
            (0x8005940C,156,"db575ee39441d3596dc70d3be2fc9833b0b186ef76ed0b94843a1f0df68aa285"),
            (0x800594A8,204,"ecdc678ffc7d7079142f43d1153591fc0f548d21835ec8ad170fae0b36cf2963"),
            (0x800595E4,172,"161691e5a8be77022b7c4b1660ad9444cc657a1e40b723b005c69853bf62a395"),
            (0x8005970C,64,"3fc622e42daef4a8aed65e620cfcc83d80d3d63074e7ce7f9f42b9248d20ef48"),
            (0x8005974C,112,"d5ab1f6d216b1e3770f45183021a8d2c624ad739f2a21c5867e66dabe76a865a"),
            (0x800597BC,112,"28a987c30f154e0d722dd5fa8e4e0bf52e40be1b9b6478530b06ea8a064a9cf6"),
            (0x8005F920,88,"e13611d7b5df90f53318bb8368915d3674c7dc69ba9d73e3995b2bdc5e5e8b28"),
            (0x800601D0,88,"deb4a3653c8119e72e493466b78d0b45508bbc003d4ab30c5982ed29e729fe5c"),
            (0x80061EF0,96,"577d6fe4ad48304fb938ba46e587877b885aa9304ae74922932d4ff12f1212c4"),
            (0x80061F50,820,"a0303164f9ff36232171cdf0142b752dcc55379c058bbad7c1363d8065853083"),
            (0x80062284,216,"de5e92d76b1c93c98903ec9f3b05a2fa35e95ab07c623e3ced027c88d13c50a3"),
            (0x8006235C,696,"eb1f41ee0d627b3db6d4ca36f217be042cd99742ad92f52c998e0e31429d5fca"),
            (0x800664A0,144,"0c6f2d5c5eefca037394bae294df3ae24761eebb49e8d19b6bf71f3e75dd34aa"),
            (0x80069140,152,"cc0a605c6571860084867a7a5d9980caedba2cff26b8a3c87462230dabf51d3e"),
            (0x800694E8,68,"954745e99d4cebef5c4de3c094e1f8c55305ec980e9ccd70d70a7c2c3c82cc15")):
        if sha256(image.read(at,size)).hexdigest()!=digest:
            raise ValueError(f"metered air handler changed at {at:08X}")
    if (image.read(0x80437568,4)!=bytes.fromhex("3f7ae148") or
            image.read(0x8043751c,4)!=bytes.fromhex("3f4ccccd")):
        raise ValueError("metered lift damping changed")


def resolve(image, profile, ends):
    config = int(profile["config"],16)
    # No preserved ground speed, no alternate lift, same two primary lanes.
    if (profile["configured_lanes"]!=3 or image.read(config+8,10)!=bytes.fromhex("0000000c0b14140c0307") or
            not route(image,profile,4,{5:(0x8005F920,0x8005F978)}) or
            not route(image,profile,5,{22:(0x80061EF0,0x80061F50)}) or
            not route(image,profile,6,{7:(0x8005FE04,0x8005FECC)}) or
            not route(image,profile,7,{8:(0x800601D0,0x80060228)}) or
            not route(image,profile,8,{23:(0x80062284,0x8006235C)}) or
            not requests(profile,4,2,(("8005F958",13),("8005FA1C",2))) or
            not requests(profile,7,8,(("80060208",13),("800602F8",2)))):
        return None
    turns = unpack(">5H",image.read(config+0xc0,10))
    if not all(2<=n<=119 for n in turns):
        return None
    dash = timed.phases(image,profile,ends)
    if not dash or not dash[1][3] or not dash[3][3]:
        return None
    ps,_,ds,_ = (int(s,16) for s in profile["program_and_descriptor_roots"])
    programs = local_choices(image.read,ps)
    descriptors = local_choices(image.read,ds)
    if len(programs)<=15 or len(descriptors)<=20:
        return None
    for choice,slot in ((2,6),(3,7),(4,8),(5,9),(14,24)):
        lane = bytes((0,slot,1,0))
        control = 0 if choice in (2,5) else 3
        if (not ends.get(slot) or image.read(descriptors[choice],20)!=
                b"\xff\0\0\0"+lane+b"\xff\xff\xff\0"+lane+bytes((255,control,5,0))):
            return None
    # Check complete ordinary controls, including the nonterminal fall
    # wait. Relaunch has separate upper/lower requests checked below.
    def commands(choice):
        row = decode_program(image.read,programs[choice])
        return [c["raw"] for c in row["commands"]] if row["status"]=="terminal_wait" else []
    for choice,index,flags in ((2,2,0),(4,3,0x40),(8,5,0x200)):
        if commands(choice)!=[f"0100{index:02x}0000000000","02ff000000000000",f"030000000000{flags:04x}","0001ffff"]:
            return None
    fall = commands(6)
    if (len(fall)!=6 or fall[1:4]!=["02ff000000000000","0300000000000040","0000ffff"] or
            fall[5]!="0001ffff"):
        return None
    blends = []
    for select,index in ((fall[0],4),(fall[4],14)):
        command = bytes.fromhex(select)
        if len(command)!=8:
            return None
        duration = command[4]
        if duration>60 or command!=bytes((1,0,index,int(bool(duration)),duration,0,0,0)):
            return None
        blends.append(duration)
    return turns,dash,tuple(blends)


def relaunch_plan(image, profile, ends):
    # Only project a whole-body pose when the exact paired entry, handoff
    # and every retained coarse-direction fall are equivalent on both lanes.
    roles = [r for r in profile["roles"] if r["selector"]==8]
    if len(roles)!=1 or sorted((r["site"],r["lanes"],r["program_group"],r["program_choice"])
            for r in roles[0].get("program_candidates",()))!=[
            ("800622E8",13,0,14),("80062338",13,0,15),("80062464",2,0,14),("800624E8",2,0,15)]:
        return None
    ps,_,ds,_ = (int(s,16) for s in profile["program_and_descriptor_roots"])
    programs = local_choices(image.read,ps)
    descriptors = local_choices(image.read,ds)
    if len(programs)<=24 or len(descriptors)<=20:
        return None
    def program(choice):
        row = decode_program(image.read,programs[choice])
        return tuple(bytes.fromhex(c["raw"]) for c in row["commands"]) if row["status"]=="terminal_wait" else ()
    def selection(raw, choices, slots):
        if len(raw)!=8 or raw[2] not in choices or raw[2]>=len(descriptors):
            return None
        duration = raw[4]
        if duration>60 or raw!=bytes((1,0,raw[2],int(bool(duration)),duration,0,0,0)):
            return None
        desc = image.read(descriptors[raw[2]],20)
        slot = desc[5]
        lane = bytes((0,slot,1,0))
        if (slot not in slots or not ends.get(slot) or
                desc!=b"\xff\0\0\0"+lane+b"\xff\xff\xff\0"+lane+b"\xff\x03\x05\0"):
            return None
        return slot,duration
    controls = (bytes.fromhex("02ff000000000000"),bytes.fromhex("0300000000000040"))
    terminal = bytes.fromhex("0001ffff")
    wind,active = program(14),program(15)
    fall = program(21)
    if (any(len(p)!=4 or p[1:]!=(*controls,terminal) for p in (wind,active)) or
            len(fall)!=6 or fall[1:4]!=(*controls,bytes.fromhex("0000ffff")) or fall[5]!=terminal or
            any(program(i)!=fall for i in (22,23,24))):
        return None
    first = selection(wind[0],(15,),(7,14))
    second = selection(active[0],(20,),(7,))
    falling = selection(fall[0],(4,21),(8,))
    tail = selection(fall[4],(14,),(24,))
    if not all((first,second,falling,tail)) or not first[1] or not second[1]:
        return None
    return first[0],ends[first[0]],first[1],second[1],falling[1],tail[1]


def bind(image, profiles, binding, actor, clips, timing, active, blend, files, receipt):
    rules = files["gameplay.txt"]
    if (not active or not blend or not receipt or binding.get("selected_record")!=0 or
            retail_air_dash.ordinary_route(image,profiles,binding,rules)!=0 or
            any(not image.read(int(p["config"],16)+17,1)[0] for p in profiles)):
        return None
    ends = {c:timed.clip_end(clips,timing,c) for c in (6,7,8,9,14,23,24)}
    plans = {resolve(image,p,ends) for p in profiles}
    if None in plans or len(plans)!=1:
        return None
    turns,phases,fall_blends = plans.pop()
    record = actor[:ACTOR_BYTES]
    digest = sha256(record).hexdigest()
    if (len(record)!=ACTOR_BYTES or not binding.get("return_candidates") or
            any(r.get("record_sha256")!=digest for r in binding["return_candidates"])):
        raise ValueError("metered air record mismatch")
    meter = unpack_from(">7h",record,4)
    lift_turn,dash_turn = unpack_from(">2f",record,0x34)
    pitch, = unpack_from(">h",record,0x42)
    accel,launch,relaunch,initial,drift,speed,change,vertical,count,bias,gravity,burst,cap,up,down = unpack_from(">15f",record,0x44)
    if (meter[:3]!=(10000,0,2000) or not all(0<n<=10000 for n in meter[3:]) or
            record[0x41]!=1 or not 0<=pitch<=16384 or not 0<accel<=4 or bias or vertical or
            not 0<=initial<=32 or not all(0<n<=32 for n in (launch,relaunch,cap,up)) or not -48<=down<0 or
            not 0<=drift<=16 or not 0<=lift_turn<=1 or not 0<=dash_turn<=1 or
            not .4<=speed<=32 or not -4<=change<=0 or not 1<=count<=59 or count!=int(count) or
            speed+count*change<=0 or not -8<=gravity<=-.01 or not -8<=burst<=-.01 or record[0x3e]>120):
        return None
    wind,drive,recovery,_ = phases
    old = f"air-action-budget={record[0x9f]}\n".encode()
    previous = f"air-dash-blend=0|{drive[3]}|0|0\n".encode()
    lines = rules.splitlines()
    if (rules.count(old)!=1 or rules.count(previous)!=1 or blend["durations"]!=[0,drive[3],0,0] or
            active["source_blend"]!=[1,drive[3]] or receipt.get("source_level")!=1 or
            receipt.get("retail_behavior_verified") is not False or
            receipt.get("air_action_budget")!=timed.budget_receipt(record[0x9f]) or
            any(lines.count(s)!=1 for s in (b"air=0:24",b"body-record=0",b"air-dash=0:23|0",b"walk-stick=30")) or
            any(l.startswith((b"air-meter=",b"metered-lift",b"metered-relaunch",b"air-jump-points=",b"air-dash-drive=",
                              b"air-dash-turn=",b"ground-jump=",b"landing-clip=",b"takeoff-clip=",b"move-charge="))
                for l in lines)):
        raise ValueError("conflicting metered air profile or receipt")
    damping, = unpack(">f",image.read(0x80437568,4))
    snap, = unpack(">f",image.read(0x8043751c,4))
    carry, = unpack(">f",image.read(0x80437534,4))
    retention, = unpack(">f",image.read(0x80437524,4))
    lift = (launch,relaunch,accel,pitch,lift_turn,initial,cap,up,-down,damping,snap,record[0x3e],*turns)
    durations = [r[3] for r in phases]
    rows = ["air-meter="+"|".join(map(str,meter)),
            "metered-lift="+"|".join(format(n,".9g") for n in lift),
            f"metered-lift-clips=0:6|{ends[6]}|0:7|0:8|{ends[8]}|{fall_blends[0]}|{fall_blends[1]}",
            "landing-clip=0:9",f"air-dash-turn={dash_turn:.9g}",
            f"air-dash-drive={int(count)+1}|{speed:.9g}|{-change:.9g}|{-burst:.9g}|hold:{drive[2]}",
            f"air-dash-windup=0:{wind[0]}|{carry:.9g}|"+"|".join(str(n>>1) for n in turns),
            f"air-dash-recovery=0:{recovery[0]}|{recovery[1]}:{recovery[2]}|{retention:.9g}|{-gravity:.9g}|{drift:.9g}",
            "air-dash-blend="+"|".join(map(str,durations))]
    relaunches = {relaunch_plan(image,p,ends) for p in profiles}
    relaunch_clips = relaunches.pop() if len(relaunches)==1 else None
    if relaunch_clips:
        rows.append("metered-relaunch-clips=0:"+"|".join(map(str,relaunch_clips)))
    updated = rules.replace(old,b"").replace(previous,("\n".join(rows)+"\n").encode())
    if len(updated)>16<<10:
        raise ValueError("metered air gameplay byte budget")
    files["gameplay.txt"] = updated
    receipt.pop("air_action_budget")
    active["scope"]="metered drive with release gate and terminal hold"
    blend["durations"]=durations
    scope = "ordinary air meter, lift and dash; native input, landing duration and terrain"
    return dict(record=0,policy=1,meter=meter,turns=turns,phases=phases,release_visits=int(count)+1,
                takeoff_end=ends[6],fall_blends=fall_blends,unit_rate=True,retail_behavior_verified=False,
                relaunch_clips=relaunch_clips,scope=scope if relaunch_clips else scope+", native relaunch pose")
