#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include "engine/core/types.hpp"

namespace gf {

enum class NativePlacementShapeKind:u8 {Sphere=0,Capsule=2};
struct NativePlacementGeometry {
    std::array<f32,3> centre{};
    std::array<std::array<f32,3>,2> endpoints{};
    f32 broad_radius=0,radius=0;
    NativePlacementShapeKind kind=NativePlacementShapeKind::Sphere;
};
struct NativePlacementPublication {
    NativePlacementGeometry current;
    NativePlacementGeometry pair_inlet;
};

inline NativePlacementGeometry native_placement_sphere(const std::array<f32,3>& root,f32 radius){
    return {root,{root,root},radius,radius,NativePlacementShapeKind::Sphere};
}
inline NativePlacementGeometry native_placement_geometry(const std::array<f32,3>& previous,
                                                        const std::array<f32,3>& root,f32 radius,f32 threshold){
    auto shape=native_placement_sphere(root,radius);
    f64 squared=0;
    for(unsigned i=0;i<3;++i){
        const f64 d=f64(root[i])-previous[i];
        squared+=d*d;
    }
    const f32 travel=f32(std::sqrt(squared));
    if(travel>threshold){
        shape.kind=NativePlacementShapeKind::Capsule;
        shape.endpoints={previous,root};
        for(unsigned i=0;i<3;++i)shape.centre[i]=f32((f64(previous[i])+root[i])*.5);
        shape.broad_radius=radius+travel*.5f;
    }else shape.broad_radius=radius+travel;
    return shape;
}

namespace native_placement_detail {
// Earliest root of a*t*t+2*b*t+c, clipped to the supplied unit segment.
inline std::optional<f64> sphere_entry(f64 a,f64 b,f64 c){
    if(c<=0)return 0.;
    const auto disc=b*b-a*c;
    if(a<=0||b>=0||disc<0)return {};
    const f64 t=c/(-b+std::sqrt(disc)); // stable first root
    return t<=1?std::optional{t}:std::nullopt;
}
inline std::optional<f64> sphere_entry(const std::array<f32,3>& from,const std::array<f32,3>& step,
                                       const std::array<f32,3>& centre,f32 radius){
    f64 a=0,b=0,c=-f64(radius)*radius;
    for(unsigned i=0;i<3;++i){
        const f64 d=f64(from[i])-centre[i];
        a+=f64(step[i])*step[i];b+=d*step[i];c+=d*d;
    }
    return sphere_entry(a,b,c);
}
} // namespace native_placement_detail

inline std::optional<f32> native_placement_sphere_entry(const std::array<f32,3>& from,const std::array<f32,3>& step,
                                                       const std::array<f32,3>& centre,f32 radius){
    const auto t=native_placement_detail::sphere_entry(from,step,centre,radius);
    return t?std::optional{f32(*t)}:std::nullopt;
}

// A native first-contact query against frozen publication. Broad radius is
// descriptive here; it cannot widen a hit or replace the current endpoints.
inline std::optional<f32> native_placement_shape_entry(const std::array<f32,3>& from,const std::array<f32,3>& step,
                                                        const NativePlacementGeometry& target,f32 radius){
    const f32 reach=radius+target.radius;
    if(target.kind==NativePlacementShapeKind::Sphere)
        return native_placement_sphere_entry(from,step,target.centre,reach);
    using native_placement_detail::sphere_entry;
    const auto& start=target.endpoints[0];const auto& end=target.endpoints[1];
    std::optional<f64> first=sphere_entry(from,step,start,reach);
    const auto take=[&](std::optional<f64> t){if(t&&(!first||*t<*first))first=t;};
    take(sphere_entry(from,step,end,reach));
    // The side of the capsule is the infinite cylinder restricted to the
    // range between its caps. Clip in t before testing the perpendicular ray.
    std::array<f64,3> axis{},delta{};
    f64 length_sq=0,projection=0,slope=0;
    for(unsigned i=0;i<3;++i){
        axis[i]=f64(end[i])-start[i];delta[i]=f64(from[i])-start[i];
        length_sq+=axis[i]*axis[i];projection+=axis[i]*delta[i];slope+=axis[i]*step[i];
    }
    if(length_sq>0){
        f64 lo=0,hi=1;
        if(slope){
            const f64 a=-projection/slope,b=(length_sq-projection)/slope;
            lo=std::max(lo,std::min(a,b));hi=std::min(hi,std::max(a,b));
        }else if(projection<0||projection>length_sq)hi=-1;
        if(lo<=hi){
            const f64 start_u=projection/length_sq,rate=slope/length_sq;
            f64 a=0,b=0,c=-f64(reach)*reach;
            for(unsigned i=0;i<3;++i){
                const f64 velocity=f64(step[i])-axis[i]*rate;
                const f64 d=delta[i]-axis[i]*start_u+lo*velocity;
                const f64 span=(hi-lo)*velocity;
                a+=span*span;b+=d*span;c+=d*d;
            }
            if(auto t=sphere_entry(a,b,c))take(lo+(hi-lo)*(*t));
        }
    }
    return first?std::optional{f32(*first)}:std::nullopt;
}
} // namespace gf
