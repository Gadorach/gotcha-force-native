#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/character_movement_heading.hpp"
#include "engine/gameplay/character_movement_input.hpp"
#include "engine/input/input_map.hpp"

namespace gf {
// Local pad adapter. The routed axes stand in for post-clamp signed
// controller units. Digital movement keys supply an exact octant, even
// with a connected stick. The camera contributes yaw only after admission.
inline std::optional<s16> borg_walk_heading(const GamePadState& pad,u8 radius,s16 forward){
    const int dx=int(pad.dpad_right)-int(pad.dpad_left),dy=int(pad.dpad_up)-int(pad.dpad_down);
    const bool digital=dx||dy;
    const s16 x=s16(digital?dx*127:std::clamp(pad.stick_x,-128,127));
    const s16 y=s16(digital?dy*127:-std::clamp(pad.stick_y,-127,128));
    u8 index;
    if(!character_movement_stick_octant(x,y,radius,&index)||index==8)return {};
    // The two qualified direction tables compose to right=-2, up=0, left=2.
    return source_heading_wrap(s32(forward)+(s32(index)-2)*0x2000);
}

// 80066E40 at unit rate, with the gain from the selected movement record.
inline void borg_steer_heading(CharacterMovementTurn& turn,s16 desired,f32 gain){
    turn.delta5aa=source_heading_wrap(s32(desired)-turn.body72);
    turn.rate7e=source_heading_wrap(s32(f32(turn.delta5aa)*gain));
    turn.body72=source_heading_wrap(s32(turn.body72)+turn.rate7e);
    turn.delta5aa=source_heading_wrap(s32(turn.delta5aa)-turn.rate7e);
}

// Unit-rate transition weights. Mode 1 holds the incoming frame through
// completion. Mode 2 advances it and repeats the last sample at completion.
struct BorgGroundBlend {
    u32 duration=0;
    u32 visits=0;
    f32 previous_weight()const{
        return visits<duration?1.f-f32(visits+1)/f32(duration+1):0.f;
    }
    u32 elapsed_samples()const{return visits-u32(duration&&visits>=duration);}
    u32 held_samples()const{return visits-std::min(visits,duration);}
    u32 frame(const BorgBattleWalkCycle& cycle)const{
        const u32 at=elapsed_samples();
        // A frame wait tests the preceding sample. Its continuation
        // reselects this same clip at zero without another blend.
        if(cycle.reselect_after)return at%(u32(cycle.reselect_after)+1);
        return at<cycle.end?at:cycle.loop+(at-cycle.end)%(cycle.end-cycle.loop);
    }
};
// Mode 5, unit rate. 80048D54 compares the lower lane's remaining
// time with the request. 8004A41C repeats the comparison before
// advancing the upper clock, including after a new lower request.
// Both stored clocks start at 1 and have duration + 1 as their end.
inline void borg_ground_return_extend(BorgGroundBlend& upper,const BorgGroundBlend& lower){
    if(lower.visits>=lower.duration)return;
    const u32 remaining=lower.duration-lower.visits;
    if(remaining>upper.duration-upper.visits)
        upper.duration=upper.visits+remaining+1;
}
// The terminal wait observes completion one visit after the end sample.
// Keep the speed operand separate from resolved motion against walls.
struct BorgGroundBrakeState : BorgGroundBlend {
    s16 heading=0;
    f32 speed=0;
    bool idle_wait=false,done=false;
    u32 sample(const BorgBattleWalkBrake& spec,const BorgBattleWalkCycle& cycle)const{
        if(idle_wait)return elapsed_samples();
        return std::min<u32>(spec.separate?spec.separate->end:cycle.end,spec.start+elapsed_samples());
    }
    void advance(const BorgBattleWalkBrake& spec,const BorgBattleWalkCycle& cycle,const BorgBattleWalkStop& idle){
        // A negative nonterminal wait selects idle on this visit. The
        // positive terminal wait then observes elapsed time, not frame.
        if(idle_wait)done=visits==spec.separate->idle_wait;
        else if(!spec.separate)done=sample(spec,cycle)==cycle.end;
        if(!idle_wait&&spec.separate&&sample(spec,cycle)==spec.separate->end){
            idle_wait=true;
            duration=idle.blend;
            visits=0;
        }else if(!done)++visits;
        if(done)speed=0;
        speed*=spec.retention;
    }
};
// Ordinary lower selectors 1 -> 2. One visit at unit actor time and scale.
// The host supplies admitted headings and resolves terrain/contact separately.
struct BorgGroundWalkState : BorgGroundBlend {
    CharacterMovementTurn turn;
    s16 heading=0;
    f32 speed=0;
    bool sustained=false;

    bool request(const BorgBattleGroundWalk& spec,s16 body,s16 desired){
        *this={};
        heading=desired;
        turn.body72=body;
        turn.delta5aa=source_heading_wrap(s32(desired)-body);
        speed=spec.entry[source_heading_sector(turn.delta5aa,1)];
        const auto fraction=f32(std::abs(s32(turn.delta5aa)))/32768.f;
        duration=u16(std::fma(fraction,f32(spec.back-spec.front),f32(spec.front)));
        return character_movement_turn_begin(turn,duration,&turn);
    }
    bool advance(const BorgBattleGroundWalk& spec,s16 desired){
        ++visits;
        // Turning moves along the original heading, even on the completing visit.
        if(!sustained)return character_movement_turn_step(turn,1,&turn,&sustained);
        speed=spec.travel;
        borg_steer_heading(turn,desired,spec.steer);
        heading=turn.body72;
        return true;
    }
};
}
