"""Normal battle equipment records; native cosmetics, not source child actors."""
from hashlib import sha256
import struct

from tools.analyze.retail_dragon_art import record_receipts


MODELS={0x0001,0x0007,0x0208,0x020E}
TEXT=(
    (0x8004D6DC,0x120,"b535c53883dd53802ea62328429673bd04318b6b94b54e9b45a77d2282a72ec0"),
    (0x8004D850,0x128,"9360b02303d875ac76cd9fd49d871e4feba13d1a08acc009faf04224f2093fe3"),
    (0x8004D978,0x114,"67e0319d4c9af6863b53151d67f7f2c8c483f883b153a598ae6f7e8b2a0049ea"),
    (0x8004DABC,0x11C,"4da2aeabb087c0d3bfafc19f64ea61df92887926b51d2577084137c7d4fedfce"),
    (0x8006F708,0xB8,"415eb157bfe22141c3216e612b9f399f02b3cfc870cc7bb93f920a000a3486e1"),
    (0x8004C424,0x64,"be8ac95c75902d94a0afcbb214ac797ca8f501e0676336d015a424da509cc839"),
    (0x800EA5FC,0x20,"db2befae7f9e1872f61d5e3b1faf748622fbf791ce15dcd14ad2b1594984fed7"),
    (0x80098220,0xF4,"fc023d22b14772b341d44e7829be61313536221772ff060b527051b4e09cc472"),
    (0x80098368,0x198,"30751e37041fc587a2c30eefb5961d4bf5188da274f24448120379e63e55a963"),
    (0x80098774,0x98,"6768e651513d837af492299e9f7910cdfc8a6723d48f808b706238a712b0218a"),
    (0x80098500,0x244,"c7d2ff23d3a55ce00bc1dc5e0483dfbf001e612ea4f04d33523636bf7ee766f3"),
    (0x800480F4,0x194,"e34cfd16650674676ffb660fd198fc2de9c4a8b66eab6da2b871357f9683733a"),
    (0x800F1DC4,0x6C,"89950b00e6516a5cf6c9c1da87f5a3c1385345aa6c7baf50d3b53e9285f535cc"),
    (0x80047AA4,0x194,"d1034c09b0f68dabce25aa8dc2fd55eb99b31ee2e017cf379fad8fa7c23eb779"),
    (0x8000332C,0x10,"e9dbf99242c63ba10ba9265e0633f0d8f791d287774eef376a20d7ced0a70ce2"),
    (0x800A7048,0x50,"1b9b4977340cd7f1d4f3df12e580a14dacfb4229efae8fb2597b2886c3354923"),
    (0x800AE630,0x104,"e95b2d58163f2d3a6b50f0dfb535018276c0ae285aa7405958a9c88b71f724a4"),
    (0x800AE788,0x1D4,"b8b4f37c92a67b038290f75d32f1535fc8c7478265c3f71575040143f4ad65d6"),
    (0x800AECE0,0xB8,"997add6814cf348465effc9e3ebec9615f165d9c08e6471af237977e51d6ed3e"),
    (0x800BB4BC,0x68,"880bce8cc4a8eb16f5c9fe169d9ff1be5487bf2651467fb9be06f960a7ffae43"),
    (0x800BE58C,0x110,"f5fe3ad10f9a48b86d7633ad5ba8db2a3567fd263cc2aac884475ed472b1a3d5"),
    (0x800BE6F0,0x170,"62753c8fa096c1d9c8e34e54730426aec887144b68faaee11e630efac15ce63a"),
    (0x800BE8EC,0x5C,"cce39f0de07b3a921dbe764dc33138bad7685122d462ed57b99fa92c89d5e9c7"),
    (0x800F1B28,0x110,"100ffea562bf571179e3bf3b15e3e1ca1a17e31a2d458fdb8ff6e5fd21b4974b"),
    (0x800F1C8C,0x108,"9e41fd0aa0317de0ec6ad23e780b39856f3b2ac5ce1ee88fc69a3b830b8ef10f"),
    (0x800F1D88,0xC,"ee80053a3f0ece331025ccb74950ebf4669ea451437f50033a05a6377759ec6c"),
)
DATA=(
    (0x80433A80,4,"35be6c5ea73a15df3a8b24eaf7fa60c7e43629edd99679a9c8cc16e2b2932a7e"),
    (0x80434440,4,"f51547a1a20e20fdd2a1d0eaee13cd252edc1c047f757bcc38020fc45477e20e"),
    (0x802FA958,24,"37bae302cec754884f74c7f8e71ec1e62b68d44f861e48553a109a03db39b84f"),
    (0x802FA9CC,44,"e6e8b621d3e7a1cd6bedc84da1490f4da463cca3b29c90a84684bf20696cb63c"),
    (0x80301AA8,48,"ed9b211d97245fd92db412fe6e6f0cf5e5c810e10f78c58fdaa540ca79d96d0d"),
)


