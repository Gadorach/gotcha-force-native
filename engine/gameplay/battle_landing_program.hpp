#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/battle_landing_recovery.hpp"

namespace gf {
struct BattleLandingProgramSample {
    BorgLandingProgramSlot slot=BorgLandingProgramSlot::Drag;
    u16 half_frame=0;
    u16 frame()const{return half_frame/2;}
    bool operator==(const BattleLandingProgramSample&)const=default;
};
struct BattleLandingProgramVisit {
    BattleLandingProgramSample sample;
    BattleLandingProgramEvents events;
};

// An exact, bounded, nonlooping program cursor. Native animation samples
// the integer frame of this same cursor. Marker crossings use the unrounded
// half-frame position so the 1.5-frame drag rate cannot drop a marker or end.
// No pad events, retail visit counts, view mutation or state commit.
inline bool battle_landing_program_propose(const BorgAreaReactionRecovery& program,
    const BattleLandingRecoveryState& state,const BattleLandingProgramSample& prior,BattleLandingProgramVisit* out){
    using Phase=BattleLandingPhase;
    using Slot=BorgLandingProgramSlot;
    if(!out||!borg_area_reaction_recovery_valid(program))return false;
    const auto& w=program.windows;
    const auto start=[&](Slot slot){return BattleLandingProgramSample{slot,u16(2*w[unsigned(slot)].first)};};
    const auto at_end=[&](Slot slot){return prior.slot==slot&&prior.half_frame==2*w[unsigned(slot)].last;};
    BattleLandingProgramVisit next{};
    Slot role=Slot::Drag;
    unsigned rate=0;
    switch(state.phase){
    case Phase::LandingEntry:
        if(prior!=start(Slot::Drag))return false;
        next.sample=prior;break;
    case Phase::Drag:
        if(state.pose_rate!=1.5f)return false;
        role=Slot::Drag;rate=3;break;
    case Phase::Stop:
        if(!at_end(Slot::Drag))return false;
        next.sample=start(Slot::Settle);break;
    case Phase::LandingWait:
        if(state.pose_rate!=1)return false;
        role=Slot::Settle;rate=2;break;
    case Phase::RecoveryEntry:
        if(!at_end(Slot::Settle))return false;
        next.sample=start(Slot::Recovery);break;
    case Phase::RecoveryWait:
        if(state.pose_rate!=(state.idle_lane_live?1.f:2.f))return false;
        role=Slot::Recovery;rate=state.idle_lane_live?2:4;
        break;
    default:return false;
    }
    if(rate){
        const auto& window=w[unsigned(role)];
        if(prior.slot!=role||prior.half_frame<2*window.first||prior.half_frame>=2*window.last)return false;
        next.sample={role,u16(std::min(unsigned(prior.half_frame)+rate,2u*window.last))};
        next.events.ended=next.sample.half_frame==2*window.last;
        if(role==Slot::Recovery){
            const auto crossed=[&](u16 frame){return prior.half_frame<2*frame&&next.sample.half_frame>=2*frame;};
            if(state.idle_lane_live!=(prior.half_frame>=2*program.idle_frame)||
               (state.pose==BattleLandingPoseMode::GroundedPose)!=(prior.half_frame>=2*program.ground_frame))return false;
            next.events.idle_lane_opened=crossed(program.idle_frame);
            next.events.ground_pose_selected=crossed(program.ground_frame);
        }
    }
    *out=next;return true;
}
} // namespace gf
