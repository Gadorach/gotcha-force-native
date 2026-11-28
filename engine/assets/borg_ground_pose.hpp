#pragma once
#include <array>
#include <cmath>
#include <span>
#include "engine/core/types.hpp"

namespace gf {
inline constexpr unsigned kBorgGroundPoseLegs=4;
struct BorgGroundPoseLeg {
    u8 hip=0,knee=0,foot=0;
    s8 primary=0,hint=0,bend=0,foot_primary=0,foot_hint=0;
};
struct BorgGroundPose {
    f32 clearance=0,max_drop=0,query_band=0;
};
inline bool borg_ground_pose_leg_valid(const BorgGroundPoseLeg& leg){
    const auto axis=[](int v){return v&&v>=-3&&v<=3;};
    return leg.hip>1&&leg.hip<32&&leg.knee>1&&leg.knee<32&&leg.foot>1&&leg.foot<32&&
           leg.hip!=leg.knee&&leg.hip!=leg.foot&&leg.knee!=leg.foot&&
           axis(leg.primary)&&axis(leg.hint)&&axis(leg.bend)&&axis(leg.foot_primary)&&axis(leg.foot_hint)&&
           std::abs(leg.primary)!=std::abs(leg.hint)&&std::abs(leg.foot_primary)!=std::abs(leg.foot_hint);
}
inline bool borg_ground_pose_valid(const BorgGroundPose& spec,std::span<const BorgGroundPoseLeg> legs){
    const auto bounded=[](f32 x,f32 lo){return std::isfinite(x)&&x>=lo&&x<=300;};
    if(!bounded(spec.clearance,0)||!bounded(spec.max_drop,.01f)||!bounded(spec.query_band,0)||
       legs.empty()||legs.size()>kBorgGroundPoseLegs)return false;
    u32 seen=0;
    for(const auto& leg:legs){
        if(!borg_ground_pose_leg_valid(leg))return false;
        for(auto bone:{leg.hip,leg.knee,leg.foot}){
            const auto mask=u32(1)<<bone;
            if(seen&mask)return false;
            seen|=mask;
        }
    }
    return true;
}
} // namespace gf
