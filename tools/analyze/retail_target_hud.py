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
