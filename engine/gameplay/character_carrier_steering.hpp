#pragma once
#include "engine/gameplay/character_carrier_flight.hpp"
#include "engine/graphics/source_intersection.hpp"

namespace gf {
struct CarrierNormalizationRefinement {
    f32 half_estimate=0,correction=0;
};
struct CarrierNormalizationSample {
    f32 squared=0,reciprocal=0;
    CarrierVec direction{};
};

// The normalization/length leaves sum the X/Z pair before Y. The paired
// dot for aim (below) uses X/Y first, even for similarly sized operands.
inline f32 character_carrier_norm_square(const CarrierVec& input){
    const auto x=f32(f64(input[0])*input[0]),y=f32(f64(input[1])*input[1]);
    return f32(f64(std::fma(input[2],input[2],x))+y);
}
// Exact downstream arithmetic when the source refinement is supplied.
// Without it, use a host sqrt approximation, not a hardware estimate.
inline std::optional<CarrierNormalizationSample> character_carrier_normalize(
    const CarrierVec& input,const std::optional<CarrierNormalizationRefinement>& refinement={}){
    if(!source_intersection_detail::valid(input))return {};
    const auto squared=character_carrier_norm_square(input);
    if(!(squared>0)||!std::isnormal(squared))return {};
    f32 reciprocal;
    if(refinement){
        if(!std::isnormal(refinement->half_estimate)||refinement->half_estimate<=0||
           !std::isnormal(refinement->correction)||refinement->correction<=0)return {};
        reciprocal=f32(f64(refinement->half_estimate)*refinement->correction);
    }else reciprocal=f32(1./std::sqrt(f64(squared)));
    if(!std::isnormal(reciprocal)||reciprocal<=0)return {};
    const auto direction=character_carrier_velocity(input,reciprocal);
    if(!source_intersection_detail::valid(direction))return {};
    return CarrierNormalizationSample{squared,reciprocal,direction};
}

struct CarrierSteeringInputs {
    f32 dot=0,cosine=0;
    CarrierVec axis{};
    bool fallback_axis=false;
};
// Only constructs numeric inputs for an already admitted refresh. `length`
// can be the source length or an approximation; neither route selects a target.
inline std::optional<CarrierSteeringInputs> character_carrier_steering_inputs(
    const CarrierVec& heading,const CarrierVec& delta,f32 length){
    using source_intersection_detail::valid;
    if(!valid(heading)||!valid(delta)||delta==CarrierVec{}||heading==CarrierVec{}||
       !std::isnormal(length)||length<=0)return {};
    const f32 paired=source_paired_dot(heading,delta);
    const f32 cosine=std::clamp(f32(f64(paired)/length),-1.f,1.f);
    const auto product=[](f32 a,f32 b){return f32(f64(a)*b);};
    CarrierVec axis{
        std::fma(heading[1],delta[2],-product(delta[1],heading[2])),
        -std::fma(heading[0],delta[2],-product(delta[0],heading[2])),
        -std::fma(heading[1],delta[0],-product(delta[1],heading[0])),
    };
    const bool fallback=source_intersection_detail::dot(axis,axis)<=0;
    if(fallback)axis={0,1,0};
    if(!valid(axis))return {};
    return CarrierSteeringInputs{paired,cosine,axis,fallback};
}
}
