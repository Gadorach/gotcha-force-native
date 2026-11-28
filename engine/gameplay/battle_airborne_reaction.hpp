#pragma once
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
struct BattleAirborneRates {
    f32 planar_delta=0,vertical_delta=0;
};
struct BattleAirborneLimits {
    f32 floor_reference=0;
    f32 min_vertical_speed=0;
};
enum class BattleAirborneStep : u8 {Invalid, FloorHandoff, SpeedLimitHandoff, AboveFloorProposal};

namespace battle_airborne_detail {
inline bool bounded(f32 n,f32 low,f32 high){return std::isfinite(n)&&n>=low&&n<=high;}
inline bool position(const std::array<f32,3>& root){
    for(f32 v:root)if(!bounded(v,-1e5f,1e5f))return false;
    return true;
}
inline bool unit(f32 a,f32 b){
    return bounded(a,-1,1)&&bounded(b,-1,1)&&std::abs(f64(a)*a+f64(b)*b-1.)<=.0001;
}
} // namespace battle_airborne_detail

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
    if(!out||!position(prior.root)||!unit(prior.movement_axis.x,prior.movement_axis.z)||
       !bounded(prior.planar_speed,0,200)||!bounded(prior.vertical_speed,-200,200)||
       !bounded(rates.planar_delta,-200,0)||!bounded(rates.vertical_delta,-200,0)||
       !bounded(limits.floor_reference,-1e5f,1e5f)||!bounded(limits.min_vertical_speed,-200,0)||
       limits.min_vertical_speed==0)return Result::Invalid;
    auto next=prior;
    const f32 dx=f32(prior.planar_speed*prior.movement_axis.x),dz=f32(prior.planar_speed*prior.movement_axis.z);
    next.root={std::fma(1.f,dx,prior.root[0]),std::fma(1.f,prior.vertical_speed,prior.root[1]),
               std::fma(1.f,dz,prior.root[2])};
    if(!position(next.root))return Result::Invalid;
    if(prior.root[1]<limits.floor_reference||next.root[1]<=limits.floor_reference)return Result::FloorHandoff;
    next.vertical_speed=f32(prior.vertical_speed+rates.vertical_delta);
    if(prior.vertical_speed<limits.min_vertical_speed||next.vertical_speed<limits.min_vertical_speed)
        return Result::SpeedLimitHandoff;
    next.planar_speed=f32(prior.planar_speed+rates.planar_delta);
    if(next.planar_speed<0)next.planar_speed=0;
    *out=next;
    return Result::AboveFloorProposal;
}
} // namespace gf
