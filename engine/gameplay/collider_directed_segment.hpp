#pragma once
#include "engine/graphics/source_intersection.hpp"

namespace gf::collider_segment_detail {
using namespace source_intersection_detail;
inline Vec add(const Vec& a,const Vec& b){Vec out;for(unsigned i=0;i<3;++i)out[i]=f32(a[i]+b[i]);return out;}
inline f32 length(const Vec& v){return f32(std::sqrt(f64(dot(v,v))));}
struct Segment {Vec start,end,delta,reverse,normal,negative;};

// 38B34, shared by visibility and the shape-3 perimeter queries.
inline bool segment(Vec start,Vec end,Segment* out){
    if(!out||!valid(start)||!valid(end))return false;
    if(start==end)end[1]=f32(end[1]+1);
    Segment next;next.start=start;next.end=end;next.delta=sub(end,start);next.reverse=sub(start,end);
    const auto n=length(next.delta);if(!(n>0)||!std::isfinite(n))return false;
    next.normal=scale(next.delta,f32(1/n));next.negative=scale(next.reverse,f32(1/n));*out=next;return true;
}

inline bool finish_closest(Vec* pa,Vec* pb,bool* nudged){
    *nudged=length(sub(*pa,*pb))<bits_to_f32(0x3a83126f);
    if(*nudged)(*pa)[0]=f32((*pa)[0]+2);
    return valid(*pa)&&valid(*pb);
}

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
    return finish_closest(pa,pb,nudged);
}

// 38C00 for complete, nondegenerate segments. Only callers with a
// qualified parallel path should use this wider operation. The four
// projections are relative to the first segment, in endpoint order.
inline bool closest_directed(const Segment& a,const Segment& b,Vec* pa,Vec* pb,bool* nudged){
    const auto n=cross(a.delta,b.delta);
    const auto square=dot(n,n);
    if(!std::isfinite(square))return false;
    if(square>0)return closest_nonparallel(a,b,pa,pb,nudged);
    const auto ss=sub(b.start,a.start),es=sub(b.end,a.start);
    const auto se=sub(b.start,a.end),ee=sub(b.end,a.end);
    const f32 s0=source_paired_dot(ss,a.normal),s1=source_paired_dot(es,a.normal);
    const f32 e0=source_paired_dot(se,a.negative),e1=source_paired_dot(ee,a.negative);
    const unsigned mask=(s0>=0?8:0)|(s1>=0?4:0)|(e0>=0?2:0)|(e1>=0?1:0);
    auto along=[](const Vec& origin,const Vec& axis,f32 t){return add(origin,scale(axis,t));};
    auto project=[&](const Vec& p,const Segment& s){
        return along(s.start,s.normal,source_paired_dot(sub(p,s.start),s.normal));
    };
    switch(mask){
    case 3:
        *pa=a.start;*pb=dot(ss,ss)<=dot(es,es)?b.start:b.end;break;
    case 12:
        *pa=a.end;*pb=dot(se,se)<=dot(ee,ee)?b.start:b.end;break;
    case 6:case 9:
        // 393E0 and 392BC advance half a unit along the normalized
        // direction. Multiplying the full delta would change the point.
        *pa=along(a.start,a.normal,.5f);*pb=project(*pa,b);break;
    case 15:
        *pb=along(b.start,b.normal,.5f);*pa=project(*pb,a);break;
    case 7:case 11:case 13:case 14:{
        const bool from_start=mask==7||mask==11;
        const bool from_b_start=mask==11||mask==14;
        const f32 half=.5f*(from_start?(from_b_start?s0:s1):(from_b_start?e0:e1));
        *pa=from_start?along(a.start,a.normal,half):along(a.end,a.negative,half);
        *pb=from_b_start?along(b.start,b.normal,half):along(b.end,b.negative,half);
        break;
    }
    // A complete first axis cannot place one endpoint strictly outside
    // both ends. Do not infer a contact from incomplete source vectors.
    default:return false;
    }
    return finish_closest(pa,pb,nudged);
}
}
