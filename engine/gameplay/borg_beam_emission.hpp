#pragma once
#include "engine/gameplay/character_pose.hpp"

namespace gf {
struct BorgBeamSocket {
    u8 joint=0,group=0;
    std::array<f32,3> offset{};
    f32 warmup_divisor=0,emission_divisor=0,near_z=0,length=0;
};

struct BorgBeamEndpoints {
    std::array<f32,3> near_point{},far_point{};
    f32 scale=0,shape_scale=0;
    u8 group=0;
    bool request=false,closing=false;
};

// Type 71, normal update with a live owner. The caller owns admission,
// validates the owner on each visit and supplies its current logical pose.
// This stops at the handoff to the closing phase. No stock, damage or FX.
class BorgBeamEmission {
public:
    bool begin(const BorgBeamSocket& row){
        if(active_||row.joint>=32||row.group>=32||
           !positive(row.warmup_divisor)||!positive(row.emission_divisor)||
           !positive(row.near_z)||!positive(row.length)||
           !character_pose_detail::finite(row.near_z+row.length))return false;
        for(auto v:row.offset)if(!character_pose_detail::finite(v))return false;
        row_=row;active_=true;emitting_=false;clock_=0;
        return true;
    }
    bool visit(u8 gate,f32 owner_scale,const CharacterWorldPose& pose,BorgBeamEndpoints* out){
        if(!active_||!out||gate>2||!positive(owner_scale)||row_.joint>=pose.matrices.size())return false;
        const auto& joint=pose.matrices[row_.joint];
        if(!character_pose_detail::matrix(joint))return false;
        // 800EC4A4 advances before dispatch. 800EC50C resets the clock
        // on transition and cannot emit until the following visit.
        const f32 clock=clock_+1.f;
        BorgBeamEndpoints next;
        if(!emitting_){
            next.scale=gate?0.f:std::min(1.f,clock/row_.warmup_divisor);
            emitting_=gate!=0;
            clock_=emitting_?0.f:clock;
            *out=next;
            return true;
        }
        // 800EC60C still requests a segment on the gate-2 visit. The
        // display's axial roll is absent from both endpoint transforms.
        next.scale=std::min(1.f,clock/row_.emission_divisor);
        next.shape_scale=owner_scale*next.scale;
        if(!positive(next.shape_scale))return false;
        const f32 scale[]{next.scale,next.scale,next.scale};
        const auto socket=mat4_multiply(joint,mat4_translation(row_.offset.data()));
        const auto basis=mat4_multiply(socket,mat4_scale(scale));
        f32 point[]{0,0,row_.near_z};
        mat4_transform_point(basis,point,next.near_point.data());
        point[2]+=row_.length;
        mat4_transform_point(basis,point,next.far_point.data());
        for(unsigned i=0;i<3;++i)
            if(!character_pose_detail::finite(next.near_point[i])||
               !character_pose_detail::finite(next.far_point[i]))return false;
        next.group=row_.group;next.request=true;next.closing=gate==2;
        active_=!next.closing;clock_=next.closing?0.f:clock;
        *out=next;
        return true;
    }
private:
    static bool positive(f32 v){return v>0&&character_pose_detail::finite(v);}
    BorgBeamSocket row_{};
    f32 clock_=0;
    bool active_=false,emitting_=false;
};
} // namespace gf
