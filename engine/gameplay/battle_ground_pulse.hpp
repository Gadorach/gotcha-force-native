#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/startup_landing.hpp"
#include "engine/gameplay/source_byte_rng.hpp"
#include "engine/graphics/source_intersection.hpp"

namespace gf {
struct BattleGroundPulse {
    StartupLandingState state{};
    u8 owner=0;
    bool advance(const BorgGroundPulse& profile,f32 owner_delta){
        StartupLandingState next;
        if(!startup_landing_detail::step({profile.artwork()},owner_delta,state,&next,nullptr))return false;
        state=next;return true;
    }
};
// 800B22F4: this mark belongs to the travelling parent. The gate writes
// before allocation, even when the cosmetic pool has no available slot.
struct BattleGroundTrail {
    std::array<f32,3> position800{};
    f32 elapsed80c=0;
    void reset_timer(){elapsed80c=0;}
    bool visit(const BorgGroundTrail& rule,const std::array<f32,3>& point,f32 scale,f32 owner_delta){
        if(!rule.valid()||!stage_ground_detail::vector(point)||!stage_ground_detail::vector(position800)||
           !(scale>0&&scale<=1e4f)||!(owner_delta>=0&&owner_delta<=8192)||!(elapsed80c>=0&&elapsed80c<=8312))return false;
        const bool emit=!elapsed80c||elapsed80c>=rule.interval||
            f32(std::sqrt(f64(source_paired_squared_distance(point,position800))))>=rule.distance*scale;
        if(emit){position800=point;elapsed80c=0;}
        elapsed80c+=owner_delta;
        return emit;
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
            if(!startup_landing_detail::construct({profile.artwork()},floor,input,&state,nullptr))return false;
            slot={state,owner};return true;
        }
        return false;
    }
    // 800B2924: consume one byte on construction, including a later floor
    // rejection. Random yaw rotates the art only. Placement uses parent +5AE.
    template<class Floor>
    bool request_trail(u8 owner,const BorgGroundPulse& profile,const std::array<f32,3>& parent,
                       f32 size,s16 travel,SourceByteRngState& stream,Floor floor){
        if(!profile.trail||!profile.valid()||!stage_ground_detail::vector(parent)||!(size>0&&size<=1e3f))return false;
        for(auto& slot:slots)if(!slot.state.allocated){
            StartupLandingRequest input;
            input.kind=1;input.height668=size*profile.height;input.factor=size*profile.factor;
            const auto rotation=mat4_rotation_y(f32(travel)*bits_to_f32(0x38c90fdb));
            const auto offset=profile.trail->offset*input.factor;
            for(unsigned k=0;k<3;++k)input.anchor[k]=parent[k]+offset*rotation.at(k,2);
            if(!stage_ground_detail::vector(input.anchor))return false;
            auto next=stream;
            input.yaw5ae=std::bit_cast<s16>(u16(source_byte_rng_step(next)<<8));
            StartupLandingState state;
            if(!startup_landing_detail::construct({profile.artwork()},floor(input.anchor),input,&state,nullptr))return false;
            stream=next;slot={state,owner};return true;
        }
        return false;
    }
};
}
