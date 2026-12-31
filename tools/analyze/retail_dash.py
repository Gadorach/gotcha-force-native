"""Sample the three verified translation tracks of a local dash clip."""
import math
import struct


def root_speeds(motion, at, end):
    from tools.analyze.hsd_anim import FObj, Reader, fobjdesc_chain, load_container

    if not (0 <= at <= len(motion)-4 and 1 <= end <= 60):
        raise ValueError("dash clip offset or duration")
    size, = struct.unpack_from(">I", motion, at)
    if not 32 <= size <= len(motion)-at:
        raise ValueError("dash clip extent")
    container = load_container(motion[at:at+size], "ground dash")
    reader = Reader(container)
    root = container["tables"]["publics"][0]["offset"]
    obj = reader.fields[root + 8]
    tracks = fobjdesc_chain(reader, reader.fields[obj + 8], cap=4)
    if (reader.f32(obj + 4) != end or reader.u32(obj) != 0 or not tracks
            or [track["type"] for track in tracks] != [5, 6, 7]
            or any(track["startframe"] or track["offs"] + 0x10 not in reader.fields for track in tracks)):
        raise ValueError("dash root tracks changed")
    samplers = [FObj(reader, track) for track in tracks]
    for sampler in samplers:
        sampler.float_time = True
    previous, speeds = None, []
    for frame in range(end + 1):
        for sampler in samplers:
            sampler.step(int(frame != 0))
        position = tuple(struct.unpack(">f", struct.pack(">f", sampler.value))[0] for sampler in samplers)
        if frame:
            speeds.append(math.dist(previous, position))
        previous = position
    return speeds
