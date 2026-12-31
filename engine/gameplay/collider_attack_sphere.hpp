#pragma once
#include "engine/gameplay/collider_plane_lifecycle.hpp"
#include "engine/gameplay/collider_sphere_shape.hpp"
#include "engine/gameplay/collider_swept_pair.hpp"

namespace gf {
// Explicit snapshot of the 8A5D0 destinations. The group pass owns the
// +1CA reset (89954/89A60); no individual collider may reset it on entry.
struct ColliderAttackCounters {
    u16 serial=0,token26c=0;
    u8 initialized1ca=0,field2ad=0;
    u32 source404=0,target40c=0;
    bool source_ordinary=false,target_ordinary_opponent=false;
    void initialize(bool count){
        if(initialized1ca)return;
        initialized1ca=1;
        if(!++serial)serial=1;
        token26c=serial;
        if(!count)return;
        field2ad=0;
        if(!source_ordinary)return;
        ++source404;
        if(target_ordinary_opponent)++target40c;
    }
};
struct ColliderAttackVisit {
    ColliderPlaneLifecycleOperation operation=ColliderPlaneLifecycleOperation::IgnoredPhase;
    CollisionRegistrationPlan membership;
    bool degenerate=false;
};
// Ordinary finite-window shape 0, attack flag 1, non-repeating reaction.
// Numeric candidate only: no pool allocation, registry writes or hit award.
class ColliderAttackSphere {
public:
    bool bind(const CharacterCollisionDescriptor& d,u8 group,u8 choice,u16 reaction_flags,u8 repeat){
        *this={};
        if(!d.declared||d.shape||d.flags2!=1||d.binding1>=32||d.parameter4>255||
           d.start6<0||d.end8<d.start6||repeat||group>=128||choice>=128)return false;
        descriptor_=d;
        generation_=std::bit_cast<s16>(u16(collider_plane_lifecycle_detail::program_identity(group,choice)));
        count_=(reaction_flags&0x20)==0;
        return true;
    }
    bool visit(const ColliderGeometryProfile& profile,const ColliderPlaneLifecycleOwnerFields& owner,
               const Mat4& frame,f32 c0,ColliderAttackCounters* counters,ColliderAttackVisit* out,std::string* error){
        if(out)*out={};
        const auto& r=owner.registration;
        if(!descriptor_.declared||!out||!counters||!owner.lifecycle_declared||!r.present||!r.declared||r.kind83)return false;
        using Op=ColliderPlaneLifecycleOperation;
        auto retire=[&](){*this={};out->operation=Op::RetirementRequired;return true;};
        if(owner.retire1d8||!r.active00)return retire();
        if(!owner.generation_declared)return false;
        if(generation_!=collider_plane_lifecycle_detail::program_identity(owner.generation1cec,owner.generation1ced))
            return retire();
        auto next=*this;
        auto effects=*counters;
        ColliderAttackVisit result;
        if(phase_==2){
            result.operation=Op::Hold;
            if(!owner.freeze281)next.phase_=1;
        }else{
            if(!collider_plane_detail::matrix(frame))return false;
            next.current_=collider_plane_detail::point(frame,descriptor_.local_point);
            if(!source_intersection_detail::valid(next.current_))return false;
            next.previous_=phase_?current_:next.current_;
            s16 clock=0;
            if((phase_||descriptor_.start6>0)&&!collider_plane_lifecycle_detail::clock_s16(owner,&clock))return false;
            if(!phase_){
                // Initial admission deliberately does not check the last frame.
                if(descriptor_.start6>0&&clock<descriptor_.start6){
                    *this=next;out->operation=Op::Waiting;return true;
                }
                if(!collider_sphere_seed(descriptor_,frame,c0,&next.shape_))return false;
                effects.initialize(count_);
                result.operation=Op::Initialize;
            }else{
                if(clock>descriptor_.end8)return retire();
                if(!next.update(c0))return false;
                result.operation=Op::Update;
            }
            next.phase_=owner.freeze281?2:1;
        }
        if(!collider_frame_degenerate(profile,frame,&result.degenerate))return false;
        if(!result.degenerate){
            CollisionRegistrationInput input;
            input.presence_declared=input.descriptor_declared=true;input.owner=r;
            input.descriptor_slot1=descriptor_.binding1;input.descriptor_flags2=descriptor_.flags2;
            if(!collision_registration_plan(input,&result.membership,error))return false;
        }
        *this=next;*counters=effects;*out=result;return true;
    }
    const ColliderSphereSeed* shape()const{return phase_?&shape_:nullptr;}
    u16 reaction_index()const{return descriptor_.parameter4;}
    const std::optional<collider_segment_detail::Segment>& segment()const{return segment_;}
private:
    // 3A5E4 changes the effective shape to a capsule only above half a unit.
    // Preserve the raw endpoint (+98) separately from the broad centre (+64).
    bool update(f32 c0){
        using namespace source_intersection_detail;
        if(!shape_.sweep||!std::isfinite(c0)||c0<0||c0>1e4f)return false;
        auto& sweep=*shape_.sweep;
        sweep.previous_start_d4=sweep.start8c;
        sweep.previous_start_d4[0]=shape_.radius88; // 3A62C: +8C aliases previous radius
        sweep.previous_end_e0=sweep.end98;
        shape_.previous_center70=sweep.start8c=sweep.end98;
        shape_.center64=sweep.end98=current_;
        const auto delta=sub(sweep.end98,sweep.start8c);
        const f32 travel=f32(std::sqrt(f64(source_paired_squared_distance(sweep.end98,sweep.start8c))));
        if(!std::isfinite(travel))return false;
        const f32 radius=descriptor_.scalar(0x18);
        shape_.radius88=f32(radius*c0);
        segment_.reset();
        if(travel>.5f){
            const auto reverse=sub(sweep.start8c,sweep.end98);
            auto normal=delta,negative=reverse;
            if(!source_basis_detail::normalize(&normal)||!source_basis_detail::normalize(&negative))return false;
            segment_=collider_segment_detail::Segment{sweep.start8c,sweep.end98,delta,reverse,normal,negative};
            shape_.center64=scale(collider_segment_detail::add(sweep.start8c,sweep.end98),.5f);
            shape_.broad_radius7c=f32(travel*.5f+shape_.radius88);
        }else shape_.broad_radius7c=std::fma(radius,c0,travel);
        return valid(shape_.center64)&&collider_plane_detail::number(shape_.broad_radius7c);
    }
    CharacterCollisionDescriptor descriptor_;
    s16 generation_=0;
    bool count_=false;
    u8 phase_=0;
    std::array<f32,3> current_{},previous_{};
    ColliderSphereSeed shape_;
    std::optional<collider_segment_detail::Segment> segment_;
};
} // namespace gf
