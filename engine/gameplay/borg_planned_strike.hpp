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
    bool reached=false;
    s16 facing=0;
    f32 travel=0,approach_speed=0;

    // 80164968 checks the retained point AFTER 800670DC. The caller
    // supplies the accepted root, including any native solid correction.
    void after_travel(const BorgStepStrike& plan,f32 distance,bool touched_target=false){
        if(stage==Stage::Approach&&stage_ticks&&(touched_target||distance<=plan.reach))reached=true;
    }

    u16 tick(const BorgStepStrike& plan,const BorgStrikeAim& target,f32 range,u16 frame,u16 exit){
        const bool follows=target.heading.has_value();
        const auto turn=[&]{
            facing=BorgJointAimState::approach(facing,target.heading.value_or(facing),plan.turn);
            return !follows||facing==*target.heading;
        };
        if(stage==Stage::Aim){
            // 801647A0 turns once, then starts the sequence and timer.
            if(!stage_ticks){facing=target.body;turn();++stage_ticks;return frame;}
            // 80164878: expiry short-circuits the turn. The last aim visit
            // seeds the approach and requests dust, without moving yet.
            if(stage_ticks++>=plan.aim_ticks||turn()){
                stage=Stage::Approach;stage_ticks=0;
                approach_speed=(follows?std::max(range,target.gap):range)/plan.way_ticks;
            }
            return std::min<u16>(frame+1,plan.mark);
        }
        if(stage==Stage::Approach){
            if(!reached&&stage_ticks<plan.travel){
                turn();++stage_ticks;travel=approach_speed;
                reached=!follows; // missing target returns -1 from 80066838
                return std::min<u16>(frame+1,plan.mark);
            }
            stage=Stage::Spin;stage_ticks=0;travel=plan.speed;
        }
        // GG4E08 80164A14 consumes the new drive before damping and travel.
        // The repeat test sees the countdown including this visit.
        if(stage==Stage::Exit&&frame+1==plan.brake){
            stage=Stage::Brake;stage_ticks=0;travel*=plan.share;
        }
        travel*=plan.damping;
        ++stage_ticks;
        if(stage==Stage::Spin&&frame+1==exit){
            if(stage_ticks<plan.spin_ticks)return plan.restart;
            stage=Stage::Exit;stage_ticks=0;
        }
        return frame+1;
    }
};

struct BorgPlannedStrikeState {
    enum class Stage:u8 {Aim,Driven,Brake};
    Stage stage=Stage::Aim;
    u16 stage_ticks=0;
    s16 facing=0;
    f32 speed=0,acceleration=0,travel=0;

    // 80148FA0..FEC selects the next clip and returns before turning or
    // integrating. Its positive drive is pending until the next visit.
    void link(){
        stage=Stage::Driven;stage_ticks=0;travel=0;
    }
    bool starts_drive()const{return stage==Stage::Driven&&!stage_ticks;}

    // Capsule near and near_landing share the US unblended entry,
    // alignment and driven handler. Return whether the clip advances.
    bool tick(const BorgDrivenStrike& plan,const BorgStrikeAim& target,f32 range,u16 frame){
        const bool follows=target.heading.has_value();
        const auto turn=[&]{
            facing=BorgJointAimState::approach(facing,target.heading.value_or(facing),plan.turn);
            return !follows||facing==*target.heading;
        };
        if(stage==Stage::Aim){
            // 80148DC4 performs an entry turn before selecting frame zero.
            // 80148EA8 debits only subsequent visits. With no blend, hold
            // the clip even on the last turn. Timeout skips that turn.
            if(!stage_ticks){facing=target.body;turn();++stage_ticks;return false;}
            if(stage_ticks++>=plan.aim_ticks||turn())link();
            return false;
        }
        if(!plan.stop_aim||frame+1<plan.stop_aim)turn();
        if(starts_drive()||(plan.renew&&frame+1==plan.renew)){
            // 80149038..B8 applies the signed drive and then the reciprocal
            // travel time. The blind path starts from reach, without drive.
            const f32 way=follows?target.distance*plan.drive:range*plan.blind_share;
            speed=std::min(way*(1.f/plan.way_ticks),plan.cap);
        }else if(plan.brake&&stage==Stage::Driven&&frame+1==plan.brake){
            // GG4E08 801490BC samples the incoming speed before damping.
            // Capsule's acceleration assignment follows its speed write.
            stage=Stage::Brake;stage_ticks=0;
            acceleration=speed*plan.acceleration_share;
        }
        ++stage_ticks;
        const f32 near_share=follows&&target.distance<plan.near_reach?plan.near_damping:1.f;
        travel=speed*near_share*plan.damping;
        // BodyMotion::follow_speeds moves with the old speed, then updates
        // the next one. The last stage keeps its original acceleration.
        speed=std::max(0.f,travel+acceleration);
        return true;
    }
};
} // namespace gf
