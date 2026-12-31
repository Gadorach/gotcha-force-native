#pragma once
#include "engine/assets/battle_ko_force.hpp"
#include "engine/gameplay/battle_neutral_bank.hpp"
#include "engine/gameplay/borg_melee_resolve.hpp"

namespace gf {
// 55AF8..55BE4. The ordinary unit-scale actor pauses all three clocks
// while bit 24 is set. Impact and tier resets are independent of wear.
inline void battle_neutral_counter_visit(BattleReactionCounters& c,f32 rate){
    if(c.behaviour5e0&0x01000000u)return;
    const auto expired=[&](f32& timer){
        if(timer<=0)return false;
        timer=f32(timer-rate);
        if(timer>0)return false;
        timer=0;return true;
    };
    if(expired(c.timer684))c.remaining6c2=c.restore6be;
    if(expired(c.timer688))c.impact6c6=c.threshold6c4;
    if(expired(c.timer68c)){c.progress6c8=0;c.tier6ca=0;}
}

// In a two-seat duel there is exactly one credit actor for each receiver.
// This association is invalid in teams, linked bodies and replacement rounds.
struct BattleNeutralPair {
    BorgMeleeContact contact;
    BorgMeleeDirection direction;
    unsigned observation=0;
    u32 retained=0,tracked=0;
    u8 sender_mask=0;
    f32 reference_y=0;
};
struct BattleNeutralSide {
    BorgMeleeLedger ledger;
    CollisionContactState reset;
    u8 subtype=0,prior_flags=0,prior_subtype=0;
    void start(const BattleNeutralBank& bank,u16 hp){
        ledger.current1c6=ledger.max1c4=s16(hp);
        ledger.receiver7d0=255;
        ledger.counters={bank.wear,bank.wear,bank.impact,bank.impact};
    }
    void advance(u16 live_hp,const BattleReactionState* reaction){
        // The regular native projectile path continues to own its own
        // credits. Its HP writes are visible to this visit's mirrors.
        ledger.current1c6=s16(live_hp);
        auto& c=ledger.counters;
        c.behaviour5e0=reaction?reaction->motion.flags5e0:0;
        c.flags6fd=0;
        battle_neutral_counter_visit(c,reaction?reaction->rate1dcc:1.f);
        if(ledger.credit4f8)--ledger.credit4f8;
        else ledger.credit4f4=0;
        // 2BBA4..2BBC8: zero on entry clears the previous credit seat.
        if(ledger.receiver7d1)--ledger.receiver7d1;
        else ledger.receiver7d0=255;
        collision_contact_reset(reset,&reset,nullptr);
    }
};
struct BattleNeutralResult {
    BorgMeleeResolution resolved;
    unsigned observation=0;
};
struct BattleNeutralProposal {
    BattleNeutralSide next;
    std::vector<BattleNeutralResult> results;
    BattleReactionEntry entry;
    bool lethal=false;
};
struct BattleNeutralDuel {
    std::array<std::shared_ptr<const BattleNeutralBank>,2> banks;
    std::array<BattleNeutralSide,2> receiving;
    bool first_contact=false;
    // Standalone mode-zero experiment. One physical seat per side, no
    // reserves or persistent rewards. Only the first KO can end the round.
    bool resolve(unsigned receiver,std::span<const BattleNeutralPair> pairs,const std::array<u16,2>& hp,
                 const BattleKoForcePools& force,const BattleKoForcePools& caps,u16 cost,s16 heading,
                 const CharacterMotionVector& root,const BattleReactionState* reaction,BattleNeutralProposal* out)const{
        if(!out||receiver>1||pairs.empty()||!cost||cost>32767||!banks[0]||!banks[1])return false;
        const unsigned owner=1-receiver;
        const auto& source=*banks[owner];
        const auto& target=*banks[receiver];
        BattleNeutralProposal proposal;
        auto& next=proposal.next;
        next=receiving[receiver];
        auto& ledger=next.ledger;
        ledger.first_contact_seen=first_contact;
        if(reaction)ledger.counters.behaviour5e0=reaction->motion.flags5e0;
        BorgMeleeResponseInput visit;
        visit.ordinary=true;visit.credit_seat=u8(owner);visit.receiver_seat=u8(receiver);
        visit.carrier_c4=visit.receiver_b4=1;
        visit.credit=source.rates[2*owner].select(hp[owner],receiving[owner].ledger.max1c4,force[owner],caps[owner]);
        visit.defense=target.rates[2*receiver+1].select(hp[receiver],ledger.max1c4,force[receiver],caps[receiver]);
        visit.matchup=source.against(target.model);visit.tiers=target.tiers;
        if(!visit.matchup)return false;
        for(const auto& pair:pairs){
            if(proposal.lethal||pair.contact.receiver.actor!=receiver+1||pair.contact.sender.credit!=owner+1||
               pair.contact.sender.team!=owner||pair.contact.receiver.team!=receiver)return false;
            auto contact=pair.contact;
            contact.receiver.flags6fd|=ledger.counters.flags6fd;
            ledger.sender_mask2ad=pair.sender_mask;ledger.receiver40c=pair.tracked;
            visit.direction=pair.direction;visit.retained_actor_cc=pair.retained;
            BorgMeleeKoInput ko;
            static const StoryRewardCounters empty{};
            ko.rewards=&empty;ko.single_key_declared=true;
            ko.credit_actor=owner+1;ko.receiver_actor=receiver+1;
            auto& debit=ko.cost;
            debit.direct_mode_zero_declared=true;debit.context32=0;debit.debit108=1;
            debit.credit_slot=debit.credit_team88=u8(owner);
            debit.receiver_slot=debit.receiver_team88=u8(receiver);
            debit.receiver_cost4aa=s16(cost);debit.receiver_team_remaining118=force[receiver];
            debit.credit_team_bonus=ledger.team_total;
            ko.observers.six_physical_slots_declared=true;
            ko.observers.slots[owner]={1,u8(owner),u8(owner),ledger.credit_cursor484};
            ko.observers.slots[owner].queue464=ledger.credit464;
            ko.observers.slots[receiver]={1,u8(receiver),u8(receiver)};
            ko.tally={true,u8(owner),u8(receiver),0,0,0,0,0,0,target.model,{0xc3,1}};
            auto& result=proposal.results.emplace_back();
            result.observation=pair.observation;
            auto& cues=next.reset.retained;
            if(!borg_melee_resolve(contact,visit,ledger,{cues.timer2af,cues.timer2ae,1,true},&ko,&result.resolved))
                return false;
            const auto& hit=result.resolved;
            ledger=hit.response.ledger;proposal.lethal=hit.response.reaches_zero;
            next.reset.field1da=hit.response.contact.receiver.flags1da;
            cues.timer2af=hit.cues.visual2af;cues.timer2ae=hit.cues.sound2ae;
        }
        if(!proposal.lethal){
            const auto& last=proposal.results.back().resolved.response;
            BattleReactionSelectionInput pick;
            pick.ordinary_pass=true;pick.class3=pick.class4=0;
            pick.selector=target.selector;pick.primary=target.primary;pick.secondary=target.secondary;
            pick.hp1c6=ledger.current1c6;pick.flags1da=last.contact.receiver.flags1da;
            pick.seat_bit3e5=u8(1u<<receiver);pick.scale_b4=1;pick.counters=ledger.counters;
            pick.subtype6fe=next.subtype;pick.prior_flags6ff=next.prior_flags;pick.prior_subtype700=next.prior_subtype;
            pick.contact_y=last.contact.point[1];pick.reference_y=pairs.back().reference_y;
            auto& entry=proposal.entry;
            auto& choice=entry.selection;
            if(!battle_reaction_select(pick,&choice)||!choice.interrupt||!choice.dispatch_now)return false;
            next.subtype=choice.subtype6fe;next.prior_flags=choice.prior_flags6ff;
            next.prior_subtype=choice.prior_subtype700;ledger.counters=choice.counters;
            entry.position=root;entry.body72=heading;
            entry.angles={last.angles.yaw284,last.angles.pitch282};
            entry.rank71c=last.contact.receiver.rank71c;entry.reaction702=s8(last.contact.receiver.reaction702);
            entry.carrier298=last.receiver298;entry.receiver_c4=entry.scale_b4=entry.pose_delta1dc8=1;
            entry.previous=BattleReactionPrevious{};
        }
        *out=std::move(proposal);return true;
    }
};
} // namespace gf
