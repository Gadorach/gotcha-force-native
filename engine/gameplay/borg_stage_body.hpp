#pragma once
// Capsule bd0c600: battle/battle_unit/limits.rs and battle/stage_limits.
// Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/character_pose.hpp"
#include "engine/gameplay/collider_plane_shape.hpp"
#include "engine/gameplay/stage_body_contact.hpp"
#include "engine/gameplay/stage_ground_post_solid_floor.hpp"

namespace gf {
struct BorgStageSpheres {
    using Point=std::array<f32,3>;
    std::array<StageBodySphere,kBorgWallSpheres> spheres{};
    unsigned count=0;

    bool sample(const BorgGameplayProfile& profile,const Point& feet,const Point& last_feet,
                const CharacterWorldPose& pose,const CharacterWorldPose* previous){
        if(!profile.stage_body||profile.wall_spheres.size()>spheres.size()||count)return false;
        const auto sole=feet[1]+profile.stage_body->sole;
        // 80089AEC visits the ordinary body queue in reverse. The sole
        // test uses the unshifted centre, before adding accumulated pushes.
        for(auto it=profile.wall_spheres.rbegin();it!=profile.wall_spheres.rend();++it){
            const auto& spec=*it;
            StageBodySphere s;
            s.radius=spec.radius;
            if(spec.collider_root_y){
                // Only axial root offsets are admitted. The foot plane
                // follows the physical root independently of root animation.
                s.centre=feet;s.last=last_feet;
                s.centre[1]+=spec.first[1];s.last[1]+=spec.first[1];
            }else{
                if(!previous||spec.bone>=pose.matrices.size()||spec.bone>=previous->matrices.size())return false;
                const auto& frame=pose.matrices[spec.bone];
                const auto& old=previous->matrices[spec.bone];
                bool degenerate=false;
                if(!collider_frame_columns_degenerate(frame,.01f,&degenerate)||!character_pose_detail::matrix(old))return false;
                if(degenerate)continue;
                s.centre=collider_plane_detail::point(frame,spec.first);
                s.last=collider_plane_detail::point(old,spec.first);
            }
            if(!source_intersection_detail::valid(s.centre)||!source_intersection_detail::valid(s.last))return false;
            if(s.centre[1]-s.radius>=sole)spheres[count++]=s;
        }
        return true;
    }
    bool keep(const std::array<const StihGrid*,3>& grids,const StageRayParameters& bounds,
              f32 limit,SolidDisplacementActor& owner,StageBodyContact* out)const{
        if(!out||count>spheres.size()||!owner.active00||owner.links1dc)return false;
        auto next=owner;
        StageBodyContact result;
        for(unsigned i=0;i<count;++i){
            StageBodyContact hit;
            if(!stage_body_contact(grids,bounds,limit,spheres[i],&hit,&next))return false;
            for(unsigned k=0;k<3;++k)result.movement[k]+=hit.movement[k];
            result.wall|=hit.wall;result.ceiling|=hit.ceiling;
            result.wall_pushes+=hit.wall_pushes;
            result.press=std::max(result.press,hit.press);
        }
        if(!source_intersection_detail::valid(result.movement))return false;
        owner=next;*out=result;return true;
    }
};
} // namespace gf
