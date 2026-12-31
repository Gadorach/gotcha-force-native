"""Append a grounded authored X-bomb trial to two exact normal Workshop profiles."""
from hashlib import sha256
import json
from pathlib import Path
import struct

from tools.analyze.retail_action_links import ActionLinker
from tools.analyze.retail_code_atlas import read_bounded
from tools.extract.battle_initial_target import SOURCE_SHA256


# Normal AFS member, digest, existing B key and call, new type-15 key and call.
PILOTS = {
    0x0000: (485, "06134b973ea5e4843a1fa169c12e2e74415d2aa90341d3c23d720a6b6e270399", 0, "800705EC", 0, "80071678"),
    0x000A: (495, "d58b8ca4bf80cb58543d32392af48d8f25fd797fa96065df0904ddbe5200d084", 4, "800705AC", 3, "800716C0"),
}
MOTION_SHA256 = "965b57fb4994a6274c3c5e0d7f77fc67eabb9326617db84f5a08f6f4de9ae284"
EVIDENCE = {
    "x-cue": "347d87226b3dc32b23284b04112a8e707da47f97ea8f67c9e4172e2ea650411b",
    "aim": "be48efd3435f6108d5adc3b058d508db969a746352620e54a7ec473cf8a6fc6d",
    "actor-area": "c38d7c2c04e4be7bd04a3371f47b0bb61224bede91058518dd030f891addbf64",
    "floor-contact": "c04ed8d69b761ebb4b1c5ed9bd993145baff251220c61b30eeff2a32aebc2f3f",
    "area": "cf0cfd5ab6c0b34d4bac8f97ea3ba6f5aa7271c826b5856d9f5cb25785ba56f4",
}
POSE_BANKS = (0x802BDE80, 0x802BC080, 0x802BD780, 0x802BAE60)
X_SLOT = (4, 0, 274144)
# Admission 0, phase setup 1, then 21 phase-one visits for both programs.
# Only Normal Ninja has a continuous recovery trace through visit 48.
NATIVE_TIMING = {"release_tick": 22, "move_ticks": 48, "refill_ticks": 300, "flight_ticks": 120, "area_queries": 16}


def gameplay_rows(model):
    if model not in PILOTS:
        raise ValueError("unqualified grounded bomb profile")
    timing = NATIVE_TIMING
    return (
        "# Ordinary grounded X: unit-rate cue converted to a native action marker."
        if not model else "# Grounded X: unit-rate cue; native 48-visit recovery stand-in.",
        f"stock=bomb-stock|5|{timing['refill_ticks']}",
        f"projectile=ninja-bomb|orb|1|40|0|0.3|0|10|{timing['flight_ticks']}|10|stop-on-stage",
        "origin=ninja-bomb|11|55|0|0|fixed",
        "look=ninja-bomb|18|232|146|43",
        "ballistic-aim=ninja-bomb|0.8",
        "ballistic-gravity-refit=ninja-bomb|4|0|7.5|0.15",
        f"impact-area-scaled=ninja-bomb|impact|310|0.01|0.1|1.25|{timing['area_queries']}|20",
        "impact-area-shapes=ninja-bomb|shared",
        f"move=ninja-bomb|x|20|grounded|{timing['move_ticks']}|4:0",
        f"release=ninja-bomb|{timing['release_tick']}|bomb-stock|1|ninja-bomb",
    )


