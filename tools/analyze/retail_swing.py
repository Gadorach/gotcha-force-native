"""Lower one explicitly selected local contact group into portable swing volumes."""
import math
import struct


def _group(block, group):
    if len(block) != 7840 or not 0 <= group < 32:
        raise ValueError("local swing bank or group")
    for index in block[0xa20+4*group:0xa24+4*group]:
        if index & 0x80:
            break
        if index >= 64:
            raise ValueError("local swing descriptor index")
        at = 0xaa0 + 80*index
        yield at, struct.unpack_from(">BBHHhhH", block, at)


def _geometry(block, at, kind, *, push=False):
    centre = struct.unpack_from(">3f", block, at+12)
    if kind == 2:
        half = struct.unpack_from(">3f", block, at+24)
        a = tuple(c-h for c, h in zip(centre, half))
        b = tuple(c+h for c, h in zip(centre, half))
        if a == b:
            raise ValueError("degenerate swing capsule")
    elif kind == 0:
        a, b = centre, () if push else (0, 0, 0)
    else:
        raise ValueError("unsupported contact geometry")
    radius, = struct.unpack_from(">f", block, at+(36 if kind else 24))
    if not .01 <= radius <= 1000 or any(not math.isfinite(v) or abs(v) > 500 for v in (*a, *b)):
        raise ValueError("swing coordinates or radius")
    if push and radius <= .1:
        raise ValueError("inactive push volume")
    return "|".join(f"{v:.9g}" for v in (*a, *b, radius))


def flight_rows(block, group, projectile, reaction):
    """Only root-bound capsules active for the complete projectile lifetime."""
    rows = []
    for at, descriptor in _group(block, group):
        if descriptor != (2, 0, 1, reaction, 0, -1, 0):
            raise ValueError("unsupported flight descriptor")
        rows.append(f"flight-capsule={projectile}|{_geometry(block, at, 2)}")
    if not rows:
        raise ValueError("empty flight group")
    return rows


def _body_parts(block):
    """ColliderFile::body_colliders, excluding the attack descriptor bank."""
    if len(block) != 7840:
        raise ValueError("invalid body volume bank")
    for index in block[:32]:
        if index == 0xff:
            break
        if index >= 32:
            raise ValueError("invalid body volume index")
        at = 32 + 80*index
        yield at, struct.unpack_from(">BBHHhhH", block, at)


def stage_body_rows(block, limit, height):
    """Capsule ColliderFile::foot_sphere and wall_volumes, axial foot subset."""
    if not 1 <= limit <= 100000 or not .01 <= height <= 1000:
        raise ValueError("invalid stage body limit or query height")
    sole, rows = None, []
    for at, (kind, joint, flags, _, start, end, aux) in _body_parts(block):
        if not flags & 0x18:
            continue
        if (kind or flags not in (8, 16) or (joint >= 32 and joint != 0x80) or (start, end, aux) != (0, -1, 0)):
            raise ValueError("unsupported stage body binding")
        x, y, z, radius = struct.unpack_from(">4f", block, at+12)
        if (not .01 <= radius < 250 or any(not abs(v) <= 500 for v in (x, y, z)) or
                (joint == 0x80 and (x or z))):
            raise ValueError("invalid stage sphere")
        if flags == 16:
            if joint != 0x80 or sole is not None or not -500 <= y-radius <= 500:
                raise ValueError("unsupported foot binding")
            sole = y-radius
        else:
            bone = "root" if joint == 0x80 else str(joint)
            rows.append(f"wall-sphere={bone}|{x:.9g}|{y:.9g}|{z:.9g}|{radius:.9g}")
    if sole is None or not 1 <= len(rows) <= 4:
        raise ValueError("incomplete stage body")
    return [f"stage-body={sole:.9g}|{limit:.9g}|{height:.9g}", *rows]


