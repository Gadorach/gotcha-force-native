#pragma once
#include <bit>
#include "engine/assets/borg_gameplay_profile.hpp"

namespace gf {
struct NativePlacementFlight {
    std::array<f32,3> direction{};
    f32 speed=0,anchor_y=0,minimum_anchor_y=0;
    u16 phase=0;
    bool bobbing=false;
};
enum class NativePlacementFlightStep:u8 {Advanced,Stopped,FloorUnavailable};
struct NativePlacementFlightResult {
    std::array<f32,3> end{};
    NativePlacementFlightStep step=NativePlacementFlightStep::Advanced;
};

inline f32 native_placement_phase_sine(u16 phase){
    constexpr f32 radians_per_unit=0x1.921fb6p-14f;
    const f32 angle=f32(std::bit_cast<s16>(phase))*radians_per_unit;
    return f32(std::sin(f64(angle)));
}

// Flight computes an endpoint, not a committed transform or a contact shape.
// The shared projectile pass still owns clipping, hit, and retirement.
template<class Floor> NativePlacementFlightResult native_step_placement_flight(
    const BorgPlacementFlight& spec,NativePlacementFlight& state,const std::array<f32,3>& from,Floor floor){
    NativePlacementFlightResult next{from};
    if(state.bobbing){
        state.phase=u16(unsigned(state.phase)+spec.phase_step);
        next.end[1]=std::fma(spec.amplitude,native_placement_phase_sine(state.phase),state.anchor_y);
        // Use the old anchor for the output, then adjust the saved anchor.
        if(state.anchor_y>state.minimum_anchor_y)state.anchor_y-=spec.anchor_fall;
        return next;
    }
    const f32 speed=state.speed-spec.deceleration;
    if(speed>0){
        state.speed=speed;
        for(unsigned k=0;k<3;++k){
            // Round the product before adding it. Do not contract to a FMA.
            const f32 delta=f32(f64(state.direction[k])*speed);
            next.end[k]=f32(f64(from[k])+delta);
        }
        return next;
    }
    const auto height=floor(from);
    if(!height||!std::isfinite(*height)||std::abs(*height)>20000){
        next.step=NativePlacementFlightStep::FloorUnavailable;
        return next; // no speed, phase or anchor commit
    }
    state.speed=0;
    state.phase=spec.initial_phase;
    state.anchor_y=std::fma(-spec.amplitude,native_placement_phase_sine(state.phase),from[1]);
    state.minimum_anchor_y=*height+spec.floor_margin;
    state.bobbing=true;
    next.step=NativePlacementFlightStep::Stopped;
    return next; // the first vertical displacement is the next visit
}
} // namespace gf
