"""Package verified GG4E08 effect pictures with the Borg that references them."""
from hashlib import sha256
import struct

from tools.analyze.retail_dragon_art import EFFECT_BLOCKS
from tools.extract.battle_initial_target import SOURCE_SHA256


PICTURES = (
    (0x802C9A60, "0070d7867ca3090a458b86d19fc416ed88fe2a446df2a56cb009a05f50fc96fb"),
    (0x802C9C48, "0a84a3332fa17833f0e3daa7ea543533a2260c45d1571e6e35f5f5afe959292a"),
)


def bind(dol, atlas, gameplay, files):
    """Bind the 1-based picture prefix needed by extended slash-arc rows."""
    size, digest, _ = EFFECT_BLOCKS[0]
    if (dol.sha256 != SOURCE_SHA256 or not atlas or len(atlas) != size or
            sha256(atlas).hexdigest() != digest):
        raise ValueError("trail source or common effect atlas changed")
    rows = gameplay.splitlines()
    keys = set()
    for row in rows:
        if row.startswith(b"slash-arc="):
            fields = row.split(b"|")
            if len(fields) != 19 or not fields[15].isdigit():
                raise ValueError("expected extended trail row")
            keys.add(int(fields[15]))
    if not keys or not 1 <= max(keys) <= len(PICTURES):
        raise ValueError("unverified trail picture")
    image, tables = "visual/trails.tpl", "visual/trails.uv"
    if image in files or tables in files or any(row.startswith(b"trail-atlas=") for row in rows):
        raise ValueError("duplicate trail assets")
    pictures = []
    for key, (address, expected) in enumerate(PICTURES[:max(keys)], 1):
        if dol.read(0x802CA018 + 4*key, 4) != struct.pack(">I", address):
            raise ValueError("trail picture pointer changed")
        raw = dol.read(address, 33*8)
        if sha256(raw).hexdigest() != expected:
            raise ValueError("trail picture coordinates changed")
        pictures.append(raw)
    files[image] = atlas
    files[tables] = b"".join(pictures)
    return gameplay.rstrip(b"\n") + f"\ntrail-atlas={image}|{tables}\n".encode("ascii")
