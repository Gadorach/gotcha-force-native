#pragma once
#include "engine/core/source_heading.hpp"
#include "engine/gameplay/character_carrier_steering.hpp"

namespace gf {
// 8006D228, mode 1. The sector uses the first 452A0 result (relative
// to the recipient root). The later eye-relative result is discarded.
inline u8 carrier_warning_sector(s16 delta,bool reversed){
    if(delta>=-0x2800&&delta<=0x2800)return 1;
    if(delta>0&&delta<=0x5800)return reversed?8:2;
    if(delta<0&&delta>=-0x5800)return reversed?2:8;
    return 4;
}

// Ordinary, unlinked recipient after a powered steering refresh. No
// targeting, velocity change or camera selection occurs in this callback.
inline std::optional<u8> character_carrier_warning(const CarrierVec& previous,const CarrierVec& endpoint,
                                                   const CarrierVec& velocity,const CarrierVec& recipient,
                                                   s16 camera_yaw,bool reversed){
    using namespace source_intersection_detail;
    if(!valid(previous)||!valid(endpoint)||!valid(velocity)||!valid(recipient))return {};
    auto travel=sub(endpoint,previous);
    const auto toward=sub(recipient,endpoint);
    constexpr f32 small=bits_to_f32(0x2edbe6feu);
    if(dot(travel,travel)<=small){
        travel=velocity;
        if(dot(travel,travel)<=small)return 0;
    }
    const auto length=[](const CarrierVec& v){return f32(std::sqrt(f64(character_carrier_norm_square(v))));};
    const f32 product=length(toward)*length(travel);
    // 8023C480(804376B8), rounded to float. Equality passes. A
    // coincident recipient gives an unordered comparison in the source.
    if(product>0&&source_paired_dot(travel,toward)/product<bits_to_f32(0x3f5db3d7u))return 0;
    s16 bearing=0;
    if(!source_heading_s16(endpoint[0]-recipient[0],endpoint[2]-recipient[2],&bearing))return {};
    return carrier_warning_sector(source_heading_wrap(s32(bearing)-camera_yaw),reversed);
}
} // namespace gf
