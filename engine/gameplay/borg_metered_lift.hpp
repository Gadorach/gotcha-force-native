#pragma once
#include "engine/gameplay/borg_ground_walk.hpp"
#include "engine/gameplay/metered_air_dash_scalar.hpp"

namespace gf {
inline AirMeterRules borg_air_meter_rules(const BorgAirMeter& m){
    return {AirMeterRecoveryGate::PreviousGroundedCache,s16(m.capacity),s16(m.delay),s16(m.refill),
            {s16(m.costs[0]),s16(m.costs[1]),s16(m.costs[2]),s16(m.costs[3])}};
}

// Ordinary powered ascent and relaunch at unit rate. The world owns
// input admission, contact and the separate dash/recovery phases.
struct BorgMeteredLift {
    CharacterMovementTurn turn{};
    s16 travel=0;
    f32 speed=0;
    unsigned delay=0,age=0;
    bool relaunch=false,turning=false,directed=false,falling=false,tail=false;

    bool enter(const BorgMeteredLiftSpec& s,s16 body,std::optional<s16> desired,
               bool restart,f32 incoming,f32& vertical){
        *this={};
        turn.body72=body;
        relaunch=restart;
        delay=s.ready_delay;
        speed=incoming;
        if(relaunch){
            // 80062458 adds to the previous vertical speed before travel.
            vertical+=s.relaunch;
            return true;
        }
        vertical=s.launch;
        directed=desired.has_value();
        travel=desired.value_or(0);
        if(directed)speed=std::max(speed,s.initial_speed);
        turn.delta5aa=directed?source_heading_wrap(s32(travel)-body):0;
        turning=true;
        return character_movement_turn_begin(turn,s.turns[source_heading_sector(turn.delta5aa,1)],&turn);
    }
    void release(){
        falling=true;age=0;turning=false;
    }
    // 80061F50 first turns toward the entry direction, then steers.
    // 8006235C instead steers on every visit, including entry.
    bool lift(const BorgMeteredLiftSpec& s,const BorgAirMeter& meter,std::optional<s16> desired,
              CharacterAirResourceState& fuel,f32& vertical,f32& distance){
        const auto rules=borg_air_meter_rules(meter);
        if(!character_air_resource_consume(fuel,rules.lift_cost(!age),rules.delay,1,&fuel))return false;
        if(turning){
            if(age){
                bool done=false;
                if(!character_movement_turn_step(turn,1,&turn,&done))return false;
                turning=!done;
            }
        }else{
            directed=desired.has_value();
            borg_steer_heading(turn,desired.value_or(turn.body72),s.turn);
            travel=turn.body72;
        }
        const s16 pitch=directed?s16(s.pitch):0;
        f32 sine=0,cosine=0;
        source_heading_xz(pitch,&sine,&cosine);
        if(!pitch)speed*=s.damping;
        distance=speed;
        const f32 change=s.acceleration*sine;
        speed+=change;
        if(change>0)speed=std::min(speed,s.speed_limit);
        vertical=std::min(vertical+s.acceleration*cosine,s.rise_limit);
        return true;
    }
};
} // namespace gf