def qualify(image, evidence_dir=None):
    if image.sha256 != SOURCE_SHA256:
        raise ValueError("unqualified Ninja bomb source")
    root = Path(evidence_dir) if evidence_dir is not None else Path(__file__).resolve().parents[2] / "docs/api-map"
    reports, files = {}, {}
    for label, digest in EVIDENCE.items():
        name = f"gg4e08-bomb-{label}.json"
        raw = read_bounded(root / name, 64 << 10)
        if sha256(raw).hexdigest() != digest:
            raise ValueError(f"unqualified Ninja bomb {label} receipt")
        report = json.loads(raw)
        if (report["kind"], report["source_dol_sha256"]) != (f"gf-retail-bomb-{label}", SOURCE_SHA256):
            raise ValueError(f"Ninja bomb {label} receipt disagrees with source")
        reports[label] = report
        files[f"docs/api-map/{name}"] = digest
    ids = {f"gg4e08:{m:04x}" for m in PILOTS}
    for label in ("x-cue", "aim", "actor-area", "floor-contact"):
        if not ids <= {r["borg"] for r in reports[label]["pilots"]}:
            raise ValueError(f"Ninja bomb {label} missing an exact pilot")
    if ActionLinker(image, {}, ()).action_entry_descriptor(POSE_BANKS, 4, 0) != (4, 0, 4, 0):
        raise ValueError("Ninja bomb P4:0 descriptor disagrees")
    from tools.analyze import retail_bomb_x_cue
    sources = retail_bomb_x_cue.qualify(image)
    if sources != [pilot["source"] for pilot in reports["x-cue"]["pilots"]]:
        raise ValueError("Ninja grounded X program or dispatch changed")
    for model, (_, _, _, _, key, site) in PILOTS.items():
        pilot = next(r for r in reports["x-cue"]["pilots"] if r["borg"] == f"gg4e08:{model:04x}")
        for name, refill in (("paid", 300), ("carrier-pool-empty", 300), ("stock-empty", 0)):
            case = next(r for r in pilot["cases"] if r["case"] == name and not r["declared_actor_flag_5e0_bit_0x40"])
            if (case["program"] != "802BE5EE" or case["positive_cue_first_visit"] + 1 != NATIVE_TIMING["release_tick"]
                    or case["debit_attempts"] != 1 or case["refill_clock"] != refill):
                raise ValueError("Ninja grounded cue or debit timing disagrees")
        row = image.read(0x802D6D68+56*key, 56, "data")
        if (row[2:4] != b"\x0b\x01" or struct.unpack_from(">4f", row, 4) != (55, 0, 0, 40)
                or row[44:46] != b"\x00\x00" or struct.unpack_from(">H", row, 46) != (model,)
                or reports["area"]["source"]["common_collision"]["group"] != 3
                or reports["area"]["source"]["common_collision"]["raw_radius"] != 310
                or image.read(0x802DA0B8,36,"data") != struct.pack(">4H6fi",22,3,4,0,.01,1.25,.1,9,.02,0,12)
                or not any(r["borg"] == f"gg4e08:{model:04x}" and (r["key"], r["release_site"]) == (key, site)
                           for r in reports["aim"]["pilots"])):
            raise ValueError("Ninja bomb origin or factory evidence disagrees")
    return {
        "scope": "exact normal Normal Ninja and Sasuke, authored grounded X appended to Workshop B",
        "borgs": sorted(ids), "source_evidence": files, "retail_behavior_verified": False,
    }


def bind(model, member, digest, gameplay, receipt, evidence, *, motion, clips, timing, joints, level):
    if model not in PILOTS:
        return gameplay
    source_member, source_digest, b_key, b_site, key, site = PILOTS[model]
    if (member, digest) != (source_member, source_digest) or sha256(motion).hexdigest() != MOTION_SHA256:
        raise ValueError("Ninja bomb requires its exact normal member and motion bank")
    if (len(joints) <= 11 or joints[11]["index"] != 11 or X_SLOT not in tuple(map(tuple, clips))
            or tuple(level[5:9]) != (5, 5, 0, 300)):
        raise ValueError("Ninja bomb requires the normal key-11 rig, P4:0 clip and channel-2 stock")
    pose = [r for r in timing if r["archive_offset"] == X_SLOT[2]]
    if (len(pose) != 1 or pose[0].get("aobj_flags") != [0] or pose[0].get("authored_end_frames") != [45.]
            or pose[0].get("strict_metadata_refusals") or pose[0].get("animated_joint_count") != 20):
        raise ValueError("Ninja bomb requires a bounded strict 4:0 pose")
    if (receipt.get("body_binding"), receipt.get("source_normal_factory_family"), receipt.get("source_normal_factory_key"),
            receipt.get("source_release_site"), receipt.get("retail_behavior_verified")) != (
            "strict record zero", "type-14", b_key, b_site, False):
        raise ValueError("Ninja bomb requires the existing ordinary B Workshop profile")
    if "ninja_bomb_test" in receipt:
        raise ValueError("Ninja bomb test cannot replace an existing bind")
    lines = gameplay.splitlines()
    if (not gameplay.endswith(b"\n") or lines.count(b"variant=normal") != 1 or lines.count(b"body-record=0") != 1
            or lines.count(b"release=basic-shot|6|shot-stock|1|shot") != 1):
        raise ValueError("Ninja bomb requires an unchanged normal-only B release")
    if any(line.split(b"|")[1:2] == [b"x"] for line in lines if line.startswith(b"move=")) or any(
        line.startswith((b"stock=bomb-stock|", b"projectile=ninja-bomb|", b"move=ninja-bomb|")) for line in lines
    ):
        raise ValueError("Ninja bomb cannot replace any existing X action or bomb identity")
    receipt["ninja_bomb_test"] = {
        **evidence, "source_factory_family": "type-15", "source_factory_key": key, "source_release_site": site,
        "source_stock_channel": 2, "source_cost": 1, "pose": "4:0", "pose_policy": "single authored full-body lane",
        "native_timing": NATIVE_TIMING,
        "body_record": 0, "native_base_damage": [10, 20],
        "source_timing_converted": True, "continuous_completion_verified": key == 0, "launch_audio_bound": False,
    }
    return gameplay+("\n".join(gameplay_rows(model))+"\n").encode("ascii")


