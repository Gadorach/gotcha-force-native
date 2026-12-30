#pragma once
#include "engine/assets/battle_camera_follow.hpp"
#include "engine/gameplay/battle_camera_pose.hpp"
#include "engine/graphics/affine.hpp"
#include "engine/core/source_heading.hpp"
namespace gf {
struct BattleCameraFollowInput {
    BattleFirstCameraInput actor;std::array<f32,3> target50c{};f32 width668=0;
    bool target508_bound=false;u8 lock7c9=0;
};
struct BattleCameraFollowState {
    std::array<f32,3> eye{},target{},horizontal318{};
    f32 distance348=0,height350=0,scale354=0;std::array<s16,3> angles70{};
    u8 extended35e=0;
};
struct BattleCameraFollowPlan {
    BattleCameraFollowState state;std::array<f32,3> previous_eye{},previous_target{},height_probe_eye{},up{};
    Mat4 world114,view394;s16 actor5b0=0;
    f32 minimum=0,maximum=0,pitch_factor=0,pre_clamp_distance=0;
    bool direction_fallback=false,angle_fallback=false,pitch_clamped=false,radius_clamped=false;
};
struct BattleCameraTargetHeight {f32 height=0,target_y=0;};

// Ordinary group-0 FC2C height lane, with the actual entering view scale.
// No orbit angles, target ownership, projection, or floor result is inferred.
inline bool battle_camera_target_height(f32 configured,f32 scale,f32 old_height,f32 old_target,
                                        f32 root,f32 offset,BattleCameraTargetHeight* out){
    if(!out||scale<=0)return false;
    for(f32 x:{configured,scale,old_height,old_target,root,offset})
        if(!std::isfinite(x)||std::abs(x)>1e7f)return false;
    const f32 height=f32(std::fma(configured,scale,old_height)*.5f);
    const f32 target=f32(f32(offset+f32(height+f32(old_target+root)))*.5f);
    if(!std::isfinite(height)||!std::isfinite(target))return false;
    *out={height,target};return true;
}
namespace battle_camera_follow_detail {
using namespace source_intersection_detail;
inline bool normalize(Vec& v){const auto squared=dot(v,v);if(!std::isfinite(squared)||squared<=0)return false;const auto n=f32(std::sqrt(squared));for(auto& x:v)x=f32(x/n);return valid(v);}
inline bool fallback(Vec& v,s16 yaw){const f32 e=bits_to_f32(0x3a83126f);if(dot(v,v)>f32(e*e))return false;v={source_angle_sin(yaw),0,source_angle_cos(yaw)};return true;}
inline bool eye_from_orbit(BattleCameraFollowState& s){auto v=sub(s.horizontal318,s.target);if(!normalize(v))return false;v=scale(v,s.distance348);for(unsigned k=0;k<3;++k)s.eye[k]=f32(s.target[k]+v[k]);return valid(s.eye);}
inline bool contract_orbit(BattleCameraFollowState& s){
    auto v=sub(s.horizontal318,s.target);v[1]=0;if(!normalize(v))return false;v=scale(v,s.distance348);
    std::array<f32,3> desired{f32(s.target[0]+v[0]),std::fma(s.distance348,source_angle_tan(s.angles70[0]),s.target[1]),f32(s.target[2]+v[2])};
    for(unsigned k=0;k<3;++k)s.horizontal318[k]=f32(std::fma(3.f,s.horizontal318[k],desired[k])*.25f);
    return valid(s.horizontal318)&&eye_from_orbit(s);
}
}

struct BattleCameraMode4OrbitInput {
    std::array<f32,3> anchor{},projected_target{},previous_orbit{};
    f32 radius=0;
    u32 actor_flags=0;
    bool target_bound=false;
};
struct BattleCameraMode4Orbit {
    std::array<f32,3> orbit{},eye{};
};

namespace battle_camera_follow_detail {
inline bool blend_opponent_orbit(BattleCameraFollowState& state,const Vec& pivot,f32 weight){
    auto ray=sub(state.target,pivot);
    if(!normalize(ray))return false;
    ray=scale(ray,state.distance348);
    for(unsigned k=0;k<3;++k){
        const f32 desired=state.target[k]+ray[k];
        state.horizontal318[k]=std::fma(1.f-weight,state.horizontal318[k],f32(weight*desired));
    }
    return valid(state.horizontal318)&&eye_from_orbit(state);
}
}

// Bound-target low-radius D11C branch after FE60 projects the real opponent.
// Return the orbit and eye before 101C8 changes angles or clamps pitch.
inline bool battle_camera_mode4_orbit(const BattleCameraMode4OrbitInput& in,BattleCameraMode4Orbit* out){
    using namespace battle_camera_follow_detail;
    if(!out||!in.target_bound||(in.actor_flags&0x00100020u)||!std::isfinite(in.radius)||
       in.radius<=0||in.radius>1000.f||!valid(in.anchor)||!valid(in.projected_target)||!valid(in.previous_orbit))
        return false;
    BattleCameraFollowState state;
    state.target=in.anchor;state.horizontal318=in.previous_orbit;state.distance348=in.radius;
    if(!blend_opponent_orbit(state,in.projected_target,.25f))return false;
    *out={state.horizontal318,state.eye};return true;
}

struct BattleCameraMode4PivotInput {
    Mat4 previous_view;
    std::array<f32,3> opponent_point{};
    f32 upper=0,lower=0,radius=0;
    u8 roll=0;
    bool target_bound=false;
};
struct BattleCameraMode4Pivot {
    std::array<f32,3> correction{},world_point{};
    f32 depth=0;
};

// Ordinary, unrolled FE60 branch. The caller supplies the actual previous
// view, bound target point and selected vertical band. Nothing here chooses a
// viewport projection, reconstructs target ownership, or runs an angle clamp.
inline bool battle_camera_mode4_pivot(const BattleCameraMode4PivotInput& in,BattleCameraMode4Pivot* out){
    using namespace source_intersection_detail;
    if(!out||!in.target_bound||in.roll||!valid(in.opponent_point)||!std::isfinite(in.upper)||!std::isfinite(in.lower)||
       in.lower>in.upper||!std::isfinite(in.radius)||in.radius<=0||in.radius>26000.f)return false;
    Mat4 inverse;
    if(!mat4_inverse_affine(in.previous_view,&inverse))return false;
    Vec point;
    mat4_transform_point(in.previous_view,in.opponent_point.data(),point.data());
    constexpr f32 plane=bits_to_f32(0xBE4CCCCD);
    if(!valid(point)||point[2]>=0)return false;
    const f32 x=f32(f32(point[0]*plane)/point[2]);
    const f32 y=f32(f32(point[1]*plane)/point[2]);
    BattleCameraMode4Pivot next;
    next.correction={x,f32(y-std::clamp(y,in.lower,in.upper)),0.f};
    next.depth=f32(-f32(2.f*in.radius));
    const f32 span=f32(next.depth+plane);
    const Vec local{f32(f32(next.correction[0]*span)/plane),f32(f32(next.correction[1]*span)/plane),next.depth};
    if(!valid(next.correction)||!valid(local))return false;
    mat4_transform_point(inverse,local.data(),next.world_point.data());
    if(!valid(next.world_point))return false;
    *out=next;return true;
}

// The ordinary angle pass takes the horizontal radius from the blended orbit,
// then contracts that orbit if the opponent-relative pitch exceeds its band.
inline bool battle_camera_correct_angles(BattleCameraFollowState& state,const std::array<f32,3>& opponent,
                                         f32 width,f32* pitch_factor,bool* clamped,bool* used_fallback){
    using namespace battle_camera_follow_detail;
    auto ray=sub(state.target,state.horizontal318);
    const bool small=fallback(ray,state.angles70[1]);
    state.distance348=std::sqrt(f32(ray[0]*ray[0]+ray[2]*ray[2]));
    if(!source_heading_s16(-ray[1],state.distance348,&state.angles70[0])||
       !source_heading_s16(ray[0],ray[2],&state.angles70[1])||!std::isfinite(width)||width<=0)return false;
    const auto delta=sub(opponent,state.target);
    const auto squared=dot(delta,delta);
    if(!std::isfinite(squared)||squared<0)return false;
    const f32 factor=std::clamp(.3f*(1.5f*std::sqrt(squared)/width),.3f,1.f);
    const s16 limit=s16(12288.f*factor);
    const s16 old_pitch=state.angles70[0];
    state.angles70[0]=std::clamp<s16>(old_pitch,-limit,limit);
    *pitch_factor=factor;*clamped=old_pitch!=state.angles70[0];*used_fallback=small;
    return !*clamped||contract_orbit(state);
}

inline bool battle_camera_correct_radius(BattleCameraFollowState& state,f32 minimum,f32 maximum,bool* clamped){
    const auto radius=std::clamp(state.distance348,minimum,maximum);
    *clamped=radius!=state.distance348;
    state.distance348=radius;
    return !*clamped||battle_camera_follow_detail::contract_orbit(state);
}

//Numeric0C918→CB8C(0→2)→CDC0 first-follow slice. The native owner performs
//10664's actual source-floor query at height_probe_eye before committing.
inline bool battle_camera_first_follow(const BattleCameraFollowProfile& profile,const BattleCameraFollowInput& in,const BattleCameraFollowState& before,BattleCameraFollowPlan* out,std::string* error){
    if(out)*out={};
    auto fail=[&](const char* why){if(error)*error=std::string("camera first follow: ")+why;return false;};
    using namespace battle_camera_follow_detail;
    if(!out||!profile.ready()||in.actor.group582||in.actor.layout29>2||in.actor.split3d>1||in.target508_bound||in.lock7c9||before.extended35e||before.angles70[0]!=1536||before.angles70[2]||!valid(in.actor.actor_position)||!valid(in.target50c)||!valid(before.eye)||!valid(before.target)||!valid(before.horizontal318))return fail("fresh ordinary unbound-target camera branch required");
    for(f32 x:{in.actor.offset6d0,in.actor.scale_b4,in.width668,in.actor.values88c[0],in.actor.values88c[2],in.actor.values88c[3],before.distance348,before.height350})if(!std::isfinite(x)||std::abs(x)>1e7f)return fail("numeric operand domain");
    if(in.actor.scale_b4<=0||in.width668<=0||in.actor.values88c[2]<=0||in.actor.values88c[3]<in.actor.values88c[2])return fail("source radius/width bounds");
    BattleCameraFollowPlan p;p.state=before;p.previous_eye=before.eye;p.previous_target=before.target;auto& s=p.state;
    s.scale354=std::fma(.5f,f32(in.actor.scale_b4-1),1.f);
    BattleCameraTargetHeight height;
    if(!battle_camera_target_height(in.actor.values88c[0],s.scale354,s.height350,p.previous_target[1],
                                    in.actor.actor_position[1],in.actor.offset6d0,&height))return fail("ordinary camera target height");
    s.height350=height.height;s.target=in.actor.actor_position;s.target[1]=height.target_y;
    auto delta=sub(s.horizontal318,in.actor.actor_position);delta[1]=0;const auto separation=dot(delta,delta);
    p.minimum=f32(in.actor.values88c[2]*s.scale354);p.maximum=f32(in.actor.values88c[3]*s.scale354);
    if((in.actor.layout29==1&&!in.actor.split3d)||in.actor.layout29==2){p.minimum=f32(p.minimum*bits_to_f32(0x3fa66666));p.maximum=f32(p.maximum*bits_to_f32(0x3fa66666));}
    if(!std::isfinite(separation)||!std::isfinite(p.maximum)||p.maximum>1e7f||p.minimum<=0)return fail("derived radius domain");
    s.distance348=separation>f32(p.maximum*p.maximum)?p.maximum:separation<f32(p.minimum*p.minimum)?p.minimum:f32(std::sqrt(separation));s.extended35e=0;
    //CDC0: horizontal and vertical smoothing use different source divisors.
    s.angles70[0]=1536;delta=sub(s.horizontal318,s.target);delta[1]=0;p.direction_fallback=fallback(delta,s.angles70[1]);
    if(!p.direction_fallback&&!normalize(delta))return fail("horizontal direction normalization");
    delta=scale(delta,s.distance348);
    s.horizontal318[0]=f32(std::fma(4.f,s.horizontal318[0],f32(s.target[0]+delta[0]))/5.f);
    s.horizontal318[1]=f32(std::fma(9.f,s.horizontal318[1],std::fma(s.distance348,source_angle_tan(1536),s.target[1]))/10.f);
    s.horizontal318[2]=f32(std::fma(4.f,s.horizontal318[2],f32(s.target[2]+delta[2]))/5.f);
    if(!eye_from_orbit(s))return fail("source orbit normalization");
    //101C8 reads50C even with a null508 relationship.
    if(!battle_camera_correct_angles(s,in.target50c,in.width668,&p.pitch_factor,&p.pitch_clamped,&p.angle_fallback))
        return fail("source angle correction");
    p.actor5b0=std::bit_cast<s16>(u16(u32(std::bit_cast<u16>(s.angles70[1]))+0x8000u));
    //1063C/10664 observe this eye before FFFC's radius contraction.
    p.height_probe_eye=s.eye;p.pre_clamp_distance=s.distance348;
    if(!battle_camera_correct_radius(s,p.minimum,p.maximum,&p.radius_clamped))return fail("source radius clamp geometry");
    if(!valid(s.eye)||!valid(s.target)||!valid(s.horizontal318)||!battle_camera_pose_detail::basis(s.eye,s.target,&p.up,&p.world114,&p.view394,error))return fail("final source view basis");
    *out=p;if(error)error->clear();return true;
}
}
