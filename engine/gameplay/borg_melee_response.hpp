#pragma once
#include "engine/core/source_heading.hpp"
#include "engine/gameplay/battle_area_amount.hpp"
#include "engine/gameplay/battle_ko_observers.hpp"
#include "engine/gameplay/battle_reaction_counters.hpp"
#include "engine/gameplay/borg_melee_contact.hpp"
#include "engine/gameplay/native_battle_reaction.hpp"

namespace gf {
struct BorgMeleeDirection {
    using Vec=std::array<f32,3>;
    struct Travel {Vec current20,previous2c,velocity38;};
    std::optional<Vec> root_z;
    std::optional<Travel> travel;
};
struct BorgMeleeAngles {
    s16 yaw284=0,pitch282=0;
    bool operator==(const BorgMeleeAngles&)const=default;
};
// 300BC, absolute signed words for an unlinked recipient. Keep the full
// root column, including scale. Only zero travel selects the object vector.
inline bool borg_melee_angles(const BorgMeleeReaction& row,const BorgMeleeDirection& in,BorgMeleeAngles* out){
    if(!out)return false;
    BorgMeleeDirection::Vec v;
    if(row.direction_e==4&&in.root_z&&!in.travel)v=*in.root_z;
    else if(row.direction_e==0&&in.travel&&!in.root_z){
        const auto& t=*in.travel;
        if(!source_intersection_detail::valid(t.current20)||!source_intersection_detail::valid(t.previous2c))return false;
        v=source_intersection_detail::sub(t.current20,t.previous2c);
        if(source_paired_dot(v,v)<=0)v=t.velocity38;
    }else return false;
    if(!source_intersection_detail::valid(v))return false;
    const f32 xx=f32(v[0]*v[0]),yy=f32(v[1]*v[1]),zz=f32(v[2]*v[2]);
    if(f32(zz+f32(xx+yy))<kNativeBattleReactionEpsilon)v={0,0,-1};
    const f32 horizontal=f32(f32(v[0]*v[0])+f32(v[2]*v[2]));
    s16 yaw,pitch;
    if(!source_heading_s16(v[0],v[2],&yaw)||!source_heading_s16(v[1],horizontal,&pitch))return false;
    *out={source_heading_wrap(s32(yaw)-256*row.yaw14),source_heading_wrap(-s32(pitch)-256*row.pitch15)};
    return true;
}

// One already admitted pair. The caller resolves settings, ranks, row
// selectors, mirrors and matchup independently from live HP. Ordinary
// active opposing fighters only: no linked bodies, buffs, conditional
// halves, special credit awards or additional KO dispatch.
struct BorgMeleeResponseInput {
    bool ordinary=false,scene_hold1f=false;
    u8 credit_seat=255,receiver_seat=255;
    u32 retained_actor_cc=0,receiver_mask5a0=0;
    f32 carrier_c4=0,receiver_b4=0;
    BorgMeleeDirection direction;
    BattleAreaAmountBank credit,defense;
    std::optional<f32> matchup;
    std::span<const f32> tiers;
};
struct BorgMeleeLedger {
    bool first_contact_seen=false,credit436=false;
    u8 sender_mask2ad=0,credit_cursor484=0,receiver7d0=0,receiver7d1=0;
    std::array<BattleKoObserverEvent,8> credit464{};
    u32 credit408=0,receiver40c=0,receiver410=0,receiver414=0;
    u16 credit4f4=0,credit4f8=0,team_total=0;
    u32 credit418=0,receiver41c=0;
    s16 current1c6=0,previous1c8=0,max1c4=0;
    BattleReactionCounters counters;
};
struct BorgMeleeResponse {
    BorgMeleeContact contact;
    BorgMeleeLedger ledger;
    BorgMeleeAngles angles;
    BattleAreaAmountProposal amount;
    BattleReactionCounterPlan reaction;
    bool request_fade_1=false,write_hp=false,reaches_zero=false;
    u32 receiver290=0;
    f32 receiver298=0;
};

// 2E6C0..2F444. Return the entire proposal together. A lethal writer
// requires separate 2F8DC handling; it cannot enter the surviving tail.
inline bool borg_melee_response(const BorgMeleeContact& pair,const BorgMeleeResponseInput& in,
                                const BorgMeleeLedger& before,BorgMeleeResponse* out){
    const auto& row=pair.sender.row;
    const bool projected=pair.sender.actor!=pair.sender.credit;
    if(!out||!in.ordinary||in.credit_seat>=6||in.receiver_seat>=6||in.credit_seat==in.receiver_seat||
       pair.sender.team>=2||pair.receiver.team>=2||pair.sender.team==pair.receiver.team||
       !pair.sender.actor||!pair.sender.credit||!pair.receiver.actor||!pair.sender.token26c||
       pair.sender.credit==pair.receiver.actor||pair.sender.actor==pair.receiver.actor||
       row.flags10!=1||row.flags12||row.repeat16||row.direction_e!=(projected?0:4)||
       row.index!=pair.receiver.impact704||pair.receiver.binding71a>=32||pair.receiver.flags1da&2||
       pair.receiver.row_flags10||pair.receiver.row_flags12||row.power>32767||
       before.current1c6<0||before.max1c4<=0||before.current1c6>before.max1c4||before.previous1c8<0||
       before.credit_cursor484>=8||before.counters.tier6ca>=kBorgDamageTierCells||
       in.tiers.size()!=kBorgDamageTierCells||!(in.carrier_c4>0&&in.carrier_c4<=16)||
       !(in.receiver_b4>0&&in.receiver_b4<=16))return false;
    const f32 tier=in.tiers[before.counters.tier6ca];
    if(!std::isfinite(tier)||tier<0||tier>1)return false;
    BorgMeleeResponse next;next.contact=pair;next.ledger=before;
    auto& s=next.ledger;
    auto& src=next.contact.sender;
    auto& dst=next.contact.receiver;
    const u32 behaviour=s.counters.behaviour5e0;
    const bool masked=(in.receiver_mask5a0&(1u<<dst.binding71a))!=0;
    next.request_fade_1=!masked&&!(behaviour&0x20000000u); // 061A8: curve 1, channel 1
    dst.flags1da|=1;
    next.receiver290=src.actor;next.receiver298=in.carrier_c4;
    // The admitted receiving descriptors have +2 bit 6 clear. 2EC6C
    // still tests behaviour bit 28 for a kind-16 type-10 sender.
    if(projected&&(behaviour&0x10000000u)){
        dst.flags1da|=2;src.latch1d9|=2;
    }
    if(!(dst.flags1da&2)){
        if(!s.first_contact_seen)s.first_contact_seen=s.credit436=true;
        const auto mask=u8(1u<<in.receiver_seat);
        if(!(s.sender_mask2ad&mask)){
            s.sender_mask2ad|=mask;
            ++s.credit408;
            if(in.retained_actor_cc==dst.actor)s.receiver410=std::min(s.receiver410+1u,s.receiver40c);
            else ++s.receiver414;
            s.credit464[s.credit_cursor484]={1,in.receiver_seat};
            s.credit_cursor484=u8((s.credit_cursor484+1)%8);
            s.receiver7d0=in.credit_seat;s.receiver7d1=15;
        }
        s.credit4f4=u16(std::min(999,s.credit4f4+1));s.credit4f8=60;
    }
    // 2EFDC is reached even when the preceding credit block was skipped.
    s.team_total=u16(s.team_total+std::max(1,s32(f32(row.charge5*tier))));
    if(!borg_melee_angles(row,in.direction,&next.angles))return false;
    if(!(dst.flags1da&2)&&!masked&&row.power){
        if(in.defense.hp_cap!=before.max1c4||in.credit.hp_cap>32767||(behaviour&0x04000000u))return false;
        BattleAreaAmountInput amount{row.power,BattleAreaAmountRoute::Fighter,BattleAreaAmountRelation::OpposingTeam,
                                     in.carrier_c4,in.receiver_b4,in.matchup,tier};
        if(!battle_area_amount_propose(amount,in.credit,in.defense,&next.amount)||next.amount.requested_hp>32767)
            return false;
    }
    if(!in.scene_hold1f){
        const u16 requested=next.amount.requested_hp;
        s.credit418+=requested;s.receiver41c+=requested;
        if(s.current1c6){
            next.write_hp=true;s.previous1c8=s.current1c6;
            s.current1c6=s16(std::max(0,s.current1c6-requested));
            next.reaches_zero=!s.current1c6;
        }
    }
    s.counters.flags6fd=dst.flags6fd;
    if(!battle_reaction_counters(s.current1c6,in.carrier_c4,in.receiver_b4,row.impact2,row.wear4,row.charge5,
                                 s.counters,&next.reaction))return false;
    s.counters=next.reaction.fields;dst.flags6fd=s.counters.flags6fd;
    *out=next;return true;
}

struct BorgMeleeImpact {
    u8 visual2af=0,sound2ae=0;
    std::optional<u8> visual_request,sound_lane;
};
// Ordinary tail, 2F850..2F894. 19550 receives the actual
// sender and the pair point. 2FC18 selects the lane; the shared audio
// owner still has to look up the receiver's render index and parity.
// Special blocked impacts use different helpers and are excluded.
namespace borg_melee_detail {
inline bool ordinary_impact(const BorgMeleeContact& contact,u8 visual2af,u8 sound2ae,f32 size7fc,BorgMeleeImpact* out){
    const auto& row=contact.sender.row;
    if(!out||(contact.receiver.flags1da&2)||row.flags10!=1||row.flags12||
       !source_intersection_detail::valid(contact.point))return false;
    BorgMeleeImpact next{visual2af,sound2ae,{},{}};
    if(row.visual9!=255){
        if(!visual2af){
            if(row.visual9<1||row.visual9>4)return false;
            next.visual_request=row.visual9;next.visual2af=4;
        }
        if(!sound2ae&&row.sound_a!=255){
            if(row.sound_a!=0x80||!std::isfinite(size7fc))return false;
            next.sound_lane=u8((size7fc>1.5f)+(size7fc>2.5f)+(size7fc>3.5f));next.sound2ae=4;
        }
    }
    *out=next;return true;
}
}
inline bool borg_melee_impact(const BorgMeleeResponse& response,u8 visual2af,u8 sound2ae,
                              f32 size7fc,BorgMeleeImpact* out){
    return response.reaction.visited&&!response.reaches_zero&&response.ledger.current1c6>0&&
           borg_melee_detail::ordinary_impact(response.contact,visual2af,sound2ae,size7fc,out);
}
} // namespace gf
