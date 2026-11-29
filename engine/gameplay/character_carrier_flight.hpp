#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <optional>
#include "engine/core/types.hpp"

namespace gf {
using CarrierVec=std::array<f32,3>;
using CarrierJointMatrix=std::array<f32,12>; // three rows, fourth column is translation

// Match the source pairwise matrix-point evaluation. The first products
// round independently, then each pair fuses its second product, then sums.
inline CarrierVec character_carrier_socket_point(const CarrierJointMatrix& m,const CarrierVec& point){
    CarrierVec result;
    for(unsigned i=0;i<3;++i){
        const auto* row=m.data()+i*4;
        const f32 x=f32(f64(row[0])*point[0]),y=f32(f64(row[1])*point[1]);
        const auto first=std::fma(row[2],point[2],x),second=f32(f64(row[3])+y);
        result[i]=f32(f64(first)+second);
    }
    return result;
}

// Applied before motion on an admitted flight visit, not on allocation.
// No targeting, stage, lifetime or contact authority lives in this helper.
inline std::optional<f32> character_carrier_ramp(f32 current,f32 maximum,f32 gain){
    const auto valid=[](f32 n){return std::isfinite(n)&&n>=0&&n<=140;};
    if(!valid(current)||!valid(maximum)||!valid(gain))return {};
    return current<maximum?std::min(maximum,f32(f64(current)+gain)):current;
}
inline CarrierVec character_carrier_velocity(const CarrierVec& direction,f32 speed){
    CarrierVec result;
    for(unsigned i=0;i<3;++i)result[i]=f32(f64(direction[i])*speed);
    return result;
}
inline CarrierVec character_carrier_endpoint(const CarrierVec& position,const CarrierVec& displacement){
    CarrierVec result;
    for(unsigned i=0;i<3;++i)result[i]=f32(f64(position[i])+displacement[i]);
    return result;
}
} // namespace gf
