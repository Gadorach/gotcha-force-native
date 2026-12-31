#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/core/source_heading.hpp"
#include "engine/graphics/source_basis.hpp"

namespace gf {
// Unit-rate, upright actor subset. 80066A30 advances body yaw from the
// actor root. 8006E1D0 reads the preceding joint origin for pitch. Its
// signed change is capped in both directions (8006E2E0..8006E324).
struct BorgJointAimState {
    s16 yaw=0,pitch=0,bearing=0;
    bool yaw_aligned=false;
    using Point=std::array<f32,3>;

    static s16 approach(s16 old,int goal,u16 step){
        const int delta=source_heading_wrap(goal-int(old));
        return source_heading_wrap(int(old)+std::clamp(delta,-int(step),int(step)));
    }

    bool advance(const BorgShotAim& spec,bool aiming,const Point& root,
                 const Point* joint,const Point* target,bool yaw_only=false){
        const auto damped=s16(f32(pitch)*spec.damping);
        if(!aiming){pitch=damped;return true;}
        if(!target){
            // The missing-target branch applies its own .9 after the wrapper.
            bearing=yaw;
            yaw_aligned=true; // 8006660C clears the remaining yaw on loss.
            if(!yaw_only)pitch=s16(f32(damped)*.9f);
            return true;
        }
        const auto toward=source_intersection_detail::sub(*target,root);
        s16 heading=0,elevation=0;
        if(!source_heading_s16(toward[0],toward[2],&heading))return false;
        bearing=heading;
        yaw_aligned=std::abs(int(source_heading_wrap(int(heading)-yaw)))<=spec.turn;
        if(yaw_only){yaw=approach(yaw,heading,spec.turn);return true;}
        if(!joint)return false;
        auto offset=source_intersection_detail::sub(*target,*joint);
        const auto vertical=offset[1];offset[1]=0;
        if(!source_heading_s16(vertical,source_basis_detail::length(offset),&elevation))return false;
        yaw=approach(yaw,heading,spec.turn);
        pitch=approach(damped,std::clamp(-int(elevation),-16384,16384),spec.turn);
        return true;
    }
};
using BorgShotAimState=BorgJointAimState;
} // namespace gf
