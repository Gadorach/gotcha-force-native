"""Qualify the ordinary opponent reticle, independent of weapon admission."""
from hashlib import sha256
import struct


BANKS = (
    ("single", 2707, b"ckpt00_mdl.arc", "e8033114a0829aea5e44c87a89fc563e93eb8d3879db94bb47a46f90d2859013"),
    ("split", 2708, b"ckpt01_mdl.arc", "61636e492c27721d4fd6dc1aea727163660901cad84e29a83029ae5da2a52c5e"),
)
NAME_MODEL = (2730, b"name00_mdl.arc", "8c457314415f5c281b66b90ff1985114524f7f040d2a28b3c30b2cbb1e3452bc")
NAME_FONT = (2856, b"nm_msg.mdt", "9742c48f6cb6f024f336f4e917de46438170ddc75b5b92cfec6b63073f5d42bb")


def qualify(image):
    for address, size, digest in (
        (0x800562B8, 0x100, "fedd00f1c8341fa39060b4556056cfab5c46dd6e6a5dad2c88643e66b760070b"),
        (0x80055DCC, 0x118, "7f60ab140ba8c7261c2ad34d87e1f41962e0c870e435a5c0efc12f216e6fb4a2"),
        (0x8006AE60, 1520, "6b725b93ac0755d146b4a67fe61ec81127d98afccc77ca5c3fcd990fa199b50a"),
        (0x800808B4, 0xAF4, "80cfa6e7b0514fc4775e1105350d88d8040adec302afadb55e3f38c280c97db5"),
        (0x802D7188, 22, "4688151705bd5be170a9439ff3f218aeb7ea853a317a2be20d44f63040c6386f"),
        (0x80437A50, 72, "96992959301c402a05bb7361c26adcbea4b76295f9016cc370234c9917147319"),
        (0x80043890, 76, "0bf01f0b0d2120c9abd349760b61c8d11c2a082a97bad8de2657edd5df69b52c"),
        (0x800438DC, 112, "724fef7f0ac38b8814ed2d9c210c913162eab328ecf50f656b1a9beee75a6e2d"),
        (0x80043758, 88, "4b8e3d894d319fdaa63665a7482778f7398451b77c4b2ffb17860491562f102b"),
        (0x800437B0, 224, "daf7101f631fb101a1706a6b2769533811c017e6eca1f0b9db0deb20e790723e"),
        (0x80096BC4, 328, "13c76a2b0a7324911b0de6f0a3030ca8e1dd181e790aaf539214a73999cc39cb"),
        (0x80029FD4, 152, "e0acf83ba6710f6778c05b98cc8548974a0a62dd868e230c452054e4275dd7f5"),
        (0x80097D04, 336, "2e0793eef87c1e18bc2c963b4c478a3aca20e6721545506cee8a8d2e26debabe"),
        (0x80098044, 64, "62d4c695a9fe5494f7622ed746cdec67e726de482f68c5f9130aad5bebad134b"),
        (0x80098084, 400, "4aa7589a5f4cff357776879c5a030a17d78343a40122c17070c4cb5dffdade98"),
        (0x802CFDA0, 20, "74b9befbcc0b0991b3190ce4c6cba199d09cf87b73df8185e26aa7c317a52c04"),
        (0x802B0AF8, 80, "75a4bf767b52066e6ab3c6d6e9dafc341fa039c10aa8a152fa07fb0ec98af2b0"),
        (0x80436EF0, 8, "ead534cd0bd215ec6e4370c911bf898f8d87b0905d869428b1a0a145d0130101"),
        (0x80437DA8, 2, sha256(b"\x81\x40").hexdigest()),
    ):
        if sha256(image.read(address, size)).hexdigest() != digest:
            raise ValueError(f"target HUD source mismatch at {address:08X}")


def ranges(record):
    # +814 and +838/83C/840. Only publish a common value if all three
    # movement states agree; never infer a movement flag from a native pose.
    far, = struct.unpack_from(">f", record, 0x80)
    close, air, special = struct.unpack_from(">3f", record, 0x140)
    if not (0 <= far <= 40000 and 0 <= close == air == special <= 40000):
        return None
    return f"target-ranges={far:.9g}|{close:.9g}"


