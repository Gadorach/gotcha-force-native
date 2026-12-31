#pragma once
// Ported from Capsule bd0c600, Copyright (c) 2026 Umihara Data Architects.
// MIT: third_party/capsule/LICENSE. Unit-rate, non-sliding land.toml and
// the aim / driven / braking stages of actions/planned_strike.toml.
#include "engine/gameplay/borg_shot_aim.hpp"

namespace gf {
// The native floor pass runs after the input that caused the contact.
// Capsule's next follow_ends enters land with stance "airborne". The
// tick then publishes "landing". SequenceState::follow sets is_over
// one visit after is_finished, before the next transition check.
struct BorgLand {
    enum class Stance:u8 {Standing,Airborne,Landing};
    static unsigned duration(u16 end){return unsigned(end)+3;}
    static Stance stance(u16 end,unsigned left){
        if(!end||left<=1)return Stance::Standing;
        return left==duration(end)?Stance::Airborne:Stance::Landing;
    }
    static unsigned frame(u16 end,unsigned left){
        const unsigned length=unsigned(end)+2;
        return std::min<unsigned>(end,length-std::min(length,left));
    }
};

// Snapshot of the retained target, in units of the attacker's size.
struct BorgStrikeAim {
    s16 body=0;
    std::optional<s16> heading;
    f32 distance=0;
    f32 gap=0;
};

// Capsule pl0703.toml near_in_step. The public frame is the position in
// the pose segments, including the repeated sample of the opening blend.
// Movement and per-volume strike waits continue while the clip is held.
struct BorgStepStrikeState {
    enum class Stage:u8 {Aim,Approach,Spin,Exit,Brake};
    Stage stage=Stage::Aim;
    u16 stage_ticks=0;
    bool aimed=false;
    s16 facing=0;
    f32 travel=0,last_gap=0;

    u16 tick(const BorgStepStrike& plan,const BorgStrikeAim& target,f32 range,u16 frame,u16 exit){
        const bool entry=!stage_ticks;
        if(entry)facing=target.body;
        const bool follows=target.heading.has_value();
        const auto wanted=target.heading.value_or(facing);
        const bool was_aimed=aimed;
        aimed=std::abs(int(source_heading_wrap(int(wanted)-facing)))<=plan.turn;
        const bool paused=(stage==Stage::Aim||stage==Stage::Approach)&&frame>=plan.mark;
        if(stage==Stage::Aim&&((was_aimed&&stage_ticks>1)||stage_ticks>=plan.aim_ticks)){
            stage=Stage::Approach;stage_ticks=0;
            // memory.way = farthest_gap, from the last alignment visit.
            travel=(follows?std::max(range,last_gap):range)/plan.way_ticks;
        }else if(stage==Stage::Approach&&
                 (!follows||target.distance<=plan.reach||stage_ticks>=plan.travel)){
            stage=Stage::Spin;stage_ticks=0;travel=plan.speed;
        }
        last_gap=target.gap;
        if(stage==Stage::Aim||stage==Stage::Approach){
            if(follows)facing=BorgJointAimState::approach(facing,wanted,plan.turn);
        }else{
            // SequenceState::has_repeated is a one-visit signal. Reaching
            // the timer alone never releases the loop.
            if(stage==Stage::Spin&&frame+1==exit&&stage_ticks>=plan.spin_ticks){
                stage=Stage::Exit;stage_ticks=0;
            }else if(stage==Stage::Exit&&frame+1==plan.brake){
                stage=Stage::Brake;stage_ticks=0;
            }
            // A drive exit changes the stage now but the movement course
            // on the following visit (memory.is_waiting / memory.begins).
            if(stage==Stage::Brake&&stage_ticks==1)travel*=plan.share;
            travel*=plan.damping;
        }
        ++stage_ticks;
        if(entry||paused)return frame;
        if(stage==Stage::Spin&&frame+1==exit)return plan.restart;
        return frame+1;
    }
};

struct BorgPlannedStrikeState {
    enum class Stage:u8 {Aim,Driven,Brake};
    Stage stage=Stage::Aim;
    u16 stage_ticks=0;
    bool aimed=false;
    s16 facing=0;
    f32 speed=0,acceleration=0,travel=0;

    // Returns whether the held sequence plays this tick. The turn result
    // is observed next tick; a drive signal instead moves at once.
    bool tick(const BorgLandingStrike& plan,const BorgStrikeAim& target,f32 range,u16 frame){
        if(!stage_ticks)facing=target.body;
        const bool follows=target.heading.has_value();
        const auto wanted=target.heading.value_or(facing);
        const bool was_aimed=aimed;
        aimed=std::abs(int(source_heading_wrap(int(wanted)-facing)))<=plan.turn;
        const bool sets_off=stage==Stage::Aim&&((was_aimed&&stage_ticks>1)||stage_ticks>=plan.aim_ticks);
        if(sets_off){
            stage=Stage::Driven;stage_ticks=0;
        }else if(stage==Stage::Driven&&frame+1==plan.brake){
            // GG4E08 801490BC samples the incoming speed before damping.
            // Capsule's acceleration assignment follows its speed write.
            stage=Stage::Brake;stage_ticks=0;
            acceleration=speed*plan.acceleration_share;
        }
        ++stage_ticks;
        if(follows&&(stage==Stage::Aim||(stage==Stage::Driven&&frame+1<plan.stop_aim)))
            facing=BorgJointAimState::approach(facing,wanted,plan.turn);
        if(stage==Stage::Aim)return false;

        // memory.way, memory.speed, memory.near_share. Positive sequence
        // drive is consumed once. Losing sight never binds another target.
        if(sets_off){
            const f32 way=follows?target.distance:range;
            const f32 share=follows?plan.drive:plan.blind_share;
            speed=std::min(way*share/plan.way_ticks,plan.cap);
        }
        const f32 near_share=follows&&target.distance<plan.near_reach?plan.near_damping:1.f;
        travel=speed*near_share*plan.damping;
        // BodyMotion::follow_speeds moves with the old speed, then updates
        // the next one. The last stage keeps its original acceleration.
        speed=std::max(0.f,travel+acceleration);
        return true;
    }
};
} // namespace gf
