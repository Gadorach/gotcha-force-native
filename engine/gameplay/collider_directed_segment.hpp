#pragma once
#include "engine/graphics/source_intersection.hpp"

namespace gf::collider_segment_detail {
using namespace source_intersection_detail;
inline Vec add(const Vec& a,const Vec& b){Vec out;for(unsigned i=0;i<3;++i)out[i]=f32(a[i]+b[i]);return out;}
inline f32 length(const Vec& v){return f32(std::sqrt(f64(dot(v,v))));}
struct Segment {Vec start,end,delta,reverse,normal,negative;};

// The nonparallel closest-points path, including last-qualifying projection,
// ordered endpoint reprojections, and the small-separation nudge.
inline bool closest_nonparallel(const Segment& a,const Segment& b,Vec* pa,Vec* pb,bool* nudged){
    auto normal=cross(a.delta,b.delta);const auto square=dot(normal,normal);
    if(!std::isfinite(square)||square<=0)return false;
    normal=scale(normal,f32(1/length(normal)));f32 separation=dot(sub(a.start,b.start),normal);
    if(std::abs(separation)<bits_to_f32(0x3a83126f))separation=0;
    const auto offset=scale(normal,separation),delta=sub(add(b.start,offset),a.start);
    const f32 d1=f32(f32(b.delta[0]*a.delta[1])-f32(b.delta[1]*a.delta[0]));
    const f32 d2=f32(f32(b.delta[0]*a.delta[2])-f32(b.delta[2]*a.delta[0]));
    const f32 d3=f32(f32(b.delta[2]*a.delta[1])-f32(b.delta[1]*a.delta[2]));
    unsigned choice=0;const f32 threshold=bits_to_f32(0x3c23d70a);
    if(std::abs(d1)>threshold)choice=1;
    if(std::abs(d2)>threshold)choice=2;
    if(std::abs(d3)>threshold)choice=3;
    bool clamped=false;
    if(!choice){*pa=a.start;*pb=b.start;clamped=true;}
    else{
        const f32 numerator=choice==1?f32(f32(a.delta[0]*delta[1])-f32(a.delta[1]*delta[0])):choice==2?f32(f32(a.delta[0]*delta[2])-f32(a.delta[2]*delta[0])):f32(f32(a.delta[2]*delta[1])-f32(a.delta[1]*delta[2]));
        const f32 t=f32(numerator/(choice==1?d1:choice==2?d2:d3));if(!std::isfinite(t))return false;
        *pb=add(b.start,scale(b.delta,t));*pa=add(*pb,offset);
        if(dot(sub(*pa,a.start),a.delta)<0){*pa=a.start;clamped=true;}
        if(dot(sub(*pa,a.end),a.reverse)<0){*pa=a.end;clamped=true;}
        if(dot(sub(*pb,b.start),b.delta)<0){*pb=b.start;clamped=true;}
        if(dot(sub(*pb,b.end),b.reverse)<0){*pb=b.end;clamped=true;}
    }
    if(clamped){
        auto candidate=add(*pa,scale(a.normal,dot(sub(*pb,*pa),a.normal)));
        if(dot(sub(candidate,a.start),a.delta)>0&&dot(sub(candidate,a.end),a.reverse)>0)*pa=candidate;
        candidate=add(*pb,scale(b.normal,dot(sub(*pa,*pb),b.normal)));
        if(dot(sub(candidate,b.start),b.delta)>0&&dot(sub(candidate,b.end),b.reverse)>0)*pb=candidate;
    }
    *nudged=length(sub(*pa,*pb))<bits_to_f32(0x3a83126f);
    if(*nudged)(*pa)[0]=f32((*pa)[0]+2);
    return valid(*pa)&&valid(*pb);
}
}