def qualify_anchor(image):
    """Normal owner, unlinked record-zero rig, persistent body descriptors."""
    qualify(image)
    for at, size, pin in (
        (0x8006B450, 932, "cfc8c375b1bce3d53cbfe9f1d3283341bc7c8ca09ff463b1afaed3a838eca0a7"),
        (0x8006B7F4, 92, "227945853f20b8b08ef9f71c6dde02a0ea8136652eb1e4e5d034fdab962d5b12"),
        (0x8006B850, 528, "8a01e4c3f1a21269d2b9fb98b2d6c71ab2d46859d9670049069db7c6eafabb51"),
        (0x8006BA60, 324, "6e6ac8ad748a9cdba5b2cb8a7a2b69c6f2594f583eac060390f60206a61fcbb3"),
        (0x8008AB30, 336, "9af045cf898354aadd281a64834e3cdde963848553ea25260df7d4f3de9b439b"),
        (0x8008AA40, 240, "48b0c49de83b28a396e02f233ec8298596003ab69f3746744c69ab3acb14d682"),
        (0x8008A65C, 996, "92fa6953e7aea5fe06460450ea539bf738406dc0632251b89ccba4c973b3adf4"),
        (0x8008A2BC, 788, "2c811080af75624f6664c00f6e11b229fdb83bea44b41482b53b2ed14d2f0528"),
        (0x8003A4B8, 300, "b3238a9a5df814d1f999a4007e720d90c7c090d74a263d9542e138a21044aea2"),
        (0x8003A5E4, 792, "c061830cbfaee70e83dbbb502a66c10e4d12c4ba053f28695885896a2df7c0c3"),
        (0x8003A8FC, 1020, "81b005a53be4266741847b811983b2819fe5f3ba57aa08a6a1a6c5a0bcc620a2"),
        (0x8003ACF8, 1144, "abc5c260ec2c303647383ca976d5a1e67bbf6c3044a59a45dbdf2b65fc0ca321"),
        (0x8003B170, 404, "d860895a26a36c0288e9ba750edace11d62e5c7ca3a79cb307d1772eaefecfbd"),
        (0x8003B304, 2692, "06a06236e9e610b581fa099742287697a9b2dbae47168ef0a3f5ac1e13f44edc"),
    ):
        if sha256(image.read(at, size, "text")).hexdigest() != pin:
            raise ValueError(f"target anchor source mismatch at {at:08X}")
    if (image.read(0x802D39A0, 8) != struct.pack(">II", 0x8006B850, 0x8006BA60) or
            image.read(0x802DA740, 12) != struct.pack(">III", 0x8003A5E4, 0x8003ACF8, 0x8003B304) or
            image.read(0x802DA758, 12) != struct.pack(">III", 0x8003A4B8, 0x8003A8FC, 0x8003B170) or
            image.read(0x8043EA20-28124, 4) != struct.pack(">f", .01)):
        raise ValueError("target anchor dispatch or matrix threshold mismatch")