def push_rows(block, weight):
    """Capsule bd0c600 ColliderFile::push_volumes / ColliderRecord::volume.

    Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
    Only ordinary, permanently registered joint spheres and capsules.
    """
    if not 0 <= weight <= 1e7:
        raise ValueError("invalid push volume bank or weight")
    rows = [f"push-weight={weight:.9g}"]
    for at, (kind, joint, flags, _, start, end, aux) in _body_parts(block):
        if not flags & 4:
            continue
        if (flags & ~0x606 or joint >= 32 or kind not in (0, 2) or (start, end, aux) != (0, -1, 0)
                or len(rows) > 12):
            raise ValueError("unsupported push volume")
        rows.append(f"push-{'capsule' if kind else 'sphere'}={joint}|{_geometry(block, at, kind, push=True)}")
    if len(rows) == 1:
        raise ValueError("empty push group")
    return rows


def sequence_hits(block, group, reaction, row):
    """Import hits that leave with their sequence, without inventing its end.

    Capsule bd0c600, collider_record.rs::span and strike_table.rs.
    Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
    """
    if len(row) != 24:
        raise ValueError("strike row extent")
    repeat = struct.unpack_from(">b", row, 0x16)[0]
    hits = []
    for at, (kind, bone, flags, parameter, start, end, aux) in _group(block, group):
        if flags != 1 or parameter != reaction or aux or bone >= 32 or kind not in (0, 2) or end >= -1:
            raise ValueError("unsupported sequence swing")
        hits.append({"kind": "capsule" if kind == 2 else "sphere", "joint": bone,
                     "geometry": _geometry(block, at, kind), "starts_at": max(0, start),
                     "ends_at": None, "leaves_with_sequence": True,
                     "repeat_ticks": repeat if repeat > 0 else None})
    if not hits:
        raise ValueError("empty sequence swing")
    return hits


def swing_rows(block, group, move, windows, *, placed=None, held_blend=0):
    """windows maps reaction index to the inclusive native marker interval.

    Only direct finite pose contacts and zero-delay, single-strike socket
    spheres are admitted. The source IDs remain local to this reader.
    """
    if type(held_blend) is not int or not 0 <= held_blend <= 255 or (placed is not None and held_blend):
        raise ValueError("invalid swing blend")
    if placed is not None:
        if len(placed) != 20:
            raise ValueError("placed swing record extent")
        joint, selected, ticks, strikes, x, y, z, sound, credit, stays = struct.unpack(">4b3fh2b", placed)
        if (not 0 <= joint < 32 or selected != group or ticks <= 0 or strikes != 1 or
                (x, y, z) != (0, 0, 0) or credit != 1 or stays or len(windows) != 1):
            raise ValueError("unsupported placed swing")
    result, ends = [], {}
    for at, descriptor in _group(block, group):
        kind, bone, flags, reaction, start, end, aux = descriptor
        if flags != 1 or aux or bone >= 32 or reaction not in windows or kind not in (0, 2):
            raise ValueError("unsupported swing descriptor")
        first, last = windows[reaction]
        if placed is not None:
            # 8016CA94 runs on entry and stops on a negative timer. Zero
            # is still active, so these ticks are additional visits.
            if (kind, bone, start, end) != (0, 0, 0, -1) or last-first != ticks:
                raise ValueError("placed swing span or binding")
            bone, end = joint, last
        elif held_blend:
            # Only positive, finite clip intervals can be shifted past
            # a held prefix. A stalled approach freezes the action clock.
            if start <= 0 or end < start:
                raise ValueError("invalid held swing span")
            start += held_blend
            end += held_blend
        if not 1 <= first <= end <= last < 600 or (placed is None and start != first):
            raise ValueError("swing span outside window")
        label = "capsule" if kind == 2 else "placed-sphere" if placed is not None else "sphere"
        values = _geometry(block, at, kind)
        result.append(f"swing-volume={move}|{first}|{end}|{label}|{bone}|{values}")
        ends[reaction] = max(ends.get(reaction, 0), end)
    if not windows or ends != {key: last for key, (_, last) in windows.items()}:
        raise ValueError("incomplete swing windows")
    return result