def verify_source(dol):
    for kind,spans in (("text",TEXT),("data",DATA)):
        for at,size,digest in spans:
            if sha256(dol.read(at,size,kind)).hexdigest()!=digest:
                raise ValueError(f"equipment {kind} signature: {at:08X}")


def equipment(dol, model, archive, joints, parts):
    if model==0x0001:
        joint=dol.read(0x80433990,1,"data")[0]
        point=struct.unpack(">3f",dol.read(0x802DC800,12,"data"))
        # 80098368 explicitly seeds phase 5 before the first 80098500.
        target,seed=struct.unpack(">h8xh",dol.read(0x802DC854,12,"data"))
        if (joint,point,target,seed)!=(3,(0.,3.,-31.5),-16384,-13654):
            raise ValueError("Cutter phase-zero mount or initial angle")
        rows=[{"slot":"cutter","joint":joint,"record":7,"point":list(point),"angles":[-90,0,0],
               "turn":"546|0|0","seed":seed}]
        kind="Cutter normal phase 0, phase-5 initial X; no attack phases or auxiliaries"
    elif model==0x0007:
        selectors=dol.read(0x80433A80,2,"data")
        mounts=struct.unpack(">6f",dol.read(0x802FA958,24,"data"))
        if selectors!=bytes((10,6)) or [(p["joint"],p["record"]) for p in parts["default_candidates"]]!=[(7,1)]:
            raise ValueError("Cyber exact hand or arm origins")
        rows=[{"slot":f"arm-effect-{i}","joint":joint,"record":8,"point":list(mounts[i*3:i*3+3]),
               "angles":[0,0,0],"spin":"y|32|forward" if i==0 else "y|32|reverse"}
              for i,joint in enumerate(selectors)]
        kind="Cyber normal state-0 record 8 on both arms; authored continuous spin, not source visibility or stock gating"
    elif model in (0x0208,0x020E):
        key=int(model==0x020E)
        record,joint,group,rx,ry,rz,x,y,z=struct.unpack(">6h3f",dol.read(0x80301AA8+24*key,24,"data"))
        if (record,joint,group,rx,ry,rz,x,y,z)!=(10,11,9,0,0,-16384,30.,-5.,0.):
            raise ValueError("lance mount row")
        glow=dol.read(0x80434440,2,"data")[key]
        if glow!=13:
            raise ValueError("lance second child record")
        rows=[{"slot":"shield","joint":joint,"record":record,"point":[x,y,z],"angles":[0,0,-90]},
              {"slot":"lance","joint":7,"record":glow,"point":[0,0,0],"angles":[0,0,0]}]
        kind="normal shield and lance, regular render copies; no child collision or lifetime simulation"
    else:
        raise ValueError("not an equipment pilot")
    selected=record_receipts(archive,{p["record"] for p in rows})["records"]
    if any(p["joint"]>=len(joints) or selected[p["record"]]["empty_static"] for p in rows):
        raise ValueError("equipment cannot bind its exact joint or record")
    return {"scope":kind,"parts":rows,"records":selected,"source_child_runtime_verified":False,
            "native_mount_admitted":True,"add_right_hand":model==0x0007}


def equipment_rules(evidence):
    if not evidence["native_mount_admitted"]:
        raise ValueError("equipment record evidence is not a qualified native mount")
    lines=["part-record=right-hand|7|1"] if evidence.get("add_right_hand",True) else []
    for p in evidence["parts"]:
        slot=p["slot"];light="|".join(f"{v:.9g}" for v in (*p["point"],*p["angles"]))
        lines.extend((f"part-record={slot}|{p['joint']}|{p['record']}",f"part-pose={slot}|{light}"))
        if p.get("spin"):
            lines.append(f"part-mount-spin={slot}|{p['spin']}")
        if p.get("turn"):
            lines.extend((f"part-turn={slot}|{p['turn']}",f"part-turn-start={slot}|{p['seed']}|0|0"))
    lines.extend(f"part-hierarchy={k}" for k in sorted(evidence["records"]))
    return ("\n".join(lines)+"\n").encode("ascii")
