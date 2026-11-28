#pragma once
#include "engine/assets/borg_ground_pose.hpp"
#include "engine/gameplay/battle_actor_grounded_world.hpp"
#include "engine/gameplay/native_borg_contact.hpp"

namespace gf {
inline bool borg_ground_legs_bind(std::span<const BorgGroundPoseLeg> legs,const CharacterPoseRig& rig){
    const auto& b=rig.binding.bones;
    for(const auto& leg:legs){
        if(leg.hip>=b.size()||leg.knee>=b.size()||leg.foot>=b.size())return false;
        const auto parent=b[leg.hip].parent;
        if(parent==0||parent>=b.size()||b[leg.hip].child!=leg.knee||
           b[leg.knee].parent!=leg.hip||b[leg.knee].next!=kHsdNoBone||b[leg.knee].child!=leg.foot||
           b[leg.foot].parent!=leg.knee||b[leg.foot].next!=kHsdNoBone||b[leg.foot].child!=kHsdNoBone)return false;
        // The spring acts on the shared bone-one subtree; the leg need not
        // use a particular logical bone number or retail rig.
        auto ancestor=parent;
        for(unsigned n=0;ancestor>1&&ancestor<b.size()&&n<b.size();++n)ancestor=b[ancestor].parent;
        if(ancestor!=1)return false;
    }
    return true;
}

// No state, grounding or support writes here. Consumers can derive several
// current poses from one prior velocity; only publication owns the next one.
inline bool borg_flat_ground_pose(const BorgGroundPose& spec,std::span<const BorgGroundPoseLeg> legs,
                                 const CharacterPoseRig& rig,const CharacterLocalPose& local,
                                 const CharacterPoseFrame& frame,bool grounded,const IBattleMvpTerrain& terrain,
                                 f32 prior,CharacterWorldPose* out,f32* next_velocity,std::string* error){
    auto fail=[&](const char* why){if(error)*error=std::string("Borg ground pose: ")+why;return false;};
    if(!out||!next_velocity||!std::isfinite(prior)||frame.bone1_translation_adjust[1]!=0||
       !borg_ground_pose_valid(spec,legs)||!borg_ground_legs_bind(legs,rig))
        return fail("invalid numeric input or rig");
    using namespace battle_ground_ik_detail;
    CharacterWorldPose first;
    if(!character_pose_direct_world(rig,local,frame,&first,error))return false;
    const auto root=position(first.matrices[0]);
    const auto flat_at=[&](const Vec& p){
        NativeBorgStaticSurface surface;
        return terrain.static_surface(p[0],p[2],p[1],&surface)&&surface.height==root[1]&&surface.normal==Vec{0,1,0};
    };
    const auto inactive=[&](){
        *out=std::move(first);*next_velocity=0;
        if(error)error->clear();
        return true;
    };
    // Authoring policy: moving, missing and non-coplanar surface selections
    // do not infer a supported contact. Air/defeat also reset pose velocity.
    if(!grounded||!flat_at(root))return inactive();
    BattleGroundSpringContacts contacts;
    std::array<std::optional<Vec>,kBorgGroundPoseLegs> targets;
    for(unsigned i=0;i<legs.size();++i){
        auto p=position(first.matrices[legs[i].foot]);
        if(f32(f32(p[1]-spec.clearance)-root[1])>spec.query_band)continue;
        if(!flat_at(p))return inactive();
        const f32 y=f32(root[1]+spec.clearance),lift=f32(y-p[1]);
        if(lift< -spec.max_drop)continue;
        contacts.accept(lift);
        p[1]=y;targets[i]=p;
    }
    BattleGroundSpringStep spring;
    const f32 first_y=local.bones[1].translation[1];
    if(!battle_ground_spring_step(contacts,prior,first_y,1,spec.max_drop,.125f,3,.25f,&spring))
        return fail("spring math refused");
    auto second_frame=frame;
    // Add velocity to the current local adjustment, never into the actor root.
    second_frame.bone1_translation_adjust[1]=spring.velocity;
    CharacterWorldPose second;
    if(!character_pose_direct_world(rig,local,second_frame,&second,error))return false;
    const auto translation=[&](unsigned bone){
        const auto* t=local.bones[bone].translation;
        return Vec{t[0],t[1],t[2]};
    };
    for(unsigned i=0;i<legs.size();++i)if(targets[i]){
        const auto& leg=legs[i];
        const auto parent=rig.binding.bones[leg.hip].parent;
        const BattleTwoBoneInput inlet{true,second.matrices[parent],first.matrices[leg.hip],first.matrices[leg.knee],
            first.matrices[leg.foot],translation(leg.hip),translation(leg.knee),*targets[i],leg.primary,leg.hint,leg.bend};
        BattleTwoBoneOutput chain;
        if(!battle_ground_two_bone_numeric(kFlatLegMathV1,inlet,&chain,error))return false;
        const auto origin=point(chain.knee,translation(leg.foot));
        if(!flat_at(origin))return inactive();
        if(!align_foot(kFlatLegMathV1,inlet.foot,origin,{0,1,0},leg.foot_primary,leg.foot_hint,&second.matrices[leg.foot]))
            return fail("foot basis refused");
        second.matrices[leg.hip]=chain.hip;
        second.matrices[leg.knee]=chain.knee;
    }
    *out=std::move(second);*next_velocity=spring.velocity;
    if(error)error->clear();
    return true;
}
} // namespace gf
