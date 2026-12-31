#pragma once
// Decoder for the original game's 0x2c-byte weapon-trail record and the
// picture-place tables that turn a trail into a ribbon. The decoder is plain
// portable data: authored profiles can carry the same fields without knowing a
// guest address, and the runtime never reads the executable or disc.
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "engine/core/types.hpp"

namespace gf {

enum class SourceTrailBlend : u8 {
    Unknown = 0,
    Alpha = 1,
    Additive = 2,
    Subtract = 4,
};

struct SourceTrailRecord {
    std::array<std::array<f32, 3>, 2> ends{};
    u32 joint = 0;
    std::array<u8, 4> colour{};
    f32 opacity = 0.0f;
    u16 length = 0;
    std::optional<u16> picture; // zero-based picture index, absent when the record has none
    bool lies_across = false;
    bool follows_unit = false;
    SourceTrailBlend blend = SourceTrailBlend::Unknown;
    u8 blend_code = 0;
    bool declared = false;
};

inline constexpr std::size_t kSourceTrailRecordBytes = 0x2c;
inline constexpr std::size_t kSourceTrailPictureRows = 33;

// A source record is a fixed-size fixed-point/float structure. Every field that
// the renderer consumes is validated here; raw source bytes stay with the
// extraction tooling, not with the portable runtime.
inline bool source_trail_record_decode(ByteView bytes, SourceTrailRecord* out, std::string* error) {
    if (out) *out = {};
    auto fail = [&](const char* why) {
        if (error) *error = std::string("source trail record: ") + why;
        return false;
    };
    if (!out || !bytes.contains(0, kSourceTrailRecordBytes)) return fail("exact 0x2c source record required");
    SourceTrailRecord next;
    for (unsigned end = 0; end < 2; ++end) {
        for (unsigned axis = 0; axis < 3; ++axis) {
            next.ends[end][axis] = bytes.bef32(end * 12 + axis * 4);
            if (!std::isfinite(next.ends[end][axis]) || std::abs(next.ends[end][axis]) > 1.0e5f)
                return fail("endpoint numeric domain");
        }
    }
    next.joint = bytes.be32(0x18);
    if (next.joint > 255) return fail("joint index domain");
    const u32 colour = bytes.be32(0x1c);
    next.colour = {u8(colour >> 24), u8(colour >> 16), u8(colour >> 8), u8(colour)};
    next.opacity = bytes.bef32(0x20);
    if (!std::isfinite(next.opacity) || next.opacity < 0.0f || next.opacity > 1.0f)
        return fail("opacity domain");
    next.length = bytes.be16(0x24);
    if (next.length > 600) return fail("trail lifetime budget");
    const u16 picture = bytes.be16(0x26);
    if (picture) next.picture = u16(picture - 1);
    next.lies_across = bytes.data[0x28] != 0;
    next.follows_unit = bytes.data[0x29] != 0;
    next.blend_code = bytes.data[0x2a];
    switch (next.blend_code) {
    case u8(SourceTrailBlend::Alpha): next.blend = SourceTrailBlend::Alpha; break;
    case u8(SourceTrailBlend::Additive): next.blend = SourceTrailBlend::Additive; break;
    case u8(SourceTrailBlend::Subtract): next.blend = SourceTrailBlend::Subtract; break;
    default: return fail("unknown blend code");
    }
    next.declared = true;
    *out = next;
    if (error) error->clear();
    return true;
}

// One row of a trail picture in source pixels: the two ends of the trail from
// the newest place on. The original tables store the second end first.
struct SourceTrailPictureRow {
    std::array<f32, 2> first{};
    std::array<f32, 2> second{};
};

struct SourceTrailPicture {
    u16 index = 0;
    std::vector<SourceTrailPictureRow> rows;
    bool declared = false;
};

inline bool source_trail_picture_decode(u16 picture_index, ByteView table, SourceTrailPicture* out,
                                        std::string* error) {
    if (out) *out = {};
    auto fail = [&](const char* why) {
        if (error) *error = std::string("source trail picture: ") + why;
        return false;
    };
    if (!out || !table.contains(0, kSourceTrailPictureRows * 8)) return fail("33-row table required");
    SourceTrailPicture next;
    next.index = picture_index;
    next.rows.reserve(kSourceTrailPictureRows);
    for (unsigned row = 0; row < kSourceTrailPictureRows; ++row) {
        // The source table stores [second.x, second.y, first.x, first.y] as i16.
        const std::size_t at = row * 8;
        const f32 sx = f32(std::bit_cast<s16>(table.be16(at)));
        const f32 sy = f32(std::bit_cast<s16>(table.be16(at + 2)));
        const f32 fx = f32(std::bit_cast<s16>(table.be16(at + 4)));
        const f32 fy = f32(std::bit_cast<s16>(table.be16(at + 6)));
        for (f32 v : {sx, sy, fx, fy})
            if (!std::isfinite(v) || std::abs(v) > 4096.0f) return fail("picture coordinate domain");
        next.rows.push_back({{fx, fy}, {sx, sy}});
    }
    next.declared = true;
    *out = next;
    if (error) error->clear();
    return true;
}

} // namespace gf
