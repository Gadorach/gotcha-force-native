"""Placed effect records used by the portable strike visuals.

Adapted from Capsule bd0c600, effect/effect_reader.rs::piece and ::track.
Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
"""
import math
import struct


def _track(image, address, axes, end):
    # A negative tick ends the source track. Bound both key count and
    # total time; these parameters are for static unit effects only.
    fmt = struct.Struct(">i" + "f"*axes)
    keys = []
    for i in range(17):
        tick, *values = fmt.unpack(image.read(address+i*fmt.size, fmt.size))
        if tick == -1:
            if keys and keys[0][0] == 0 and keys[-1][0] == end:
                return keys
            break
        if not 0 <= tick <= end or (keys and tick <= keys[-1][0]) or not all(map(math.isfinite, values)):
            break
        keys.append((tick, *values))
    raise ValueError("invalid placed effect keys")


def placed_ring(image, address):
    """GG4E08 mode 5: heading, joint up, no offset, random local roll."""
    row = struct.unpack(">4B3f2I6B3h", image.read(address, 36))
    record, joint, mask, end = row[:4]
    if (not 1 <= record <= 127 or joint >= 32 or mask != 0x44 or not 1 <= end <= 120 or
            any(row[4:7]) or not all(row[7:9]) or row[9:] != (3, 0, 1, 0, 5, 3, 0, 0, 0)):
        raise ValueError("unsupported placed ring")
    sizes = _track(image, row[7], 3, end)
    alphas = _track(image, row[8], 1, end)
    if any(not .001 <= x == y == z <= 8 for _, x, y, z in sizes) or any(not 0 <= a <= 1 for _, a in alphas):
        raise ValueError("unsupported ring scale or opacity")

    # The native layer samples both channels at the union of their knots.
    def sample(keys, tick):
        for a, b in zip(keys, keys[1:]):
            if tick == b[0]:
                return b[1]  # preserve the exact stored value, including very small alphas
            if tick < b[0]:
                return a[1] + (b[1]-a[1]) * (tick-a[0]) / (b[0]-a[0])
        raise ValueError("ring sample beyond track")

    times = sorted({k[0] for k in sizes+alphas})
    if len(times) > 16:
        raise ValueError("ring key budget")
    return record, joint, [(t, sample(sizes, t), sample(alphas, t)) for t in times]
