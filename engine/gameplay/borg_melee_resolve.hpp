#pragma once
#include "engine/gameplay/battle_ko_tally.hpp"
#include "engine/gameplay/borg_melee_response.hpp"

namespace gf {
// Physical records and +3E4 seats can differ. The caller supplies the
// pre-contact snapshot, including the shared credit ring and team tally.
struct BorgMeleeKoInput {
    BattleKoInput cost;
    BattleKoObserverSnapshot observers;
    BattleKoTallyInput tally;
    const StoryRewardCounters* rewards=nullptr;
    u32 credit_actor=0,receiver_actor=0;
    bool single_key_declared=false;
};
struct BorgMeleeKo {
    BattleKoPlan cost;
    BattleKoObserverPlan observers;
    BattleKoTallyPlan tally;
};
struct BorgMeleeCueInput {
    u8 visual2af=0,sound2ae=0;
    f32 size7fc=0;
    bool default_block_declared=false;
};
struct BorgMeleeBlock {
    u32 parent=0;
    u8 variant=0,definition=2;
    std::array<f32,3> point{};
    std::optional<u8> sound_id;
};
struct BorgMeleeResolution {
    BorgMeleeResponse response;
    BorgMeleeImpact cues;
    std::optional<BorgMeleeBlock> block;
    std::optional<BorgMeleeKo> knockout;
};
namespace borg_melee_detail {
// 2F200 -> 2F8DC, then 2F298 -> 18214C and 2F2FC. Only the
// mode-zero, unlinked, single normal model award path is declared.
inline bool knockout(const BorgMeleeKoInput& in,const BorgMeleeResponseInput& visit,
                     const BorgMeleeLedger& before,BorgMeleeResponse& hit,BorgMeleeKo& result){
    auto cost=in.cost;
    auto observers=in.observers;
    auto& ledger=hit.ledger;
    if(!in.single_key_declared||!in.rewards||!hit.reaches_zero||!hit.write_hp||hit.reaction.visited||
       ledger.current1c6||ledger.previous1c8<=0||hit.amount.requested_hp<ledger.previous1c8||
       in.credit_actor!=hit.contact.sender.credit||in.receiver_actor!=hit.contact.receiver.actor||
       cost.credit_team88!=hit.contact.sender.team||cost.receiver_team88!=hit.contact.receiver.team||
       cost.credit_slot>=6||cost.receiver_slot>=6||cost.credit_team_bonus!=before.team_total)return false;
    auto& credit=observers.slots[cost.credit_slot];
    const auto& receiver=observers.slots[cost.receiver_slot];
    if(!credit.active00||!receiver.active00||credit.team88!=cost.credit_team88||receiver.team88!=cost.receiver_team88||
       credit.slot3e4!=visit.credit_seat||receiver.slot3e4!=visit.receiver_seat||
       credit.cursor484!=before.credit_cursor484||credit.queue464!=before.credit464)return false;
    // These are aliases of the fields just updated by 2EDF0 and 2F050.
    cost.credit_team_bonus=ledger.team_total;
    credit.cursor484=ledger.credit_cursor484;credit.queue464=ledger.credit464;
    if(!battle_ko_prefix(cost,&result.cost)||!battle_ko_observers(result.cost,observers,&result.observers)||
       !battle_ko_single_tally(result.observers,*in.rewards,in.tally,&result.tally))return false;
    result.cost.observer_scan_pending=false;
    const auto& final_credit=result.observers.slots[cost.credit_slot];
    ledger.credit464=final_credit.queue464;ledger.credit_cursor484=final_credit.cursor484;
    ledger.team_total=result.cost.credit_team_bonus;
    return true;
}
}

// Publish one proposal only after all required continuations succeed.
// No allocation, playback, scene transition or persistent reward write.
inline bool borg_melee_resolve(const BorgMeleeContact& contact,const BorgMeleeResponseInput& visit,
                               const BorgMeleeLedger& before,const BorgMeleeCueInput& cues,
                               const BorgMeleeKoInput* ko,BorgMeleeResolution* out){
    BorgMeleeResolution next;
    auto& hit=next.response;
    if(!out||before.current1c6<=0||!source_intersection_detail::valid(contact.point)||
       !borg_melee_response(contact,visit,before,&hit))return false;
    if(hit.reaches_zero&&(!ko||!borg_melee_detail::knockout(*ko,visit,before,hit,next.knockout.emplace())))return false;
    if(hit.contact.receiver.flags1da&2){
        // 2F56C..2F678: the default blocked route always calls DB250
        // for a non-FF visual. It bypasses the ordinary +2AF latch.
        if(!hit.reaction.visited||contact.sender.actor==contact.sender.credit)return false;
        next.cues.visual2af=cues.visual2af;next.cues.sound2ae=cues.sound2ae;
        if(contact.sender.row.visual9!=255){
            if(!cues.default_block_declared)return false;
            auto& block=next.block.emplace();
            block.parent=contact.receiver.actor;block.point=contact.point;
            if(!cues.sound2ae){block.sound_id=38;next.cues.sound2ae=4;}
        }
    }else if(!borg_melee_detail::ordinary_impact(hit.contact,cues.visual2af,cues.sound2ae,cues.size7fc,&next.cues))
        return false;
    *out=next;return true;
}
} // namespace gf
