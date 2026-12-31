"""Lower one explicitly selected local contact group into portable swing volumes."""
import math
import struct


def swing_rows(block, group, move, windows, *, placed=None):
    """windows maps reaction index to the inclusive native marker interval.

    Only direct finite pose contacts and zero-delay, single-strike socket
    spheres are admitted. The source IDs remain local to this reader.
    """
    if len(block) != 7840 or not 0 <= group < 32:
        raise ValueError("local swing bank or group")
    if placed is not None:
        if len(placed) != 20:
            raise ValueError("placed swing record extent")
        joint, selected, ticks, strikes, x, y, z, sound, credit, stays = struct.unpack(">4b3fh2b", placed)
        if (not 0 <= joint < 32 or selected != group or ticks <= 0 or strikes != 1 or
                (x, y, z) != (0, 0, 0) or credit != 1 or stays or len(windows) != 1):
            raise ValueError("unsupported placed swing")
    result, ends = [], {}
    for index in block[0xa20+4*group:0xa24+4*group]:
        if index & 0x80:
            break
        if index >= 64:
            raise ValueError("local swing descriptor index")
        at = 0xaa0 + 80*index
        kind, bone, flags, reaction, start, end, aux = struct.unpack_from(">BBHHhhH", block, at)
        if flags != 1 or aux or bone >= 32 or reaction not in windows or kind not in (0, 2):
            raise ValueError("unsupported swing descriptor")
        first, last = windows[reaction]
        if placed is not None:
            if (kind, bone, start, end) != (0, 0, 0, -1) or last-first+1 != ticks:
                raise ValueError("placed swing span or binding")
            bone, end = joint, last
        if not 1 <= first <= end <= last < 600 or (placed is None and start != first):
            raise ValueError("swing span outside window")
        centre = struct.unpack_from(">3f", block, at+12)
        if kind == 2:
            half = struct.unpack_from(">3f", block, at+24)
            a = tuple(c-h for c, h in zip(centre, half))
            b = tuple(c+h for c, h in zip(centre, half))
            if a == b:
                raise ValueError("degenerate swing capsule")
            label = "capsule"
        else:
            a, b = centre, (0, 0, 0)
            label = "placed-sphere" if placed is not None else "sphere"
        radius, = struct.unpack_from(">f", block, at+(36 if kind else 24))
        if not .01 <= radius <= 1000 or any(not math.isfinite(v) or abs(v) > 500 for v in (*a, *b)):
            raise ValueError("swing coordinates or radius")
        values = "|".join(f"{v:.9g}" for v in (*a, *b, radius))
        result.append(f"swing-volume={move}|{first}|{end}|{label}|{bone}|{values}")
        ends[reaction] = max(ends.get(reaction, 0), end)
    if not windows or ends != {key: last for key, (_, last) in windows.items()}:
        raise ValueError("incomplete swing windows")
    return result
