#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include "engine/gameplay/battle_swept_circle.hpp"

namespace gf {
struct BattleAirborneReaction {
    std::array<f32,3> root{};
    BattlePoint movement_axis{};
    f32 planar_speed=0,vertical_speed=0;
    bool operator==(const BattleAirborneReaction&)const=default;
};
struct BattleAirborneImpulse {
    BattlePoint movement_axis{};
    f32 magnitude=0,cos_elevation=0,sin_elevation=0;
};
struct BattleContactOriginAngles {
    s16 yaw=0,pitch=0; // absolute 16-bit turn units, independent of body heading
    bool operator==(const BattleContactOriginAngles&)const=default;
};
struct BattleAirborneRates {
    f32 planar_delta=0,vertical_delta=0;
};
struct BattleAirborneLimits {
    f32 floor_reference=0;
    f32 min_vertical_speed=0;
};
enum class BattleAirborneStep : u8 {Invalid, FloorHandoff, SpeedLimitHandoff, AboveFloorProposal, UnclippedProposal};

namespace battle_airborne_detail {
inline bool bounded(f32 n,f32 low,f32 high){return std::isfinite(n)&&n>=low&&n<=high;}
inline bool position(const std::array<f32,3>& root){
    for(f32 v:root)if(!bounded(v,-1e5f,1e5f))return false;
    return true;
}
inline bool unit(f32 a,f32 b){
    return bounded(a,-1,1)&&bounded(b,-1,1)&&std::abs(f64(a)*a+f64(b)*b-1.)<=.0001;
}
inline bool numeric_step(const BattleAirborneReaction& prior,const BattleAirborneRates& rates,BattleAirborneReaction* next){
    if(!position(prior.root)||!unit(prior.movement_axis.x,prior.movement_axis.z)||
       !bounded(prior.planar_speed,0,200)||!bounded(prior.vertical_speed,-200,200)||
       !bounded(rates.planar_delta,-200,0)||!bounded(rates.vertical_delta,-200,0))return false;
    *next=prior;
    const f32 dx=f32(prior.planar_speed*prior.movement_axis.x),dz=f32(prior.planar_speed*prior.movement_axis.z);
    next->root={std::fma(1.f,dx,prior.root[0]),std::fma(1.f,prior.vertical_speed,prior.root[1]),
                std::fma(1.f,dz,prior.root[2])};
    if(!position(next->root))return false;
    next->vertical_speed=f32(prior.vertical_speed+rates.vertical_delta);
    next->planar_speed=f32(prior.planar_speed+rates.planar_delta);
    if(next->planar_speed<0)next->planar_speed=0;
    return true;
}
inline bool valid_limit(f32 v){return bounded(v,-200,0)&&v!=0;}
inline s32 contact_angle(f32 y,f32 x){
    constexpr f32 units=bits_to_f32(0x4622F983);
    const f32 scaled=f32(f32(std::atan2(f64(y),f64(x)))*units);
    return s32(std::clamp(scaled,-32768.f,32767.f));
}
} // namespace battle_airborne_detail

// Detached contact-origin convention. The caller selects actual object
// roots, not proxy centres or a credit owner. This doesn't admit a hit or
// publish facing, launch, or pose state. It uses host atan2.
inline bool battle_contact_origin_angles(const std::array<f32,3>& source,const std::array<f32,3>& receiver,
                                         s8 yaw_offset,s8 pitch_offset,BattleContactOriginAngles* out){
    using namespace battle_airborne_detail;
    if(!out||!position(source)||!position(receiver))return false;
    f32 x=f32(receiver[0]-source[0]),y=f32(receiver[1]-source[1]),z=f32(receiver[2]-source[2]);
    f32 xx=f32(x*x),zz=f32(z*z);
    const f32 yy=f32(y*y);
    if(f32(zz+f32(xx+yy))<.01f){x=y=xx=0;z=-1;zz=1;}
    const s32 yaw=contact_angle(x,z)-s32(yaw_offset)*256;
    const s32 pitch=-contact_angle(y,f32(xx+zz))-s32(pitch_offset)*256;
    *out={std::bit_cast<s16>(u16(yaw)),std::bit_cast<s16>(u16(pitch))};
    return true;
}

// The caller supplies already selected axes (including their numeric
// convention) and an approved magnitude. This is not hit admission or a
// constructor; seeding does not advance the root or choose a body heading.
inline bool battle_airborne_reaction_seed(const std::array<f32,3>& root,const BattleAirborneImpulse& impulse,
                                          BattleAirborneReaction* out){
    using namespace battle_airborne_detail;
    if(!out||!position(root)||!bounded(impulse.magnitude,0,200)||impulse.magnitude==0||
       !unit(impulse.movement_axis.x,impulse.movement_axis.z)||
       !unit(impulse.cos_elevation,impulse.sin_elevation)||impulse.cos_elevation<0||impulse.sin_elevation<=0)
        return false;
    const f32 planar=f32(impulse.magnitude*impulse.cos_elevation);
    const f32 vertical=f32(impulse.magnitude*impulse.sin_elevation);
    if(vertical<=0)return false;
    *out={root,impulse.movement_axis,planar,vertical};
    return true;
}

// Convert an accepted absolute angle pair into an upward launch seed.
// Downward, vertical and backwards pitch bands are not qualified here.
inline bool battle_airborne_reaction_seed_from_angles(const std::array<f32,3>& root,
                                                      const BattleContactOriginAngles& angles,f32 magnitude,
                                                      BattleAirborneReaction* out){
    if(angles.pitch>=0||angles.pitch<=-16384)return false;
    constexpr f32 radians=bits_to_f32(0x38C90FDB);
    const f64 yaw=f32(f32(angles.yaw)*radians),elevation=f32(f32(-s32(angles.pitch))*radians);
    return battle_airborne_reaction_seed(root,{{f32(std::sin(yaw)),f32(std::cos(yaw))},magnitude,
                                               f32(std::cos(elevation)),f32(std::sin(elevation))},out);
}

// One unit-rate numeric proposal only. Use the old speeds for travel,
// then apply deltas. The fma with unit rate keeps the rounded planar
// product separate from the root addition (not speed*axis + root fused).
// The floor reference and speed limit ONLY delimit the qualified branch.
// No collision sweep, floor selection, grounding, landing or pose writes.
// Non-proposal results leave the destination untouched.
inline BattleAirborneStep battle_airborne_reaction_above_floor(const BattleAirborneReaction& prior,
                                                               const BattleAirborneRates& rates,
                                                               const BattleAirborneLimits& limits,
                                                               BattleAirborneReaction* out){
    using namespace battle_airborne_detail;
    using Result=BattleAirborneStep;
    BattleAirborneReaction next;
    if(!out||!bounded(limits.floor_reference,-1e5f,1e5f)||!valid_limit(limits.min_vertical_speed)||
       !numeric_step(prior,rates,&next))return Result::Invalid;
    if(prior.root[1]<limits.floor_reference||next.root[1]<=limits.floor_reference)return Result::FloorHandoff;
    if(prior.vertical_speed<limits.min_vertical_speed||next.vertical_speed<limits.min_vertical_speed)
        return Result::SpeedLimitHandoff;
    *out=next;
    return Result::AboveFloorProposal;
}
// For a caller that will admit a separate collider-height gate. The
// attempted root may be below the plane; this is not a movement commit.
inline BattleAirborneStep battle_airborne_reaction_unclipped(const BattleAirborneReaction& prior,
                                                             const BattleAirborneRates& rates,f32 min_vertical_speed,
                                                             BattleAirborneReaction* out){
    using namespace battle_airborne_detail;
    using Result=BattleAirborneStep;
    BattleAirborneReaction next;
    if(!out||!valid_limit(min_vertical_speed)||!numeric_step(prior,rates,&next))return Result::Invalid;
    if(prior.vertical_speed<min_vertical_speed||next.vertical_speed<min_vertical_speed)return Result::SpeedLimitHandoff;
    *out=next;
    return Result::UnclippedProposal;
}
} // namespace gf
