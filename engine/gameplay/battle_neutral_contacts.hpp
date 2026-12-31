#pragma once
#include "engine/gameplay/borg_melee_hand.hpp"

namespace gf {
// The neutral group shares a serial across hands and children. Ordinary
// native projectiles retain their separate identifiers.
struct BattleNeutralObservation {
    u8 owner=0,recipient=0,row=0,descriptor=0;
    u16 token=0;
    bool projected=false,refused=false;
    std::array<f32,3> point{};
    bool applied=false,ko=false;
    u16 amount=0,hp=0;
    u8 tier=0,visual=255,sound=255;
};
struct BattleNeutralReceiver {
    std::vector<BorgMeleeBody> bodies;
    bool prepare(const BorgNeutralContacts& contacts,std::span<const Mat4> matrices,f32 timer,u16 status){
        const auto profile=ColliderInitialShapeProfile::standard();
        ColliderPlaneLifecycleOwnerFields owner;
        owner.lifecycle_declared=owner.registration.declared=owner.registration.present=true;
        owner.registration.active00=1;owner.registration.active76c=0xffffffffu;
        owner.registration.timer720=timer;owner.registration.suppressed272=status;
        const auto ids=contacts.bank.body_ids();
        // Forward allocation, reverse registration from the group tail.
        for(auto it=ids.rbegin();it!=ids.rend();++it){
            CharacterCollisionDescriptor d;
            if(!contacts.bank.descriptor(CharacterCollisionTable::Body,*it,&d,nullptr))return false;
            if(!(d.flags2&2))continue;
            ColliderInitialPlan plan;
            if(d.binding1>=matrices.size()||!collider_initial_plan(profile,d,owner,{},matrices[d.binding1],1,&plan,nullptr)||
               !plan.fields.conditional_complete)return false;
            bodies.push_back({*it,d.binding1,d.flags2,plan});
        }
        return true;
    }
};
struct BattleNeutralHand {
    BorgMeleeHand hand;
    ColliderAttackCounters counters;
    ColliderAttackVisit registration;
    bool visit(const BorgNeutralContacts& contacts,const CharacterProgramAsset& asset,const BorgMeleeChain& chain,
               u8 group,std::span<const Mat4> pose,u16& serial){
        ColliderPlaneLifecycleOwnerFields owner;
        owner.lifecycle_declared=owner.registration.declared=owner.registration.present=true;
        owner.registration.active00=1;owner.registration.active76c=0xffffffffu;
        counters.serial=serial;counters.initialized1ca=0;counters.source_ordinary=true;
        counters.target_ordinary_opponent=chain.phase()!=BorgMeleePhase::Finished&&!chain.detached();
        if(!hand.visit(contacts.bank,contacts.rows,group,group?BorgHandAllocation::Bound:BorgHandAllocation::None,
                       asset,chain.animation().lanes[0],kColliderGeometry,owner,pose,1,&counters,&registration,nullptr))return false;
        serial=counters.serial;return true;
    }
};
struct BattleNeutralQuad {
    std::optional<ColliderAttackQuad> shape;
    ColliderAttackCounters counters;
    ColliderAttackVisit registration;
    bool bind(const BorgNeutralContacts& contacts,unsigned group){
        CharacterCollisionDescriptor d;
        if(!contacts.attack(group,&d))return false;
        const auto& row=contacts.rows[d.parameter4];
        return shape.emplace().bind(d,row.flags10,row.repeat16);
    }
    bool visit(bool retire,const Mat4& frame,f32 scale,u16& serial){
        registration={};
        if(!shape)return true;
        ColliderPlaneLifecycleOwnerFields owner;
        owner.lifecycle_declared=owner.registration.declared=owner.registration.present=true;
        owner.registration.active00=1;owner.registration.kind83=16;owner.retire1d8=retire;
        counters.serial=serial;counters.initialized1ca=0;
        if(!shape->visit(kColliderGeometry,owner,{true,true,0,0},frame,scale,&counters,&registration,nullptr))return false;
        serial=counters.serial;
        if(retire)shape.reset();
        return true;
    }
};
} // namespace gf
