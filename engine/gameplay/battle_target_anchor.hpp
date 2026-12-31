#pragma once
#include <optional>
#include "engine/graphics/source_intersection.hpp"
#include "engine/gameplay/collision_registration.hpp"
#include "engine/gameplay/collider_plane_shape.hpp"

namespace gf {
// One ordinary preferred descriptor per seat. Shape keys are one-based;
// generation and the publishing round distinguish recycled physical slots.
struct BorgMeleeTargetId {
    u8 seat=255;
    u32 generation=0,shape=0;
    bool operator==(const BorgMeleeTargetId&)const=default;
};
struct BorgMeleeTarget {
    BorgMeleeTargetId id;
    std::array<f32,3> center64{};
    bool valid()const{
        return id.seat<6&&id.generation&&id.shape&&source_intersection_detail::valid(center64);
    }
};
inline f32 borg_melee_distance(const std::array<f32,3>& a,const std::array<f32,3>& b){
    return f32(std::sqrt(f64(source_paired_squared_distance(a,b))));
}
inline bool battle_target_close(f32 distance,f32 range,f32 scale){
    const f32 factor=scale>1?std::fma(.25f,scale-1,1.f):scale;
    return distance<=f32(range*factor);
}
struct BattlePreparedTarget {
    BorgMeleeTarget target;
    u32 owner_generation=0;
    std::array<f32,3> root{};
    f32 scale=1;
    f32 distance()const{return borg_melee_distance(root,target.center64);}
};

// 8A2BC, 8AA40 and the ordinary sphere/box/capsule centre only. An absent
// registration is distinct from a malformed pose. A target remains eligible
// through the receiver's damage suppression and protection timer.
inline bool battle_target_anchor_point(const CollisionRegistrationOwnerFields& owner,u8 joint,
                                       const Mat4& frame,const std::array<f32,3>& local,
                                       std::optional<std::array<f32,3>>* out){
    if(!out||joint>=32||owner.kind83||!source_intersection_detail::valid(local))return false;
    CollisionRegistrationInput input;
    input.presence_declared=input.descriptor_declared=true;input.owner=owner;
    input.descriptor_slot1=joint;input.descriptor_flags2=0x600;
    CollisionRegistrationPlan plan;
    bool degenerate=false;
    if(!collision_registration_plan(input,&plan,nullptr)||
       !collider_frame_columns_degenerate(frame,.01f,&degenerate))return false;
    if(degenerate||!plan.contains(CollisionRegistrationList::L1D7C)){out->reset();return true;}
    const auto point=collider_plane_detail::point(frame,local);
    if(!source_intersection_detail::valid(point))return false;
    *out=point;return true;
}
}
