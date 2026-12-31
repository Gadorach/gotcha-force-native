#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/startup_landing.hpp"

namespace gf {
struct BattleGroundPulse {
    StartupLandingState state{};
    u8 owner=0;
    bool advance(const BorgGroundPulse& profile,f32 owner_delta){
        StartupLandingState next;
        if(!startup_landing_detail::step({profile.entries},owner_delta,state,&next,nullptr))return false;
        state=next;return true;
    }
};
// Native cosmetic budget. Exhausting it cannot consume attack or impact slots.
struct BattleGroundPulses {
    static constexpr unsigned capacity=8;
    static constexpr u8 queue_mask=36; // 800B2CE4
    std::array<BattleGroundPulse,capacity> slots{};
    bool request(u8 owner,const BorgGroundPulse& profile,const std::array<f32,3>& anchor,f32 floor,
                 f32 size,std::optional<s16> dash_yaw){
        if(!profile.valid())return false;
        for(auto& slot:slots)if(!slot.state.allocated){
            StartupLandingRequest input;
            input.kind=dash_yaw?0:2;input.yaw5ae=dash_yaw.value_or(0);
            input.anchor=anchor;input.height668=size*profile.height;input.factor=size*profile.factor;
            StartupLandingState state;
            if(!startup_landing_detail::construct({profile.entries},floor,input,&state,nullptr))return false;
            slot={state,owner};return true;
        }
        return false;
    }
};
}
