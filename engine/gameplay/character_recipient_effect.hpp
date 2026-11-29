#pragma once
#include "engine/gameplay/character_carrier_flight.hpp"

namespace gf {
struct RecipientEffectTiming {
    u8 delayed_wave=0;
    std::array<u8,3> part_life{};
};
enum class RecipientEffectPhase:u8 {Pending, Visible, Draining, Hidden, Returned};
struct RecipientEffectSample {
    RecipientEffectPhase phase=RecipientEffectPhase::Pending;
    u8 delay=0,playing=0,bound=0;
    std::array<u8,3> age{};
    bool draw_enabled=false;
};

// Two-wave, three-part presentation clock after a successful request. Time is
// in effect callbacks after birth, not seconds or recipient size-lease visits.
// The caller owns allocation/retirement, and slot storage remains bound even
// after a part stops playing. No collider, actor update, HP or size authority.
inline std::optional<RecipientEffectSample> character_recipient_effect_sample(RecipientEffectTiming timing,u16 visit){
    if(!timing.delayed_wave||timing.delayed_wave>127||
       timing.part_life[0]<timing.delayed_wave||
       std::ranges::any_of(timing.part_life,[](u8 n){return !n||n>127;}))return {};
    RecipientEffectSample out;
    if(!visit)return out;
    const auto delay=unsigned(timing.delayed_wave);
    const auto end=std::max({1u+timing.part_life[0],delay+timing.part_life[1],delay+timing.part_life[2]});
    if(visit>=end+2){out.phase=RecipientEffectPhase::Returned;return out;}
    out.phase=visit<end?RecipientEffectPhase::Visible:visit==end?RecipientEffectPhase::Draining:RecipientEffectPhase::Hidden;
    out.draw_enabled=visit<=end;
    out.delay=visit<=delay?u8(delay+1-visit):0;
    out.bound=visit<=delay?1:7;
    for(unsigned i=0;i<out.age.size();++i){
        if(!(out.bound&(1u<<i)))continue;
        const auto age=visit-(i?delay:1u);
        out.age[i]=u8(std::min(age,unsigned(timing.part_life[i])));
        if(age<timing.part_life[i])out.playing|=u8(1u<<i);
    }
    return out;
}
}
