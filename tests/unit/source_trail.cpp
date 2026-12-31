#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "engine/animation/trail_ribbon.hpp"
#include "engine/assets/source_trail.hpp"
#include "engine/assets/trail_atlas.hpp"

namespace {
unsigned checks = 0;
void check(bool ok, const char* why) {
    ++checks;
    if (!ok) { std::fprintf(stderr, "source trail: %s\n", why); std::abort(); }
}
bool near(gf::f32 a, gf::f32 b, gf::f32 tolerance = 1.0e-5f) { return std::fabs(a - b) <= tolerance; }
struct Writer {
    std::vector<gf::u8> bytes;
    void be16(gf::u16 v) { bytes.push_back(gf::u8(v >> 8)); bytes.push_back(gf::u8(v)); }
    void be32(gf::u32 v) { be16(gf::u16(v >> 16)); be16(gf::u16(v)); }
    void bef32(gf::f32 v) { gf::u32 bits = 0; std::memcpy(&bits, &v, 4); be32(bits); }
};
}

int main() {
    using namespace gf;
    // 0x2c record: two endpoints, joint, rgba, opacity, lifetime/picture, flags, blend.
    Writer record;
    for (f32 v : {22.6f, 0.0f, 264.2f, -6.3f, 0.0f, 24.232f}) record.bef32(v);
    record.be32(7); // joint
    record.bytes.insert(record.bytes.end(), {0xf0, 0xf0, 0xf0, 0xff});
    record.bef32(0.5f);
    record.be16(8);
    record.be16(1); // picture 0
    record.bytes.insert(record.bytes.end(), {0, 1, 2, 0});
    SourceTrailRecord trail; std::string error;
    check(source_trail_record_decode({record.bytes.data(), record.bytes.size()}, &trail, &error) && trail.declared,
          "source trail record decodes");
    check(trail.joint == 7 && trail.length == 8 && trail.picture && *trail.picture == 0 &&
          trail.colour[0] == 240 && trail.colour[3] == 255 && near(trail.opacity, 0.5f) &&
          !trail.lies_across && trail.follows_unit && trail.blend == SourceTrailBlend::Additive,
          "source trail fields preserve joint, rgba, opacity, lifetime, picture, flags and blend");
    check(near(trail.ends[0][2], 264.2f) && near(trail.ends[1][0], -6.3f),
          "source trail endpoints stay in second-end/last order");
    auto bad = record.bytes; bad[0x2a] = 9;
    check(!source_trail_record_decode({bad.data(), bad.size()}, &trail, &error) && !trail.declared,
          "unknown trail blend refuses");
    bad = record.bytes;
    const u32 opaque_bits = f32_to_bits(1.5f);
    bad[0x20] = u8(opaque_bits >> 24); bad[0x21] = u8(opaque_bits >> 16);
    bad[0x22] = u8(opaque_bits >> 8); bad[0x23] = u8(opaque_bits);
    check(!source_trail_record_decode({bad.data(), bad.size()}, &trail, &error),
          "out-of-range trail opacity refuses");
    check(!source_trail_record_decode({record.bytes.data(), record.bytes.size() - 1}, &trail, &error),
          "short trail record refuses");

    Writer picture_table;
    // Original order: second end first, then first end.
    picture_table.be16(64); picture_table.be16(1); picture_table.be16(79); picture_table.be16(1);
    for (unsigned i = 1; i < kSourceTrailPictureRows; ++i) {
        picture_table.be16(0); picture_table.be16(1); picture_table.be16(15); picture_table.be16(1);
    }
    SourceTrailPicture picture;
    check(source_trail_picture_decode(0, {picture_table.bytes.data(), picture_table.bytes.size()}, &picture, &error) &&
          picture.rows.size() == 33 && picture.rows[0].first[0] == 79 && picture.rows[0].second[0] == 64,
          "trail picture rows decode in first/second order");
    check(!source_trail_picture_decode(0, {picture_table.bytes.data(), picture_table.bytes.size() - 1}, &picture, &error),
          "incomplete trail picture refuses");
    Writer tpl;
    tpl.be32(kTplMagic);tpl.be32(1);tpl.be32(12);tpl.be32(20);tpl.be32(0);
    tpl.be16(8);tpl.be16(80);tpl.be32(0);tpl.be32(64);
    tpl.bytes.resize(64+10*32,0);
    const ByteView image{tpl.bytes.data(),tpl.bytes.size()};
    const ByteView uv{picture_table.bytes.data(),picture_table.bytes.size()};
    TrailAtlas atlas;TplImage decoded;
    check(atlas.decode(image,uv,1,&decoded,&error)&&decoded.width==80&&decoded.height==8&&
          near(atlas.pictures[0].rows[0].first[0],79.f/80)&&near(atlas.pictures[0].rows[0].second[1],1.f/8),
          "atlas normalizes each endpoint against the uploaded image dimensions");
    check(!atlas.decode(image,uv,2,&decoded,&error)&&atlas.pictures.empty()&&decoded.rgba.empty()&&
          !atlas.decode({},uv,1,&decoded,&error)&&!atlas.decode(image,{uv.data,uv.size-1},1,&decoded,&error),
          "missing picture, invalid image or truncated row refuses atomically");
    picture_table.bytes[1]=81;
    check(!atlas.decode(image,uv,1,&decoded,&error),"coordinate beyond image refuses");
    picture_table.bytes[0]=255;
    check(!atlas.decode(image,uv,1,&decoded,&error),"negative signed coordinate refuses");

    // Places: newest first; the oldest place stands for those before it and one
    // more shows where each one comes from. Matches the recovered 0x2C record
    // carrier behavior without needing an original executable.
    const TrailShape blade{{TrailVec3{0, 0, 0}, TrailVec3{0, 0, 2}}, 2, false, false};
    auto carrier_at = [](f32 x) {
        TrailCarrier c; c.placement = mat4_translation(std::array<f32, 3>{x, 0, 0}.data());
        c.base = c.placement; c.movement = {x, 0, 0}; return c;
    };
    TrailPlaces places;
    check(places.advance(blade, carrier_at(1)) && places.between(1).empty(), "first place is not yet visible");
    check(places.advance(blade, carrier_at(2)), "second place");
    auto rows = places.between(1.0f);
    check(rows.size() == 3 && near(rows[0][0].x, 2) && near(rows[1][0].x, 1) && near(rows[2][0].x, 1),
          "length+2 places newest-first with oldest repeated");
    auto half = places.between(0.5f);
    check(near(half[0][0].x, 1.5f) && near(half[0][1].z, 2.0f), "between places shares the tick fraction");
    check(places.advance(blade, carrier_at(3)) && places.advance(blade, carrier_at(4)), "later places");
    rows = places.between(1.0f);
    check(near(rows[0][0].x, 4) && near(rows[1][0].x, 3) && near(rows[2][0].x, 2),
          "places trim to lifetime+2");

    // follows_base keeps the weapon-relative motion only; the base transform is
    // applied again when the ribbon rows are built.
    TrailShape follows{{TrailVec3{0, 0, 0}, TrailVec3{0, 0, 2}}, 2, true, false};
    TrailPlaces tied; TrailCarrier moved = carrier_at(1);
    check(tied.advance(follows, moved) && tied.advance(follows, carrier_at(5)), "tied trail places");
    rows = tied.between(1.0f);
    check(rows.size() == 3 && near(rows[0][0].x, 0) && near(rows[1][0].x, 0), "follows-base stores ruler-relative places");
    check(near(rows[0][1].z, 2), "follows-base keeps the blade's endpoint offset");

    // lies_across turns the endpoints across the movement direction.
    TrailShape across{{TrailVec3{0, 0, 0}, TrailVec3{0, 0, 2}}, 2, false, true};
    TrailPlaces sideways; TrailCarrier side = carrier_at(1);
    side.movement = {1, 0, 0};
    check(sideways.advance(across, side) && sideways.advance(across, side), "across trail places");
    auto across_rows = sideways.between(1.0f);
    check(across_rows.size() == 3 && near(across_rows[0][0].x, 1) && near(across_rows[0][1].x, 3),
          "across places lie along the movement direction");

    // Ribbon rows use a natural cubic through the carrier places and preserve
    // the original 32-part sampling behavior.
    auto places_for = [](std::size_t count) {
        std::vector<std::array<TrailVec3, 2>> p;
        for (std::size_t i = 0; i < count; ++i)
            p.push_back({TrailVec3{f32(i), 0, 0}, TrailVec3{f32(i), 1, 0}});
        return p;
    };
    std::vector<std::array<TrailVec3, 2>> ribbon;
    check(trail_ribbon_rows(places_for(5), Mat4{}, &ribbon) && ribbon.size() == 32, "five places produce 32 rows");
    check(trail_ribbon_rows(places_for(9), Mat4{}, &ribbon) && ribbon.size() == 32, "nine places produce 32 rows");
    check(trail_ribbon_rows(places_for(16), Mat4{}, &ribbon) && ribbon.size() == 30, "sixteen places produce 30 rows");
    check(trail_ribbon_rows(places_for(0), Mat4{}, &ribbon) && ribbon.empty(), "no places produce no ribbon");
    check(trail_ribbon_rows(places_for(5), Mat4{}, &ribbon) && ribbon.size() == 32 &&
          near(ribbon[1][0].x, 0.125f), "cubic samples evenly between places");
    TrailVec3 slopes_start, slopes_end;
    const std::vector<TrailVec3> line{TrailVec3{0, 0, 0}, TrailVec3{1, 1, 0}, TrailVec3{2, 2, 0}, TrailVec3{3, 3, 0}};
    TrailNaturalCurve curve;
    check(TrailNaturalCurve::through(line, &curve) && curve.at(0, 0, &slopes_start) && curve.at(0, 1, &slopes_end) &&
          near(slopes_start.x, 0.0f) && near(slopes_start.y, 0.0f) &&
          near(slopes_end.x, 1.0f) && near(slopes_end.y, 1.0f),
          "natural curve goes through its places");
    std::printf("source trail and ribbon: %u checks PASS\n", checks);
    return 0;
}
