#pragma once
#include "engine/gameplay/collider_directed_segment.hpp"
#include "engine/graphics/source_basis.hpp"

namespace gf::collider_segment_detail {
enum class PairRoute:u8 {SphereCrossing,SphereRejected,SphereProjection,CapsuleClosest};
struct PairPoint {
    PairRoute route=PairRoute::SphereRejected;
    bool hit=false,nudged=false;
    u8 ray_mask=255;
    Vec point{},axis_point{},other_axis_point{};
};

inline bool valid_segment(const Segment& s){
    return valid(s.start)&&valid(s.end)&&valid(s.delta)&&valid(s.reverse)&&valid(s.normal)&&valid(s.negative)&&
           s.start!=s.end&&dot(s.delta,s.delta)>0&&dot(s.reverse,s.reverse)>0&&
           dot(s.normal,s.normal)>0&&dot(s.negative,s.negative)>0;
}
inline bool valid_radius(f32 r){return std::isfinite(r)&&r>=0&&r<=1e7f;}

// Sphere/capsule admission and contact point only. The centreline first
// tests the sphere radius alone, and only one on-segment root preempts the
// fallback. The fallback uses a strict combined-radius test.
inline bool sphere_pair(const Segment& sweep,f32 core,const Vec& centre,f32 radius,PairPoint* out){
    if(!out||!valid_segment(sweep)||!valid(centre)||!valid_radius(core)||!valid_radius(radius))return false;
    PairPoint next;
    const auto m=sub(sweep.start,centre);
    // 39564 solves in distance along +30, not a fraction of +18.
    const auto& axis=sweep.normal;
    const f32 a=dot(axis,axis),b=f32(2.f*dot(axis,m));
    const f32 c=f32(dot(m,m)-f32(radius*radius));
    const f32 discriminant=f32(f32(b*b)-f32(f32(4.f*a)*c));
    if(!std::isfinite(discriminant))return false;
    if(discriminant>=0){
        const f32 root=f32(std::sqrt(f64(discriminant))),denom=f32(2.f*a);
        const auto plus=scale(axis,f32(f32(-b+root)/denom));
        const auto minus=scale(axis,f32(f32(-b-root)/denom));
        const auto p=add(sweep.start,plus),q=add(sweep.start,minus);
        if(!valid(p)||!valid(q))return false;
        next.ray_mask=u8((source_paired_dot(plus,axis)<0?1:0)|(source_paired_dot(sub(p,sweep.end),sweep.negative)<0?2:0)|
            (source_paired_dot(minus,axis)<0?4:0)|(source_paired_dot(sub(q,sweep.end),sweep.negative)<0?8:0));
        if(next.ray_mask==1||next.ray_mask==2||next.ray_mask==4||next.ray_mask==8){
            next.route=PairRoute::SphereCrossing;next.hit=true;next.point=next.ray_mask<4?q:p;
            *out=next;return true;
        }
    }
    const f32 from_start=dot(sub(centre,sweep.start),sweep.normal);
    const f32 from_end=dot(sub(centre,sweep.end),sweep.negative);
    if(from_start<0&&from_end<0){*out=next;return true;}
    next.route=PairRoute::SphereProjection;
    next.axis_point=from_start<0?sweep.start:from_end<0?sweep.end:add(sweep.end,scale(sweep.negative,from_end));
    auto direction=sub(next.axis_point,centre);
    const f32 distance=length(direction);
    if(!valid(next.axis_point)||!std::isfinite(distance))return false;
    if(distance<f32(radius+core)){
        next.hit=true;next.point=next.axis_point;
        if(distance>0){
            if(!source_basis_detail::normalize(&direction))return false;
            next.point=add(centre,scale(direction,radius));
        }
        if(!valid(next.point))return false;
    }
    *out=next;return true;
}

// 31E50 uses the receiver surface toward the closest attack point.
// Existing carrier consumers admit only the sampled nonparallel route.
enum class CapsuleDomain:u8 {Nonparallel,CompleteAxes};
inline bool capsule_pair(const Segment& sweep,f32 core,const Segment& target,f32 radius,PairPoint* out,
                         CapsuleDomain domain=CapsuleDomain::Nonparallel){
    if(!out||!valid_segment(sweep)||!valid_segment(target)||!valid_radius(core)||!valid_radius(radius))return false;
    PairPoint next;
    next.route=PairRoute::CapsuleClosest;
    const auto closest=domain==CapsuleDomain::CompleteAxes?closest_directed:closest_nonparallel;
    if(!closest(sweep,target,&next.axis_point,&next.other_axis_point,&next.nudged))return false;
    auto direction=sub(next.axis_point,next.other_axis_point);
    const f32 distance=length(direction);
    if(!std::isfinite(distance))return false;
    if(distance<=f32(core+radius)){
        if(!source_basis_detail::normalize(&direction))return false;
        next.hit=true;next.point=add(next.other_axis_point,scale(direction,radius));
        if(!valid(next.point))return false;
    }
    *out=next;return true;
}
}
