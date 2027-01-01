#pragma once
// Adapted from Capsule bd0c600, battle/crowd.rs and battle_unit/contacts.rs.
// Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
#include "engine/gameplay/borg_swing.hpp"
#include "engine/gameplay/collider_plane_shape.hpp"
#include "engine/gameplay/collision_registration.hpp"
#include "engine/gameplay/solid_displacement_apply.hpp"

namespace gf {
// One post-motion pass. No pose, actor or target references survive it.
// Ordinary unit-scale bodies only, with no carrier links or scene mask.
struct BorgPushPass {
    using Point=std::array<f32,3>;
    using Volume=BorgSwingSample::Volume;
    struct Body {
        std::array<Volume,kBorgAreaReceivers> volumes{};
        unsigned count=0;
        f32 weight=0;
        u8 contacts=0;
    };
    SolidDisplacementSnapshot motion{};
    std::array<Body,6> bodies{};

    bool sample(unsigned seat,const BorgGameplayProfile& profile,const Point& root,const CharacterWorldPose& pose,
                u16 suppression=0,f32 protection=0){
        if(seat>=bodies.size()||!profile.push_weight||profile.push_volumes.empty()||
           profile.push_volumes.size()>kBorgAreaReceivers||!source_intersection_detail::valid(root))return false;
        auto& body=bodies[seat];
        if(motion.slots[seat].active00)return false;
        body.weight=*profile.push_weight;
        CollisionRegistrationInput input;
        input.presence_declared=input.descriptor_declared=true;
        input.owner.declared=input.owner.present=true;
        input.owner.active00=1;
        input.owner.active76c=0xffffffffu; // ordinary native pose, same mask as the target publication
        input.owner.suppressed272=suppression;
        input.owner.timer720=protection;
        input.descriptor_flags2=4;
        for(const auto& s:profile.push_volumes){
            CollisionRegistrationPlan registration;
            input.descriptor_slot1=s.bone;
            if(!collision_registration_plan(input,&registration,nullptr))return false;
            if(!registration.contains(CollisionRegistrationList::L3B7C))continue;
            if(s.bone>=pose.matrices.size())return false;
            const auto& frame=pose.matrices[s.bone];
            bool degenerate=false;
            if(!mat4_affine_bounded(frame)||!collider_frame_columns_degenerate(frame,.01f,&degenerate))return false;
            if(degenerate)continue; // 8008AA40 excludes only this part
            auto& part=body.volumes[body.count++];
            if(s.kind==BorgAreaReceiverKind::Capsule){
                if(!part.capsule(s,frame))return false;
            }else{
                mat4_transform_point(frame,s.first.data(),part.centre.data());
                part.radius=s.radius;
                if(!source_intersection_detail::valid(part.centre))return false;
            }
        }
        motion.declared=true;
        motion.slots[seat].position=root;
        motion.slots[seat].active00=1;
        return true;
    }

    bool separate(){
        // Crowd::separate / part_volume. Later tests see every earlier
        // correction. 8002D35C records contact even for a zero push.
        for(unsigned i=0;i<bodies.size();++i)
            for(unsigned a=bodies[i].count;a;--a)
                for(unsigned j=i+1;j<bodies.size();++j)
                    for(unsigned b=bodies[j].count;b;--b){
                        const auto& first=bodies[i].volumes[a-1];
                        const auto& second=bodies[j].volumes[b-1];
                        // 802CFEFC entry 0x10 reverses the capsule/sphere
                        // arguments before the weight split and writes.
                        if(first.axis&&!second.axis){
                            if(!part(j,second,i,first))return false;
                        }else if(!part(i,first,j,second))return false;
                    }
        return true;
    }
private:
    static collider_segment_detail::Segment shifted(collider_segment_detail::Segment axis,const Point& by){
        axis.start=collider_segment_detail::add(axis.start,by);
        axis.end=collider_segment_detail::add(axis.end,by);
        return axis;
    }
    bool part(unsigned i,const Volume& a,unsigned j,const Volume& b){
        using namespace collider_segment_detail;
        const auto& da=motion.slots[i].accumulated1cc;
        const auto& db=motion.slots[j].accumulated1cc;
        Point first=add(a.centre,da),second=add(b.centre,db);
        if(a.axis){
            if(!b.axis)return false;
            // 80034C44 uses the same directed closest points as 80038C00.
            bool nudged=false;
            if(!closest_directed(shifted(*a.axis,da),shifted(*b.axis,db),&first,&second,&nudged))return false;
        }else if(b.axis){
            // 80033494 projects from the far end. Unlike a swept attack,
            // this tests only the present sphere against the finite axis.
            const auto axis=shifted(*b.axis,db);
            const f32 start=source_paired_dot(sub(first,axis.start),axis.normal);
            const f32 end=source_paired_dot(sub(first,axis.end),axis.negative);
            if(start<0&&end<0)return true;
            second=start<0?axis.start:end<0?axis.end:add(axis.end,scale(axis.negative,end));
        }
        Point direction=sub(second,first);
        const f32 distance=length(direction),reach=a.radius+b.radius;
        if(!std::isfinite(distance))return false;
        if(distance>=reach)return true;
        f32 overlap=reach-distance;
        if(!a.axis&&!b.axis&&distance<.001){
            // 80032F3C gives coincident spheres a positive X normal.
            direction={reach,0,0};overlap=reach;
        }
        SolidPairDisplacementInput input;
        input.declared=true;input.normal=direction;input.separation=overlap;
        input.owners[0].weight204=bodies[i].weight;
        input.owners[1].weight204=bodies[j].weight;
        SolidPairDisplacementPlan plan;SolidDisplacementApplication result;
        if(!solid_pair_displacement_plan(input,&plan,nullptr)||
           !solid_pair_apply_displacements(motion,{u8(i),u8(j)},plan,&result,nullptr))return false;
        motion=result.snapshot;
        bodies[i].contacts|=u8(1u<<j);bodies[j].contacts|=u8(1u<<i);
        return true;
    }
};
} // namespace gf
