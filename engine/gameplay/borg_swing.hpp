#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/character_pose.hpp"
#include "engine/gameplay/collider_swept_pair.hpp"
#include "engine/graphics/affine.hpp"

namespace gf {
// Each melee slot owns this history. The first pose seeds both endpoints;
// subsequent sphere updates sweep the previous centre to the current one.
struct BorgSwingSample {
    using Point=std::array<f32,3>;
    struct Volume {
        Point centre{};
        std::optional<collider_segment_detail::Segment> axis{};
        f32 radius=0;
    };
    std::array<Volume,kBorgSwingVolumes> volumes{};
    unsigned count=0;

    bool sample(const BorgBattleMelee& window,u16 frame,const CharacterWorldPose& pose){
        using namespace collider_segment_detail;
        if(frame<window.first||frame>window.last||!window.valid_volumes()||pose.matrices.empty())return false;
        BorgSwingSample next;
        next.count=unsigned(window.volumes.size());
        for(unsigned i=0;i<next.count;++i){
            const auto& spec=window.volumes[i];
            if(frame>spec.last)continue;
            const auto& s=spec.shape;
            if(s.bone>=pose.matrices.size())return false;
            const auto& joint=pose.matrices[s.bone];
            Mat4 basis=spec.placed?pose.matrices[0]:joint;
            if(spec.placed)for(unsigned k=0;k<3;++k)basis.at(k,3)=joint.at(k,3);
            if(!mat4_affine_bounded(basis))return false;
            auto& v=next.volumes[i];v.radius=s.radius;
            Point a{},b{};
            mat4_transform_point(basis,s.first.data(),a.data());
            if(!valid(a))return false;
            if(s.kind==BorgAreaReceiverKind::Capsule){
                mat4_transform_point(basis,s.last.data(),b.data());
                if(a==b||!segment(a,b,&v.axis.emplace()))return false;
                v.centre=scale(add(a,b),.5f);
            }else{
                v.centre=a;
                if(frame!=window.first&&i<count&&volumes[i].radius){
                    const auto& previous=volumes[i].centre;
                    if(length(sub(a,previous))>.5f&&!segment(previous,a,&v.axis.emplace()))return false;
                }
            }
        }
        *this=next;return count!=0;
    }

    // The ordinary native receiving body remains a vertical capsule stand-in.
    // Use the existing source narrow phase and preserve volume declaration order.
    struct Hit {Point centre,point;};
    std::optional<Hit> contact(Point foot,f32 height,f32 radius)const{
        using namespace collider_segment_detail;
        Point top=foot;top[1]+=height;
        Segment body;
        if(!segment(foot,top,&body))return {};
        for(unsigned i=0;i<count;++i){
            const auto& v=volumes[i];
            if(!v.radius)continue;
            PairPoint pair;
            const bool ok=v.axis?capsule_pair(*v.axis,v.radius,body,radius,&pair,CapsuleDomain::CompleteAxes):
                sphere_pair(body,radius,v.centre,v.radius,&pair);
            if(ok&&pair.hit)return Hit{v.centre,pair.point};
        }
        return {};
    }
};
} // namespace gf