def action_sounds(image, banks, *, landing=False):
    """Installer +0x4e8, the two primary descriptor lanes and type-5 key zero."""
    from tools.analyze.retail_projectile_sfx import tone_candidate
    if image.sha256 != SOURCE_SHA256:
        raise ValueError("unqualified Ninja sound source")
    for at, size, digest in (
            (0x8006F4F8, 276, "9bedc00559917b9e5fa76d02977c59be604bed473605fc394e3df7af750ee800"),
            (0x8004D244, 0x1F4, "a513df92ad8226964348a82c762732d13251847ef6fe670ffce25b330976fbdf"),
            (0x80055630, 0x80, "6187cadd9b32692c6ff90b7d458651fc951198e4cfcffb4cbd07fb2ef04a5803"),
            (0x8005B880, 0x238, "71bfba1f134f138a8122336cb53b1994997f2d7cf855ecad35babd8655cecd70"),
            (0x802D3CA0, 8*25, "7ff06ecc2b6706e140809fbc0621237bc28bc6c4f12170c338f525de56fad080"),
            (0x80086084, 0x1E4, "336ef667addefcfec2d795c35aeadcde026a043547a27f977f14529362b6dcfd"),
            (0x802DA0B8, 36, "2238d112e70aa6c08ad908f1a1956d14cbd9fe8518b0efe1e9bf1393e53b9a19")):
        if sha256(image.read(at,size)).hexdigest()!=digest:
            raise ValueError(f"Ninja sound callback or table changed at {at:08X}")
    root, = struct.unpack(">I",image.read(0x802D3AD4+52,4))
    if root!=0x802D3CA0:
        raise ValueError("unexpected Ninja actor sound table")
    linker = ActionLinker(image, {}, ())
    scripts, cues = {}, set()
    for group, choice, clip, expected in ((3,0,(1,1),(11,12)),(3,1,(1,2),(13,14)),(4,0,(4,0),(22,23))):
        address = linker.table_choice(POSE_BANKS[2],group,choice)
        descriptor = image.read(address,20)
        if (tuple(descriptor[4:6])!=clip or tuple(descriptor[12:14])!=clip or
                (descriptor[8],descriptor[16])!=expected):
            raise ValueError("Ninja sound scripts disagree with motion descriptors")
        for script in expected:
            rows = bytearray()
            for offset in range(2):
                row = image.read(root+8*(script+offset),8)
                frame,clock,branch,cue,last,_ = struct.unpack(">HBBHBB",row)
                if not frame or clock!=1 or branch>1:
                    raise ValueError("unsupported actor sound clock or branch")
                rows.extend(row)
                cues.add(cue)
                if last==255:
                    break
            else:
                raise ValueError("unterminated Ninja sound script")
            scripts[script]=bytes(rows)
    blast, = struct.unpack(">i",image.read(0x802DA0B8+32,4))
    if cues!={9,10,15,103} or blast!=12:
        raise ValueError("unexpected Ninja sound selectors")
    # All five are direct, single-layer common effects. The reader rejects
    # randomized/linked samples; the unit-size branch keeps cue 103.
    tones={}
    for cue,digest in (
            (9,"f3fd6766fb8b2149194b35cab5b2913fb1f0766404e38b45b846cf0a9f896e37"),
            (10,"aa28c08b98f5ebd0dd96f4d9af2f83a53ecc68f98fc8824afc2413854a3eed46"),
            (15,"e69249208f16738b564bb5ec2d5ba07f8780a5c9acd4fb4853c67822e2acf84a"),
            (103,"40967ef008dbe16212912423313ed6b65d8f21420a35f139458896fe4c1570dc"),
            (12,"5102f8b4918eb3643c40ccb9eabff35bacc420a75b1288fde414c6d137b1b0d9")):
        tone=tone_candidate(cue,banks)
        if tone.get("bank")!="snd_com01" or tone.get("tone_record_sha256")!=digest:
            raise ValueError("Ninja sound tone mismatch")
        tones[cue]=(tone["bank"],tone["tone"])
    if landing:
        # 8005D390 calls 800F0854 with the receiver. Both model high
        # bytes are zero, selecting the first word in 8031B834.
        for at,size,digest in (
                (0x8005D258,0x1FC,"5e446d945cb074c23a95e4a54c41af5354f3eef93d828c31c9e91432d6546718"),
                (0x800F0854,0x38,"2a0c94a258c1f6d9f9934d21589373d47550a75486ed6df7236917a98aa8e3f0")):
            if sha256(image.read(at,size)).hexdigest()!=digest:
                raise ValueError("unexpected landing sound callback")
        cue,=struct.unpack(">i",image.read(0x8031B834,4))
        tone=tone_candidate(cue,banks)
        if (cue!=16 or any(model>>8 for model in PILOTS) or tone.get("bank")!="snd_com01" or
                tone.get("tone_record_sha256")!="7dcb500aa956e4d6c05ee48c124d57669f60c2aeaaf82b1ed3196ad91ca57286"):
            raise ValueError("unexpected landing sound tone")
        tones[cue]=(tone["bank"],tone["tone"])
    return scripts, tones


