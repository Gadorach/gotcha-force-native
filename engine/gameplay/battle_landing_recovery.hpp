#pragma once
#include "engine/gameplay/battle_airborne_reaction.hpp"
#include "engine/gameplay/battle_flat_landing.hpp"

namespace gf {
enum class BattleLandingPhase:u8 {LandingEntry,Drag,Stop,LandingWait,RecoveryEntry,RecoveryWait,Complete};
enum class BattleLandingPoseMode:u8 {AirDamping,Landing,GroundedPose};

struct BattleLandingRecoveryState {
    BattleLandingPhase phase=BattleLandingPhase::LandingEntry;
    BattleLandingPoseMode pose=BattleLandingPoseMode::AirDamping;
    std::array<f32,3> root{};
    f32 planar_speed=0,vertical_speed=0,planar_delta=0,vertical_delta=0;
    f32 collider_offset=0,pose_rate=1;
    bool idle_lane_live=false;
    bool operator==(const BattleLandingRecoveryState&)const=default;
};
struct BattleLandingProgramEvents {
    bool ended=false;                  // current program's end, not a prior lane's latched bit
    bool idle_lane_opened=false;       // lane publication is not pose mode or input admission
    bool ground_pose_selected=false;   // a pose-mode change, not a gameplay grounding write
    bool landing_exit_requested=false; // explicit phase-local event; never reads controller input
};
enum class BattleLandingRecoveryResult:u8 {Invalid,Unsupported,AlreadyComplete,Proposal};

// Shared event and speed writes. The actor handler still owns root motion
// and 670DC travel, and the detached unit-rate proposal below owns its axis.
inline BattleLandingRecoveryResult battle_landing_recovery_transition(
    const BattleLandingRecoveryState& prior,const BattleFlatLandingPlane& plane,
    const BattleLandingProgramEvents& events,BattleLandingRecoveryState* out,const BattlePoint* axis=nullptr){
    using Result=BattleLandingRecoveryResult;
    using Phase=BattleLandingPhase;
    using Pose=BattleLandingPoseMode;
    using battle_airborne_detail::bounded;
    if(!out||!battle_airborne_detail::position(prior.root)||
       !battle_flat_landing_detail::height(plane.height)||!battle_flat_landing_detail::point(plane.normal)||
       !bounded(prior.planar_speed,0,200)||!bounded(prior.vertical_speed,-200,200)||
       !bounded(prior.planar_delta,-200,200)||!bounded(prior.vertical_delta,-200,200)||
       !battle_flat_landing_detail::height(prior.collider_offset)||prior.collider_offset<0||
       !bounded(prior.pose_rate,.01f,8))return Result::Invalid;
    if(!plane.selected||plane.attached||plane.callback_pending||plane.probe_disabled||
       plane.normal!=std::array<f32,3>{0,1,0})return Result::Unsupported;
    if(prior.phase==Phase::Complete)return Result::AlreadyComplete;

    const bool entry=prior.phase==Phase::LandingEntry,drag=prior.phase==Phase::Drag;
    if(axis&&(entry||drag)&&!battle_airborne_detail::unit(axis->x,axis->z))return Result::Invalid;
    if(!entry&&(prior.root[1]!=plane.height||prior.collider_offset||prior.vertical_speed||
                prior.planar_delta||prior.vertical_delta))return Result::Unsupported;
    const bool closed=prior.pose==Pose::Landing&&!prior.idle_lane_live;
    const bool recovery_pose=prior.phase==Phase::RecoveryWait&&
        (prior.pose==Pose::Landing||(prior.pose==Pose::GroundedPose&&prior.idle_lane_live));
    if((entry&&prior.pose!=Pose::AirDamping)||(!entry&&!closed&&!recovery_pose)||
       (prior.phase>=Phase::LandingWait&&prior.planar_speed!=0))return Result::Unsupported;
    if((events.ended&&!drag&&prior.phase!=Phase::LandingWait&&prior.phase!=Phase::RecoveryWait)||
       (events.idle_lane_opened&&(prior.phase!=Phase::RecoveryWait||prior.idle_lane_live||events.ended))||
       (events.ground_pose_selected&&(prior.phase!=Phase::RecoveryWait||prior.pose!=Pose::Landing||
                                     !(prior.idle_lane_live||events.idle_lane_opened)||events.ended))||
       (events.landing_exit_requested&&(prior.phase!=Phase::LandingWait||events.ended)))return Result::Unsupported;

    auto next=prior;
    switch(prior.phase){
    case Phase::LandingEntry:
        next.phase=Phase::Drag;next.pose=Pose::Landing;next.idle_lane_live=false;next.pose_rate=1.5f;
        next.root[1]=plane.height;
        next.planar_speed=f32(prior.planar_speed*.5f);
        next.collider_offset=next.vertical_speed=next.planar_delta=next.vertical_delta=0;
        break;
    case Phase::Drag:
        next.planar_speed=f32(prior.planar_speed*bits_to_f32(0x3f733333u));
        if(events.ended)next.phase=Phase::Stop;
        break;
    case Phase::Stop:
        next.planar_speed=0;next.pose_rate=1;next.phase=Phase::LandingWait;
        break;
    case Phase::LandingWait:
        if(events.ended||events.landing_exit_requested)next.phase=Phase::RecoveryEntry;
        break;
    case Phase::RecoveryEntry:
        // Already qualified stationary path; directional/roll programs are not modeled.
        next.pose_rate=2;next.phase=Phase::RecoveryWait;
        break;
    case Phase::RecoveryWait:
        if(events.idle_lane_opened){
            next.idle_lane_live=true;next.pose_rate=1;
        }
        if(events.ground_pose_selected)next.pose=Pose::GroundedPose;
        if(events.ended)next.phase=Phase::Complete;
        break;
    default:return Result::Invalid;
    }
    *out=next;
    return Result::Proposal;
}

inline BattleLandingRecoveryResult battle_landing_recovery_propose(
    const BattleLandingRecoveryState& prior,const BattleFlatLandingPlane& plane,BattlePoint axis,
    const BattleLandingProgramEvents& events,BattleLandingRecoveryState* out){
    using Result=BattleLandingRecoveryResult;
    if(!out)return Result::Invalid;
    BattleLandingRecoveryState next;
    const auto result=battle_landing_recovery_transition(prior,plane,events,&next,&axis);
    if(result!=Result::Proposal)return result;
    if(prior.phase==BattleLandingPhase::LandingEntry||prior.phase==BattleLandingPhase::Drag){
        const f32 dx=f32(next.planar_speed*axis.x),dz=f32(next.planar_speed*axis.z);
        next.root[0]=std::fma(1.f,dx,prior.root[0]);next.root[2]=std::fma(1.f,dz,prior.root[2]);
        if(!battle_airborne_detail::position(next.root))return Result::Invalid;
    }
    *out=next;
    return Result::Proposal;
}
} // namespace gf
