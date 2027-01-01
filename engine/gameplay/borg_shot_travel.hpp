#pragma once
// Capsule bd0c600, samurai_shot.toml and planned_strike.toml.
// Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/character_movement_motion.hpp"

namespace gf {
// The incoming controller owns these operands until selection. A shot
// keeps its own scalar speed and heading thereafter, independently of aim
// and the displacement accepted by the native contact solver.
struct BorgShotMotion {
    enum class From:u8 {Standing,Moving,Stepping,Airborne};
    s16 heading=0;
    f32 speed=0,vertical=0,acceleration=0,gravity=0;

    void begin(const BorgShotTravel& spec,From from){
        // 80148874 clears only +44 and +4C in the standing substate.
        if(from==From::Standing){speed=acceleration=0;return;}
        const bool keep=from==From::Moving?spec.moving:from==From::Stepping?spec.stepping:
                        spec.airborne;
        if(!keep)speed=acceleration=vertical=gravity=0;
    }
    // 80148874/8968/8AB0/8BA0/8CB0 use 67310 with multiplier one.
    // The fall handler inherits the new gravity on the visit after the
    // release wait. Ground rest damps both speeds before integration.
    std::optional<CharacterMotionVector> advance(const BorgShotPhases& phases,bool rest,bool fall,
            const CharacterMotionVector& position,const CharacterMovementCeiling& ceiling){
        if(!phases.travel)return {};
        const f32 retained=rest?phases.retention:1.f;
        CharacterMovementMotionState motion{position,speed*retained,vertical*retained,
                                             acceleration,fall?-phases.gravity:gravity,heading};
        if(!character_movement_air_integrate(motion,1,1,1,-phases.travel->fall_limit,ceiling,&motion,nullptr)||
           !character_movement_motion_valid(motion))return {};
        speed=motion.speed44;vertical=motion.vertical48;gravity=motion.vertical_change50;
        return motion.position;
    }
    // Called only if the same shot is still active after the action visit.
    // The opening skips its effect on a successful transition; the release
    // includes its terminal visit. A held fall may emit until its exit.
    bool trail(const BorgBattleMove& move,u16 prior,u16 current)const{
        const auto* spec=move.shot_travel();
        if(!spec||!spec->trail_speed||speed<=*spec->trail_speed)return false;
        const auto release=move.pose_segments[1].start;
        return prior<release?current<release:prior<move.pose_segments[2].start;
    }
};
} // namespace gf
