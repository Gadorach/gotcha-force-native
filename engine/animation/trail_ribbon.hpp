#pragma once
// Portable trail history and ribbon construction.
//
// The original trail record stores a lifetime in ticks and two endpoints. A
// trail keeps lifetime+2 places (the oldest place stands for everything before
// it, and one extra place shows where each one comes from). The visible ribbon
// is a natural cubic through those places, sampled into at most 32 parts. The
// same types serve retail records and authored/custom trails; they never touch a
// guest pointer or rely on a retail Borg ID.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <deque>
#include <vector>

#include "engine/graphics/affine.hpp"
#include "engine/graphics/transform.hpp"

namespace gf {

struct TrailVec3 {
    f32 x = 0.0f, y = 0.0f, z = 0.0f;
    constexpr TrailVec3() = default;
    constexpr TrailVec3(f32 x_value, f32 y_value, f32 z_value) : x(x_value), y(y_value), z(z_value) {}
    constexpr explicit TrailVec3(const f32 value[3]) : x(value[0]), y(value[1]), z(value[2]) {}
    constexpr f32 operator[](unsigned i) const { return i == 0 ? x : (i == 1 ? y : z); }
    constexpr f32& operator[](unsigned i) { return i == 0 ? x : (i == 1 ? y : z); }
    constexpr TrailVec3 operator+(const TrailVec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
    constexpr TrailVec3 operator-(const TrailVec3& o) const { return {x - o.x, y - o.y, z - o.z}; }
    constexpr TrailVec3 operator*(f32 s) const { return {x * s, y * s, z * s}; }
    constexpr TrailVec3 operator/(f32 s) const { return {x / s, y / s, z / s}; }
    constexpr TrailVec3& operator+=(const TrailVec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
    constexpr TrailVec3& operator-=(const TrailVec3& o) { x -= o.x; y -= o.y; z -= o.z; return *this; }
    constexpr TrailVec3& operator*=(f32 s) { x *= s; y *= s; z *= s; return *this; }
    constexpr bool operator==(const TrailVec3&) const = default;
};

inline constexpr f32 trail_dot(const TrailVec3& a, const TrailVec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
inline constexpr TrailVec3 trail_cross(const TrailVec3& a, const TrailVec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline f32 trail_length(const TrailVec3& v) { return std::sqrt(trail_dot(v, v)); }
inline bool trail_unit(const TrailVec3& v, TrailVec3* out) {
    const f32 length = trail_length(v);
    if (!out || !std::isfinite(length) || length <= 1.0e-12f) return false;
    *out = v / length;
    return true;
}
inline constexpr TrailVec3 trail_lerp(const TrailVec3& from, const TrailVec3& to, f32 share) {
    return from + (to - from) * share;
}
inline TrailVec3 trail_transform_point(const Mat4& matrix, const TrailVec3& point) {
    const f32 in[3] = {point.x, point.y, point.z};
    f32 out[3];
    mat4_transform_point(matrix, in, out);
    return {out[0], out[1], out[2]};
}

// A trail's two ends and how long a place survives.
struct TrailShape {
    std::array<TrailVec3, 2> ends{};
    std::size_t length = 0; // ticks
    bool follows_base = false; // follows the unit, so only the weapon leaves a trail
    bool lies_across = false;  // ends lie across the way of the carrier
};

struct TrailCarrier {
    Mat4 placement{};
    Mat4 base{};
    TrailVec3 movement{};

    // A carrier that turns its side to the way it moves, whatever its facing.
    bool across(TrailVec3* side, TrailVec3* up, TrailVec3* forward, f32* scale) const {
        TrailVec3 way;
        const f32 travel = trail_length(movement);
        if (travel > 0.001f) {
            if (!trail_unit(movement, &way)) return false;
        } else {
            way = {0.0f, 0.0f, 1.0f};
        }
        const TrailVec3 height{placement.at(0, 1), placement.at(1, 1), placement.at(2, 1)};
        TrailVec3 height_unit;
        if (!trail_unit(height, &height_unit)) return false;
        TrailVec3 raw_side = trail_cross(height_unit, way);
        if (!trail_unit(raw_side, &raw_side)) return false;
        *side = raw_side;
        *forward = way;
        *up = trail_cross(way, raw_side);
        const TrailVec3 col0{placement.at(0, 0), placement.at(1, 0), placement.at(2, 0)};
        const TrailVec3 col1{placement.at(0, 1), placement.at(1, 1), placement.at(2, 1)};
        const TrailVec3 col2{placement.at(0, 2), placement.at(1, 2), placement.at(2, 2)};
        scale[0] = trail_length(col0);
        scale[1] = trail_length(col1);
        scale[2] = trail_length(col2);
        return std::isfinite(scale[0]) && std::isfinite(scale[1]) && std::isfinite(scale[2]);
    }

    bool ends(const TrailShape& shape, std::array<TrailVec3, 2>* out) const {
        if (!out) return false;
        Mat4 placement_for_ends = placement;
        if (shape.lies_across) {
            TrailVec3 side, up, forward;
            f32 scale[3];
            if (!across(&side, &up, &forward, scale)) return false;
            placement_for_ends = {};
            placement_for_ends.at(0, 0) = side.x * scale[0];
            placement_for_ends.at(1, 0) = side.y * scale[0];
            placement_for_ends.at(2, 0) = side.z * scale[0];
            placement_for_ends.at(0, 1) = up.x * scale[1];
            placement_for_ends.at(1, 1) = up.y * scale[1];
            placement_for_ends.at(2, 1) = up.z * scale[1];
            placement_for_ends.at(0, 2) = forward.x * scale[2];
            placement_for_ends.at(1, 2) = forward.y * scale[2];
            placement_for_ends.at(2, 2) = forward.z * scale[2];
            placement_for_ends.at(0, 3) = placement.at(0, 3);
            placement_for_ends.at(1, 3) = placement.at(1, 3);
            placement_for_ends.at(2, 3) = placement.at(2, 3);
        }
        if (shape.follows_base) {
            Mat4 inverse;
            if (!mat4_inverse_affine(base, &inverse)) return false;
            placement_for_ends = mat4_multiply(inverse, placement_for_ends);
        }
        for (unsigned i = 0; i < 2; ++i) {
            (*out)[i] = trail_transform_point(placement_for_ends, shape.ends[i]);
            for (unsigned k = 0; k < 3; ++k)
                if (!std::isfinite((*out)[i][k]) || std::abs((*out)[i][k]) > 1.0e7f) return false;
        }
        return true;
    }
};

class TrailPlaces {
public:
    void reset() { places_.clear(); ticks_ = 0; }
    bool advance(const TrailShape& shape, const TrailCarrier& carrier) {
        if (shape.length > 600) return false;
        std::array<TrailVec3, 2> place;
        if (!carrier.ends(shape, &place)) return false;
        places_.push_front(place);
        // The oldest place stands for everything before it, plus one extra place
        // that shows where every place comes from.
        while (places_.size() > shape.length + 2) places_.pop_back();
        if (places_.size() < shape.length + 2) places_.resize(shape.length + 2, place);
        if (ticks_ < 0xffffffffu) ++ticks_;
        return true;
    }
    // Places between the last two ticks, from the newest one on. Empty until the
    // trail has actually moved from one place to another.
    std::vector<std::array<TrailVec3, 2>> between(f32 share) const {
        std::vector<std::array<TrailVec3, 2>> rows;
        if (ticks_ < 2 || places_.size() < 2 || !std::isfinite(share)) return rows;
        rows.reserve(places_.size() - 1);
        for (std::size_t i = 0; i + 1 < places_.size(); ++i) {
            const auto& to = places_[i];
            const auto& from = places_[i + 1];
            rows.push_back({trail_lerp(from[0], to[0], share), trail_lerp(from[1], to[1], share)});
        }
        return rows;
    }
    std::size_t size() const { return places_.size(); }
    u32 ticks() const { return ticks_; }
    bool empty() const { return places_.empty(); }

private:
    std::deque<std::array<TrailVec3, 2>> places_;
    u32 ticks_ = 0;
};

// The natural cubic that passes through a sequence of places. It matches the
// original ribbon's smooth curve (not a Catmull-Rom approximation).
struct TrailNaturalCurve {
    static bool through(const std::vector<TrailVec3>& places, TrailNaturalCurve* out) {
        if (!out) return false;
        out->places_ = places;
        out->slopes_.assign(places.size(), {});
        const std::size_t last = places.empty() ? 0 : places.size() - 1;
        std::vector<f32> shares;
        shares.reserve(places.size());
        for (std::size_t index = 0; index < places.size(); ++index) {
            const TrailVec3 before = index ? places[index - 1] : places[index];
            const TrailVec3 after = index < last ? places[index + 1] : places[index];
            const f32 own = (index == 0 || index == last) ? 2.0f : 4.0f;
            const f32 share = 1.0f / (own - (shares.empty() ? 0.0f : shares.back()));
            const TrailVec3 left = index ? out->slopes_[index - 1] : TrailVec3{};
            shares.push_back(share);
            out->slopes_[index] = ((after - before) * 3.0f - left) * share;
        }
        for (std::size_t index = last; index-- > 0;) {
            out->slopes_[index] -= out->slopes_[index + 1] * shares[index];
        }
        for (const auto& place : places)
            for (unsigned k = 0; k < 3; ++k)
                if (!std::isfinite(place[k])) return false;
        for (const auto& slope : out->slopes_)
            for (unsigned k = 0; k < 3; ++k)
                if (!std::isfinite(slope[k])) return false;
        return true;
    }

    bool at(std::size_t index, f32 share, TrailVec3* out) const {
        if (!out || index + 1 >= places_.size() || !std::isfinite(share)) return false;
        const auto& from = places_[index];
        const auto& to = places_[index + 1];
        const auto& leaving = slopes_[index];
        const auto& arriving = slopes_[index + 1];
        const TrailVec3 way = to - from;
        const TrailVec3 square = way * 3.0f - leaving * 2.0f - arriving;
        const TrailVec3 cube = leaving + arriving - way * 2.0f;
        *out = from + (leaving + (square + cube * share) * share) * share;
        for (unsigned k = 0; k < 3; ++k)
            if (!std::isfinite((*out)[k])) return false;
        return true;
    }

private:
    std::vector<TrailVec3> places_, slopes_;
};

inline constexpr unsigned kTrailRibbonParts = 32;

// Rows of the two ribbon edges in the world, from the newest place on. A row
// pair is transformed by base, which is the identity for trails that stay put.
inline bool trail_ribbon_rows(const std::vector<std::array<TrailVec3, 2>>& places,
                              const Mat4& base,
                              std::vector<std::array<TrailVec3, 2>>* out,
                              unsigned parts = kTrailRibbonParts) {
    if (!out) return false;
    out->clear();
    if (places.size() < 2) return true;
    if (!parts || parts > kTrailRibbonParts) return false;
    std::vector<TrailVec3> edges[2];
    for (unsigned edge = 0; edge < 2; ++edge) {
        edges[edge].reserve(places.size());
        for (const auto& place : places) edges[edge].push_back(place[edge]);
    }
    TrailNaturalCurve curves[2];
    if (!TrailNaturalCurve::through(edges[0], &curves[0]) ||
        !TrailNaturalCurve::through(edges[1], &curves[1])) return false;
    const std::size_t place_parts = places.size() - 1;
    const unsigned steps = std::max(1u, parts / unsigned(place_parts));
    out->reserve(parts);
    for (unsigned part = 0; part < parts; ++part) {
        for (unsigned step = 0; step < steps; ++step) {
            const f32 share = f32(step) / f32(steps);
            std::array<TrailVec3, 2> row;
            if (!curves[0].at(part, share, &row[0]) || !curves[1].at(part, share, &row[1])) continue;
            for (auto& point : row) {
                point = trail_transform_point(base, point);
                for (unsigned k = 0; k < 3; ++k)
                    if (!std::isfinite(point[k]) || std::abs(point[k]) > 1.0e7f) return false;
            }
            out->push_back(row);
        }
    }
    return true;
}

} // namespace gf
