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
struct CarrierTurnSample {
    f32 radians=0;
    CarrierVec direction{};
};

// A bounded turn from a supplied unit heading, paired cross axis and
// clamped cosine. This is not a target solver or a reproduction of the
// original reciprocal-square-root and rotation-matrix estimator.
inline std::optional<CarrierTurnSample> character_carrier_turn(
    const CarrierVec& heading,const CarrierVec& axis,f32 cosine,f32 cap_degrees){
    const f64 heading_length=std::hypot(f64(heading[0]),f64(heading[1]),f64(heading[2]));
    const f64 axis_length=std::hypot(f64(axis[0]),f64(axis[1]),f64(axis[2]));
    if(!std::isfinite(heading_length)||std::abs(heading_length-1.)>.001||!std::isfinite(axis_length)||
       axis_length==0||!std::isfinite(cosine)||cosine< -1||cosine>1||
       !std::isfinite(cap_degrees)||cap_degrees<0||cap_degrees>180)return {};
    constexpr f32 radians_per_degree=0x1.1df46ap-6f;
    const auto angle=std::min(f32(std::acos(f64(cosine))),f32(f64(cap_degrees)*radians_per_degree));
    std::array<f64,3> a;
    f64 parallel=0;
    for(unsigned i=0;i<3;++i){a[i]=f64(axis[i])/axis_length;parallel+=a[i]*heading[i];}
    const f64 c=std::cos(f64(angle)),s=std::sin(f64(angle));
    CarrierTurnSample sample;
    sample.radians=angle;
    for(unsigned i=0;i<3;++i){
        const auto j=(i+1)%3,k=(i+2)%3;
        sample.direction[i]=f32(c*heading[i]+s*(a[j]*heading[k]-a[k]*heading[j])+(1.-c)*parallel*a[i]);
    }
    return sample;
}

struct CarrierContactShift {
    CarrierVec delta{},sweep_end{},root{},centre{};
};
// Arithmetic after the pair solver selects a contact point. The solver,
// animation update and any damage or retirement remain separate owners.
inline CarrierContactShift character_carrier_contact_shift(
    const CarrierVec& selected,const CarrierVec& end,const CarrierVec& root,const CarrierVec& centre){
    CarrierContactShift out;
    for(unsigned i=0;i<3;++i)out.delta[i]=f32(f64(selected[i])-end[i]);
    out.sweep_end=character_carrier_endpoint(end,out.delta);
    out.root=character_carrier_endpoint(root,out.delta);
    out.centre=character_carrier_endpoint(centre,character_carrier_velocity(out.delta,.5f));
    return out;
}
} // namespace gf