def bind_action_sounds(model, files, receipt, scripts, pcm):
    from tools.extract.native_bundle import fnv32
    rules=files["gameplay.txt"]
    if (model not in PILOTS or "neutral_chain_preview" not in receipt or "ninja_bomb_test" not in receipt or
            b"pose-both=ninja-bomb|6\n" not in rules or b"neutral-motion-" in rules or b"impact-area-sound=" in rules):
        raise ValueError("Ninja motion sounds need the exact unbound chain and grounded X")
    payload=b"".join(struct.pack(">BBH",idx,len(rows)//8,0)+rows for idx,rows in scripts.items())
    bank=struct.pack(">4sHHIIHHIIII",b"GFSE",1,len(scripts),36+len(payload),fnv32(files["visual/body.hsd"]),
                     model,0,0,0x3e4ccccd,0x3f333333,0x40000000)+payload
    lines=[f"neutral-motion-sounds=ninja-bomb|22|23|45|{bank.hex()}"]
    clips={}
    for cue in (9,10,15,103,12):
        path=f"audio/motion-{cue}.pcm" if cue!=12 else "audio/explosion.pcm"
        data=pcm[cue]
        if path in files or not 0<len(data)<=48000*4*(4 if cue==12 else 3) or len(data)%4:
            raise ValueError("conflicting or invalid Ninja sound PCM")
        clips[path]=data
        lines.append(f"neutral-motion-sample={cue}|{path}" if cue!=12 else f"impact-area-sound=ninja-bomb|{path}")
    if "neutral_response" in receipt:
        path="audio/landing-impact.pcm"
        data=pcm.get(16,b"")
        if (path in files or b"neutral-landing-sound=" in rules or not 0<len(data)<=48000*4*3 or len(data)%4 or
                files.get("visual/response.gfnr",b"")[24:26]!=b"\x00\x10"):
            raise ValueError("landing audio requires the matching response cue")
        clips[path]=data
        lines.append(f"neutral-landing-sound=16|{path}")
    rules+=("\n".join(lines)+"\n").encode("ascii")
    if len(rules)>16<<10:
        raise ValueError("Ninja motion sounds exceed profile budget")
    files.update(clips)
    files["gameplay.txt"]=rules
    receipt["motion_sounds"]=dict(scripts=list(scripts),pose_cues=[9,10,15,103],area_bound=12,
                                   scope="two primary pose clocks, unit scale, native X recovery and dry PCM")
    if "neutral_response" in receipt:
        receipt["motion_sounds"]["landing"]=16
