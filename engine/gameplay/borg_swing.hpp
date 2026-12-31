#pragma once
#include <limits>
#include <span>
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/borg_swing_timing.hpp"
#include "engine/gameplay/character_pose.hpp"
#include "engine/gameplay/collider_swept_pair.hpp"
#include "engine/graphics/affine.hpp"

namespace gf {
// The model and attached attack shapes must use the same velocity frame.
inline bool borg_flight_frame(const std::array<f32,3>& point,const std::array<f32,3>& velocity,
                              const std::array<f32,3>& hint,Mat4* out){
    if(!out)return false;
    auto frame=mat4_translation(point.data());
    bool built=false;
    constexpr f32 threshold=bits_to_f32(0x2edbe6feu);
    if(!source_basis_detail::basis(5,velocity,hint,threshold,&frame,&built))return false;
    if(!built){
        // 80048288 retries a permuted hint. A failed retry cannot publish
        // an attack frame; the source moves the collapsed model out of view.
        const std::array<f32,3> alternate=hint[0]==hint[1]&&hint[1]==hint[2]?
            std::array<f32,3>{hint[1]+10,hint[0],hint[2]}:std::array<f32,3>{hint[1],hint[2],hint[0]};
        if(!source_basis_detail::basis(5,velocity,alternate,threshold,&frame,&built)||!built)return false;
    }
    *out=frame;return true;
}

// Each melee slot owns this history. The first pose seeds both endpoints;
// subsequent sphere updates sweep the previous centre to the current one.
struct BorgSwingSample {
    using Point=std::array<f32,3>;
    struct Volume {
        Point centre{};
        std::optional<collider_segment_detail::Segment> axis{};
        f32 radius=0;
        bool capsule(const BorgAreaReceiver& shape,const Mat4& basis){
            using namespace collider_segment_detail;
            Point a{},b{};
            mat4_transform_point(basis,shape.first.data(),a.data());
            mat4_transform_point(basis,shape.last.data(),b.data());
            if(a==b||!segment(a,b,&axis.emplace()))return false;
            centre=scale(add(a,b),.5f);radius=shape.radius;
            return true;
        }
    };
    std::array<Volume,kBorgSwingVolumes> volumes{};
    BorgSwingTimes times{};
    bool renewed=false;
    unsigned count=0;

    bool flight(std::span<const BorgAreaReceiver> shapes,const Mat4& basis){
        count=0;
        if(shapes.empty()||shapes.size()>volumes.size()||!mat4_affine_bounded(basis))return false;
        for(unsigned i=0;i<shapes.size();++i)
            if(shapes[i].kind!=BorgAreaReceiverKind::Capsule||!volumes[i].capsule(shapes[i],basis))return false;
        count=unsigned(shapes.size());return true;
    }

    bool sample(const BorgBattleMelee& window,u16 frame,const CharacterWorldPose& pose){
        using namespace collider_segment_detail;
        if(frame<window.first||frame>window.last||!window.valid_volumes()||pose.matrices.empty())return false;
        BorgSwingSample next;
        next.times=times;
        next.count=unsigned(window.volumes.size());
        std::array<BorgSwingSpan,kBorgSwingVolumes> spans{};
        for(unsigned i=0;i<next.count;++i){
            const auto& spec=window.volumes[i];
            spans[i]={window.first,spec.last,false,spec.repeat_ticks};
            next.times.follow(i,spans[i],{BorgSwingClock::Kind::Frames,frame});
            if(!next.times.active(i))continue;
            const auto& s=spec.shape;
            if(s.bone>=pose.matrices.size())return false;
            const auto& joint=pose.matrices[s.bone];
            Mat4 basis=spec.placed?pose.matrices[0]:joint;
            if(spec.placed)for(unsigned k=0;k<3;++k)basis.at(k,3)=joint.at(k,3);
            if(!mat4_affine_bounded(basis))return false;
            auto& v=next.volumes[i];
            if(s.kind==BorgAreaReceiverKind::Capsule){
                if(!v.capsule(s,basis))return false;
            }else{
                auto& a=v.centre;v.radius=s.radius;
                mat4_transform_point(basis,s.first.data(),a.data());
                if(!valid(a))return false;
                if(next.times.phases[i]==BorgSwingTimes::Phase::Striking&&i<count&&volumes[i].radius){
                    const auto& previous=volumes[i].centre;
                    if(length(sub(a,previous))>.5f&&!segment(previous,a,&v.axis.emplace()))return false;
                }
            }
        }
        next.renewed=next.times.pass(std::span(spans).first(next.count));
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
// Zero-delay, single-strike socket child. Contact is reported by the
// pair pass and consumed on the next child visit. The return of its
// shapes and the release of the child are separate visits.
struct BorgAttachedSwingState {
    enum class Phase:u8 {Free,Active,Retire,Release};
    Phase phase=Phase::Free;
    u8 owner=255,move=255,recipient=255;
    u32 generation=0,action_born=0,object=0;
    u16 frame=0;
    BorgSwingSample swing;
    bool follows(unsigned seat,u32 current_generation)const{
        return phase==Phase::Active&&owner==seat&&generation==current_generation;
    }
    static u32 spawn(std::span<BorgAttachedSwingState> pool,u32& last_id,u8 seat,u32 generation,
                     u8 move,u32 action_born,u16 frame){
        if(!generation||last_id==std::numeric_limits<u32>::max())return 0;
        for(auto& child:pool)if(child.phase==Phase::Free){
            child={};
            child.phase=Phase::Active;
            child.owner=seat;child.generation=generation;
            child.move=move;child.action_born=action_born;child.frame=frame;
            child.object=++last_id;
            return child.object;
        }
        return 0;
    }
};
} // namespace gf