def preferred_anchor(hit, joints, *, sphere_radius=False):
    # 8A2BC includes flag 400 in the target list. 6B850 prefers flag 200
    # within the winning owner. 6BA60 retains a preferred selection.
    if len(hit) != 7840:
        raise ValueError("target anchor needs the exact normal collision block")
    preferred = []
    for index in hit[:32]:
        if index >= 128:
            break
        if index >= 32:
            raise ValueError("target anchor body list extent")
        # 8AB30 allocates per header visit. Some rigs repeat a non-target
        # descriptor. A repeated preferred row counts as two candidates.
        descriptor = struct.unpack_from(">BBHHhhH3f", hit, 32+80*index)
        if descriptor[2] & 0x600 == 0x600:
            preferred.append((index, descriptor))
    if len(preferred) != 1:
        return None
    index, (shape, joint, flags, parameter, start, end, extra, *point) = preferred[0]
    if (shape not in (0, 1, 2) or flags & 0x81 or (parameter, start, end, extra) != (0, 0, -1, 0) or
            joint >= 32 or joint >= len(joints) or joints[joint]["index"] != joint):
        return None
    if not all(-4000 <= value <= 4000 for value in point):
        raise ValueError("target anchor point outside portable range")
    row = f"target-anchor={index}|{joint}|" + "|".join(f"{value:.9g}" for value in point)
    receipt = dict(descriptor=index, joint=joint, shape=shape, flags=flags, local=point,
                   collision_sha256=sha256(hit).hexdigest(), native_owner_selection=True)
    if sphere_radius:
        # Capsule BattleUnit::aimable and GG4E08 8003A4B8/8003A5E4:
        # +88 is the sphere core, independently of broad-phase padding.
        if shape != 0:
            raise ValueError("target clearance requires a sphere")
        radius, = struct.unpack_from(">f", hit, 32+80*index+0x18)
        if not .01 <= radius <= 1000:
            raise ValueError("target sphere radius outside portable range")
        row += f"|{radius:.9g}"
        receipt["sphere_radius"] = radius
    return (row+"\n").encode("ascii"), receipt


