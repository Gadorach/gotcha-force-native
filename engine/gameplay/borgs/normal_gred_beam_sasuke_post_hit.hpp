#pragma once
#include "engine/gameplay/battle_reaction_counters.hpp"
#include "engine/gameplay/borgs/normal_gred_beam_sasuke_damage_tables.hpp"

namespace gf {
using GRedBeamSasukeReceiverCounters=BattleReactionCounters;
using GRedBeamSasukeReactionPlan=BattleReactionCounterPlan;
// Ordinary, unbuffed Sasuke scalar tail at 2F304..2F444. These
// receiver counters are not HP, a selected reaction, or a KO outcome.
inline bool normal_gred_beam_sasuke_reaction_tail(NormalGRedNeutralBSource source,
    const GRedBeamSasukeContactPrefix& contact,u8 receiver_slot,s16 hp_after,f32 beam_c4,f32 receiver_b4,
    const GRedBeamSasukeReceiverCounters& in,GRedBeamSasukeReactionPlan* out){
    if(!out||!source.reviewed()||receiver_slot>=6||receiver_slot==source.slot||
       contact.beam_receiver290!=receiver_slot||contact.credit_receiver290!=receiver_slot||
       contact.receiver_impact704||contact.receiver_reaction702!=4||contact.receiver_binding71a!=2||
       in.flags6fd!=contact.receiver_flags6fd||hp_after<0)return false;
    return battle_reaction_counters(hp_after,beam_c4,receiver_b4,50,50,50,in,out);
}

struct GRedBeamSasukePostHitInput {
    bool reviewed_post_contact_declared=false;
    u32 credit_total418=0,receiver_total41c=0;
    GRedBeamSasukeReceiverCounters receiver;
};
struct GRedBeamSasukePostHitPlan {
    GRedBeamSasukeHealthPlan health;
    GRedBeamSasukeReactionPlan reaction;
    u32 credit_total418=0,receiver_total41c=0;
    u8 credit_slot=255,receiver_slot=255;
    bool stat_write=false,request_ko_continuation=false;
};
// Detached ordinary after-hit proposal. Positive raw amount goes to
// the two stats before the HP clamp; zero crossing selects a different
// continuation. This publishes neither the counters nor the KO/effects.
inline bool normal_gred_beam_sasuke_post_hit(NormalGRedNeutralBSource source,
    const GRedBeamSasukeContactPrefix& contact,const GRedBeamSasukeHealthInput& health,
    const GRedBeamSasukeTableSample& sample,const GRedSasukeDamageTable& table,
    const GRedBeamSasukePostHitInput& in,GRedBeamSasukePostHitPlan* out){
    GRedBeamSasukeTableIndices checked;
    if(!out||!in.reviewed_post_contact_declared||sample.credit_slot!=source.slot||sample.receiver_slot!=health.receiver_slot||
       !normal_gred_beam_sasuke_table_indices(sample,&checked)||in.receiver.tier6ca!=sample.receiver_tier6ca||
       in.receiver.behaviour5e0!=health.receiver_behaviour5e0||in.receiver.flags6fd!=contact.receiver_flags6fd||
       (health.receiver_flags1da&2u))return false;
    GRedBeamSasukePostHitPlan next;
    if(!normal_gred_beam_sasuke_health_from_tables(source,contact,health,sample,table,&next.health))return false;
    next.credit_slot=source.slot;next.receiver_slot=health.receiver_slot;
    next.credit_total418=in.credit_total418;next.receiver_total41c=in.receiver_total41c;
    if(next.health.amount>0&&!health.scene_hp_hold1f){
        next.stat_write=true;next.credit_total418+=u32(next.health.amount);next.receiver_total41c+=u32(next.health.amount);
    }
    next.request_ko_continuation=next.health.reaches_zero;
    if(!normal_gred_beam_sasuke_reaction_tail(source,contact,health.receiver_slot,next.health.current1c6,
                                              health.beam_relative_c4,health.receiver_b4,in.receiver,&next.reaction))return false;
    *out=next;return true;
}
}
