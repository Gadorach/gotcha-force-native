#pragma once
#include <array>
#include <cmath>
#include <span>
#include "engine/core/types.hpp"

namespace gf {
struct BattleLandingPoseHeights {
    f32 root_y=0,bone_one_y=0,body_probe_y=0;
    f32 centre_allowance=0,foot_clearance=0,weight=0;
};
struct BattleFlatLandingPlane {
    bool selected=false;
    f32 height=0;
    std::array<f32,3> normal{};
    bool attached=false,callback_pending=false,probe_disabled=false;
};
enum class BattleFlatLandingResult:u8 {Invalid,Unsupported,AbovePlane,Separating,Candidate};

namespace battle_flat_landing_detail {
inline bool height(f32 v){return std::isfinite(v)&&std::abs(v)<=1e5f;}
inline bool point(const std::array<f32,3>& p){return height(p[0])&&height(p[1])&&height(p[2]);}
} // namespace battle_flat_landing_detail

// Only the joint-driven, nonnegative collider-offset recipe. Pass world
// joint heights from the chosen pose, an independently supplied current
// root, and the exact foot set. No rig lookup, sampling or root edit.
inline bool battle_pose_landing_offset(const BattleLandingPoseHeights& p,std::span<const f32> foot_y,f32* out){
    using battle_flat_landing_detail::height;
    if(!out||foot_y.empty()||foot_y.size()>4||!height(p.root_y)||!height(p.bone_one_y)||!height(p.body_probe_y)||
       !height(p.centre_allowance)||p.centre_allowance<0||!height(p.foot_clearance)||p.foot_clearance<0||
       !std::isfinite(p.weight)||p.weight<0||p.weight>1)return false;
    const f32 centre=std::fma(-.5f,p.centre_allowance,p.bone_one_y);
    const f32 relative_probe=f32(p.body_probe_y-p.root_y);
    const f32 probe=std::fma(.5f,relative_probe,p.root_y);
    f32 lowest=probe<centre?probe:centre;
    for(const auto foot:foot_y){
        if(!height(foot))return false;
        const f32 y=f32(foot-p.foot_clearance);
        if(y<lowest)lowest=y;
    }
    const f32 relative=f32(lowest-p.root_y),gain=f32(.7f*p.weight);
    const f32 offset=f32(relative*gain);
    const f32 clamped=offset<0?0.f:offset;
    if(!height(clamped))return false;
    *out=clamped;
    return true;
}

// An already selected flat, unattached, callback-free floor only. This
// answers height and approach against that plane, not which plane to use,
// movement admission, velocity, grounding, a support lease, or recovery.
// Non-candidates leave the destination untouched.
inline BattleFlatLandingResult battle_flat_landing_candidate(const std::array<f32,3>& attempted,
                                                              const std::array<f32,3>& previous,
                                                              f32 collider_offset,const BattleFlatLandingPlane& plane,
                                                              std::array<f32,3>* out){
    using namespace battle_flat_landing_detail;
    using Result=BattleFlatLandingResult;
    if(!out||!point(attempted)||!point(previous)||!height(plane.height)||!point(plane.normal)||
       !height(collider_offset)||collider_offset<0)return Result::Invalid;
    if(!plane.selected||plane.attached||plane.callback_pending||plane.probe_disabled||
       plane.normal!=std::array<f32,3>{0,1,0})return Result::Unsupported;
    const f32 collider_y=f32(attempted[1]+collider_offset);
    if(collider_y>plane.height)return Result::AbovePlane;
    const f32 dx=f32(attempted[0]-previous[0]),dy=f32(attempted[1]-previous[1]),dz=f32(attempted[2]-previous[2]);
    const f32 xx=f32(dx*dx),yy=f32(dy*dy),zz=f32(dz*dz);
    // Keep the separate rounded products and additions at the cutoff.
    const f32 xy=std::fma(1.f,xx,yy),length2=std::fma(1.f,zz,xy);
    // Against +Y, only the sign of the nondegenerate normalized
    // displacement is needed. Don't generalize subnormal normalization.
    if(length2>bits_to_f32(0x2edbe6feu)){
        if(std::fpclassify(dy)==FP_SUBNORMAL)return Result::Unsupported;
        if(dy>0)return Result::Separating;
    }
    const f32 root_y=f32(plane.height-collider_offset);
    if(!height(root_y))return Result::Invalid;
    *out={attempted[0],root_y,attempted[2]};
    return Result::Candidate;
}
} // namespace gf