def badge_bank(image, archive):
    """Bake the fixed battle names into a copy of the original CI4 atlas."""
    def member(spec):
        index, name, digest = spec
        data = archive.payload(index, 1 << 16)
        if archive.names[index] != name or sha256(data).hexdigest() != digest:
            raise ValueError("unexpected target name source")
        return data

    model = bytearray(member(NAME_MODEL))
    font = member(NAME_FONT)
    table = struct.unpack(">5I", image.read(0x802CFDA0, 20))
    count, = struct.unpack_from(">I", font, 2052)
    glyphs = [font[2056+2*i:2058+2*i] for i in range(count)]
    src = 2048*(1+struct.unpack_from(">I", font, 4)[0])+128
    dst = 32+struct.unpack_from(">I", model, 0x3E0)[0]
    # 80029FD4 normally populates one of the four equal strips per seat.
    # Cache one copy per distinct label used by the native two-local layout.
    # 80098084 copies three tile rows per character, keeping the model TLUT.
    for row, label in enumerate((0, 1, 4)):
        raw = image.read(table[label], 8 if label == 4 else 20)
        model[dst+3456*row:dst+3456*(row+1)] = bytes(3456)
        for col in range(len(raw)//2):
            code = raw[2*col:2*col+2]
            if code == b"\0\0":
                break
            if code == image.read(0x80437DA8, 2):
                continue
            y, x = divmod(glyphs.index(code), 10)
            for tile in range(3):
                at = src+2880*y+96*x+960*tile
                to = dst+3456*row+96*col+1152*tile
                model[to:to+96] = font[at:at+96]
    # 80080E1C/40: split and single offsets; 800811D0: uniform XY scale.
    return (struct.pack(">4s4H", b"GFNB", 1, 0, 1, 2)+image.read(0x80437A68, 16)
            +image.read(0x80437A90, 4)+model)


def incoming_profile(image, *, split=False):
    """Single or top/bottom cockpit, projectile warning layers only."""
    if split:
        setup = (
            (0x800A98A4, 0xA2C, "5597a184f13bc916a4ac9ac37d65e0acd59575acd3ba4ef0e8591ff3f370523a"),
            (0x800AB6A0, 0x20, "74fa7e65d0426bf980eddf8961214b2de71fed35b6bd4c8e6e4ee9a50612629e"),
            (0x800ACC1C, 0x3E0, "107d4a4b032c025b40904189a243396508b52a2c24555b491e0702bf338bdbde"),
            (0x800A97B4, 0x68, "a769a05fe8c267de1ae10b1986064e1db392d6c214bcbf904932b2f26dd2a136"),
            (0x802F96BC, 192, "56859eb9ee7275a5d875d8c0cc4385f497357b420800cff565401dd24a736deb"),
        )
        # 800A98A4 case 8 takes the physical owner from +C0[+173].
        # 800ACC1C indexes two consecutive 0x60-byte placement rows.
        if image.read(0x802F9F90+8*4, 4) != struct.pack(">I", 0x800A9DDC):
            raise ValueError("split incoming HUD dispatch changed")
        table, names, points, scales, angles = 0x802F95DC, 0x802F92E8, 0x802F96BC, 0x802F977C, 0x802F97AC
        zero, one, depth_at, radians, step_at = 0x8043815C, 0x80438178, 0x80438180, 0x804381F8, 0x800A9E46
    else:
        setup = (
            (0x80015BF0, 0xB8, "a5d74c9e44892cc29516d70b160a0a203bf43df23d9be43bb968865da9eef288"),
            (0x80015EF0, 0x3C0, "df92ace69e9f572a1c2d1939fa18ef8e00abe2d7f25fb211bba2a64df3c67510"),
            (0x80011CE0, 0x68, "f257db63cb2a003d1a1943c0c43360a12eacad33df6b9642cf6273f09d8cceb8"),
            (0x802C4428, 96, "de0546f0e221d107110229f0c917529dc13f4ca37a5c9d9396ab239b6630936d"),
        )
        table, names, points, scales, angles = 0x802C43A8, 0x802C3990, 0x802C4428, 0x802C44B8, 0x802C44E8
        zero, one, depth_at, radians, step_at = 0x80436BC4, 0x80436BCC, 0x80436CC0, 0x80436C30, 0x80015C32
    for at, size, digest in (*setup,
        (0x80015CC8, 0x228, "5c02d08abddc8cf6c39a53c1dfded045bf55e3ffc4016927a8d777d38b5b8e0a"),
        (0x80010514, 0xA0, "0064cd5dc8e78221bbe059631e699e5d62ce30994743b870fbf0f4ade60803da"),
        (0x8008CEC8, 0x58, "8716dea8c8a61f8069308bc5e0cdf4cdb99dac91deb063db1eecf4354f017d4b"),
        (0x8008C9D4, 0x190, "c394662a41cb91aa751f0f71692819cc43262bf5440e6722a376b9f19c826b06"),
        (0x80009C4C, 0x70, "e73c69923118242d90b3367f3c7ade6c211722a6e672c0b595c54c1068caf12b"),
        (0x80005668, 0xDC, "4fbe69002bb020e6d270108d371d2119870aa6f05a653052257eb2a6ded705a9"),
        (0x800058D0, 0xB4, "6a806f5497cdc22eebee4d6a9b4da5534220e890d8afdc52e0bdfed168927f09"),
        (0x80009CBC, 0xF0, "0df177eb17ea1a4ef921f3ab5f472149c51b3f1bdc2e75defdf3d75463c90eb1"),
        (0x80009974, 0xA0, "3d3ca340bb60b32c25936a197515e03fbe27bd5663cebab3f2d73b25367d3e1a"),
        (0x80008B90, 0xB0, "0356d7c6e7448fbfd21ef584534f488631794505f2e418733f70b1151295e8c1"),
        (0x80007E74, 0xC4, "db5a8f1e3b7addd72554e747cb3d91bb75f48669ad6d1087c02738503c70cc28"),
        (0x80007DB0, 0xC4, "737cdab1b7e631e5ac9c3b13d97047dc00bcad9b36c5d12bf30b29026b6807e4"),
        (0x80047AA4, 0x194, "d1034c09b0f68dabce25aa8dc2fd55eb99b31ee2e017cf379fad8fa7c23eb779"),
        (0x802C3938, 40, "7464e12255e4f6c2c50b0cd2d2545500fe0a00ac82237ee4343c83dcb572ba11"),
        (table, 32, "011a48c64ea60f625337c3cb30bc559a418853e73931e34185c38188bcbaf678"),
        (scales, 32, "fa5b3b68745e50075e5f9a6b577398f893884a3ad5cb02b521e658e15888f925"),
        (angles, 32, "afd9b80b8ed41660c45ec48fd565a36159151990cf55d1b34e9a0d255bcba276"),
    ):
        if sha256(image.read(at, size)).hexdigest() != digest:
            raise ValueError(f"incoming HUD source mismatch at {at:08X}")
    if (image.read(zero, 4) != bytes(4) or image.read(one, 4) != struct.pack(">f", 1) or
            image.read(radians, 4) != bytes.fromhex("38c90fdb") or image.read(depth_at, 4) != struct.pack(">f", -649.5) or
            image.read(0x80436CC8, 16) != bytes.fromhex("3ff0ccccc00000003fa999999999999a")):
        raise ValueError("incoming HUD pulse or plane changed")
    # 8008CEC8 calls 8008C9D4(3, 0) for both cockpit passes. Both
    # video tables use the same lens and the camera looks down -Z.
    lens = image.read(0x802C3180+3*16, 16)
    if (image.read(0x804335A0, 8) != struct.pack(">2I", 0x802C3180, 0x802C3230) or
            lens != struct.pack(">4f", 30, 4/3, 10, 40000) or image.read(0x802C3230+3*16, 16) != lens or
            image.read(0x802C32E0, 24) != struct.pack(">6f", 0, 0, 640, 448, 0, 1) or
            image.read(0x802B0C84, 36) != struct.pack(">9f", 0, 0, 0, 0, 0, -10, 0, 1, 0)):
        raise ValueError("incoming HUD projection changed")
    plane, = struct.unpack(">f", image.read(depth_at, 4))
    base, amplitude = struct.unpack(">dd", image.read(0x80436CC8, 16))
    hold, = struct.unpack(">H", image.read(0x80015DCA, 2))
    step, = struct.unpack(">H", image.read(step_at, 2))
    data = struct.pack(">4s6Hfd", b"GFIW", 2, int(split), hold, step, 1, 0, base, amplitude) + lens
    records = struct.unpack(">16H", image.read(table, 32))
    for viewer in range(2 if split else 1):
        for i in range(8):
            record = records[4*(i//2)+2+i%2]
            name, = struct.unpack(">I", image.read(names+4*record, 4))
            if image.read(name+13, 1) != b"B":
                raise ValueError("incoming HUD needs cockpit light group B")
            x, y, z = struct.unpack(">3f", image.read(points+96*viewer+12*i, 12))
            ry, = struct.unpack(">h", image.read(angles+2*i, 2))
            rz, = struct.unpack(">h", image.read(angles+16+2*i, 2))
            depth, = struct.unpack(">f", image.read(scales+4*i, 4))
            data += struct.pack(">Hhhh3f", record, ry, rz, int(depth), x, y, plane+z)
    return data


def extract(image, archive):
    qualify(image)
    gear, distant, spikes = struct.unpack(">3H", image.read(0x802D7188, 6))
    # 80080FF8 / 80081030 select slots 6 and 7 for a teammate's
    # target. Both layouts use the same indices in their own bank.
    filled, outline = struct.unpack(">2H", image.read(0x802D7188+2*6, 4))
    if (filled, outline) != (53, 54):
        raise ValueError("team target HUD record assignment mismatch")
    word = lambda at: int.from_bytes(image.read(at+2, 2), "big")
    result = {"battle-hud/badges.gfh": badge_bank(image, archive),
              "battle-hud/incoming.gfh": incoming_profile(image),
              "battle-hud/incoming-split.gfh": incoming_profile(image, split=True),
              "battle-hud/arrows.gfh": struct.pack(">4s3H", b"GFTA", 1, filled, outline)}
    for split, (name, index, member, digest) in enumerate(BANKS):
        data = archive.payload(index, 1 << 20)
        if archive.names[index] != member or sha256(data).hexdigest() != digest:
            raise ValueError(f"{name} cockpit archive mismatch")
        # Fixed-size portable header, followed by one shared HSD archive.
        offset, = struct.unpack(">f", image.read(0x80437A60 if split else 0x80437A64, 4))
        if (gear, distant, spikes, word(0x80080970), word(0x800808F4)) != (48, 49, 50, 50, 81):
            raise ValueError("target HUD record assignment mismatch")
        header = struct.pack(">4s8Hf", b"GFTH", 1, split, gear, distant, spikes, word(0x800808F4),
                             word(0x800809B0), word(0x800809D4), offset)
        result[f"battle-hud/{name}.gfh"] = header + data
    return result
