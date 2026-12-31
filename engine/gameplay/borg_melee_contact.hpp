#pragma once
#include <type_traits>
#include "engine/gameplay/battle_pair_targeting.hpp"
#include "engine/gameplay/collider_initial_shape.hpp"
#include "engine/gameplay/collider_quad_pair.hpp"
#include "engine/gameplay/collision_contact_reset.hpp"

namespace gf {
// Direct attack row operands. Only the ordinary, non-repeating +10=1,
// +12=0 path with an opposing fighter and a plain receiving row is covered.
struct BorgMeleeReaction {
    u8 index=0,rank8=0,flags_b=0,reaction_d=0;
    u16 flags10=0,flags12=0;
    u8 repeat16=0;
    u8 direction_e=0;
    s8 yaw14=0,pitch15=0;
    u16 power=0,impact2=0;
    u8 wear4=0,charge5=0;
    u8 visual9=255,sound_a=255;
};
struct BorgMeleeBody {
    u8 descriptor=0,binding=0;
    u16 flags2=0;
    ColliderInitialPlan plan;
};
struct BorgMeleeSender {
    u32 actor=0,credit=0;
    u8 team=0,latch1d9=0,credit_latch1d9=0,flags2ac=0,rank71c=0,last703=0;
    u16 token26c=0;
    CollisionRegistrationPlan membership;
    BorgMeleeReaction row;
};
struct BorgMeleeRecipient {
    u32 actor=0;
    u8 team=0,flags1da=0;
    u16 suppressed272=0;
    std::array<u16,48> tokens20c{};
    u8 index26e=0,flags6fd=0,rank71c=0,impact704=0,reaction702=0,binding71a=0;
    u16 row_flags10=0,row_flags12=0;
};
struct BorgMeleeContact {
    u8 descriptor=0;
    ColliderAttackQuadFields::Vec point{}; // +2A0 for sender and receiver
    BorgMeleeSender sender;
    BorgMeleeRecipient receiver; // +290 on sender and credit points to this actor
};
namespace borg_melee_contact_detail {
using namespace collider_segment_detail;
inline Segment axis(const ColliderCapsuleInitial& c){
    return {c.endpoints[0],c.endpoints[1],c.directions[0],c.directions[1],c.normals[0],c.normals[1]};
}
inline bool narrow(const ColliderAttackQuad& slash,const ColliderInitialFields& body,PairPoint* out){
    ColliderQuadPair pair;ColliderQuadContact hit;
    if(!pair.prepare(*slash.shape(),1,{}))return false;
    if(body.shape58==0){
        if(!pair.sphere(body.center64,body.sphere.radius88,&hit))return false;
    }else if(!pair.capsule(axis(body.capsule),body.capsule.radius88,{},&hit))return false;
    out->hit=hit.route!=ColliderQuadContact::Route::Miss;out->point=hit.point;
    return true;
}
inline bool narrow(const ColliderAttackSphere& hand,const ColliderInitialFields& body,PairPoint* out){
    const auto& s=*hand.shape();
    if(hand.segment()){
        if(body.shape58==0)return sphere_pair(*hand.segment(),s.radius88,body.center64,body.sphere.radius88,out);
        return capsule_pair(*hand.segment(),s.radius88,axis(body.capsule),body.capsule.radius88,out,
                            CapsuleDomain::CompleteAxes);
    }
    if(body.shape58==2)return sphere_pair(axis(body.capsule),body.capsule.radius88,s.center64,s.radius88,out);
    // 30500: inclusive, using the second sphere's surface.
    if(!valid_radius(s.radius88)||!valid_radius(body.sphere.radius88))return false;
    auto delta=sub(s.center64,body.center64);
    if(length(delta)>f32(s.radius88+body.sphere.radius88))return true;
    if(dot(delta,delta)>0&&!source_basis_detail::normalize(&delta))return false;
    out->hit=true;out->point=add(body.center64,scale(delta,body.sphere.radius88));
    return valid(out->point);
}
} // namespace borg_melee_contact_detail

// 2DB58 -> 2FD7C -> 39F6C -> 30490 -> 2E56C..2E6BC. One ordered
// receiver list for one unlinked opposing fighter, zero displacements.
// The first admitted pair writes the token before another descriptor
// can match it. Return a proposal only: no live writes, HP or interruption.
template<class Attack>
inline bool borg_melee_contact(const Attack& attack,const BorgMeleeSender& sender,
                               const BorgMeleeRecipient& receiver,std::span<const BorgMeleeBody> bodies,
                               std::optional<BorgMeleeContact>* out,std::string* error){
    constexpr bool slash=std::is_same_v<Attack,ColliderAttackQuad>;
    static_assert(slash||std::is_same_v<Attack,ColliderAttackSphere>);
    if(!out)return false;
    out->reset();
    const auto& row=sender.row;
    const bool self_credit=sender.actor==sender.credit;
    if(!sender.actor||!sender.credit||!receiver.actor||sender.team==receiver.team||
       self_credit==slash||(self_credit&&sender.credit_latch1d9!=sender.latch1d9)||
       !sender.token26c||row.flags10!=1||row.flags12||row.repeat16||
       receiver.row_flags10||receiver.row_flags12||receiver.index26e>=receiver.tokens20c.size()||
       bodies.size()>32)return false;
    if(!sender.membership.contains(CollisionRegistrationList::L477C)||(receiver.flags1da&2))return true;
    const auto* shape=attack.shape();
    if(!shape||attack.reaction_index()!=row.index)return false;
    BattlePairFields a,b;
    a.declared=b.declared=true;
    a.actor_key=sender.actor;a.owner_key=sender.credit;a.kind=slash?16:0;a.team=sender.team;
    a.attack_key=sender.token26c;a.record_flags10=row.flags10;a.record_flags12=row.flags12;
    b.actor_key=b.owner_key=receiver.actor;b.team=receiver.team;b.target_mask=receiver.suppressed272;
    b.immunity=receiver.tokens20c;b.immunity_count=u8(b.immunity.size());
    bool allowed=false;
    if(!battle_pair_relation_ok(a,b,2,&allowed,error))return false;
    if(!allowed)return true;
    for(const auto& body:bodies){
        if(!body.plan.membership.contains(CollisionRegistrationList::L417C))continue;
        const auto& s=body.plan.fields;
        if(body.descriptor>=32||body.binding>=32||!(body.flags2&2)||(body.flags2&~0x606u)||
           body.plan.degenerate||!s.conditional_complete||s.parameter11||(s.shape58!=0&&s.shape58!=2))return false;
        CollisionBroadphaseResult broad;
        if(!collision_contact_broadphase(shape->center64,shape->broad_radius7c,s.center64,s.broad_radius7c,
                                         bits_to_f32(0x3dcccccdu),&broad,error))return false;
        if(!broad.overlap)continue;
        collider_segment_detail::PairPoint hit;
        if(!borg_melee_contact_detail::narrow(attack,s,&hit))return false;
        if(!hit.hit)continue;
        BorgMeleeContact next{body.descriptor,hit.point,sender,receiver};
        auto& src=next.sender;auto& dst=next.receiver;
        src.latch1d9|=0x10;
        if constexpr(slash){
            if(src.flags2ac&1)src.credit_latch1d9|=src.latch1d9;
        }else{
            src.credit_latch1d9=src.latch1d9;
            src.last703=row.index;src.rank71c=std::max(src.rank71c,row.rank8);
        }
        dst.tokens20c[dst.index26e]=src.token26c;
        dst.index26e=u8((dst.index26e+1)%dst.tokens20c.size());
        dst.impact704=row.index;dst.flags6fd|=row.flags_b;dst.reaction702=row.reaction_d;
        dst.rank71c=std::max(dst.rank71c,row.rank8);dst.binding71a=body.binding&63;
        *out=next;return true;
    }
    return true;
}
} // namespace gf
