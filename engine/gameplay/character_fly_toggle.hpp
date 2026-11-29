#pragma once

#include "engine/assets/borg_fly_toggle.hpp"
#include "engine/gameplay/character_air_resource.hpp"

namespace gf {

enum class CharacterFlyPhase:u8 {Idle,Windup,Active,Recovery,FallEntry};

struct CharacterFlyState {
    CharacterAirResourceState meter{};
    CharacterFlyPhase phase=CharacterFlyPhase::Idle;
    u8 remaining=0;
    bool powered()const{return phase==CharacterFlyPhase::Windup||phase==CharacterFlyPhase::Active;}
};

// Called once before ordinary locomotion. Recover with the entering inhibit,
// then arbitrate the pulse, then debit the accepted handoff/active visit.
// An interrupted/unowned visit cancels without a refund or an extra debit.
inline void character_fly_visit(CharacterFlyState& s,const BorgFlyToggle& p,bool pulse,bool admit,bool interrupted){
    const AirMeterRules meter{AirMeterRecoveryGate::Behavior80Clear,s16(p.capacity),0,s16(p.refill),
                             {0,0,s16(p.handoff),s16(p.burn)}};
    character_air_resource_recover(s.meter,meter,s.phase==CharacterFlyPhase::Idle?0u:0x80u,0,&s.meter);
    if(interrupted){s.phase=CharacterFlyPhase::Idle;s.remaining=0;return;}
    switch(s.phase){
    case CharacterFlyPhase::Idle:
        if(pulse&&admit&&s.meter.value736>0){s.phase=CharacterFlyPhase::Windup;s.remaining=p.windup;}
        break;
    case CharacterFlyPhase::Windup:
        if(!--s.remaining){
            character_air_resource_consume(s.meter,meter,2,1.f,&s.meter);
            s.phase=CharacterFlyPhase::Active;
        }
        break;
    case CharacterFlyPhase::Active:
        if(pulse||!s.meter.value736){s.phase=CharacterFlyPhase::Recovery;s.remaining=p.recovery;}
        else character_air_resource_consume(s.meter,meter,3,1.f,&s.meter);
        break;
    case CharacterFlyPhase::Recovery:
        if(!--s.remaining)s.phase=CharacterFlyPhase::FallEntry;
        break;
    case CharacterFlyPhase::FallEntry:
        s.phase=CharacterFlyPhase::Idle;
        break;
    }
}

} // namespace gf
