#pragma once
#include <cmath>
#include <optional>
#include <span>
#include "engine/assets/borg_gameplay_profile.hpp"

namespace gf {

enum class BattleAreaAmountRoute:u8 {Fighter,LinkedPlacement};
enum class BattleAreaAmountRelation:u8 {SameTeam,OpposingTeam};
struct BattleAreaAmountBank {
    // The caller resolves the actor bank, selectors, setting and rank.
    // The amount step chooses cells from those rows using the visit mirrors.
    f32 setting_factor=1,rank_factor=1;
    std::span<const f32> hp_ladder{},force_ladder{};
    u16 mirrored_hp=0,hp_cap=0;
    u32 mirrored_force=0,force_cap=0;
};
struct BattleAreaAmountInput {
    u16 raw_hp=0;
    BattleAreaAmountRoute route=BattleAreaAmountRoute::Fighter;
    BattleAreaAmountRelation relation=BattleAreaAmountRelation::OpposingTeam;
    f32 carrier_relative=1,defender_relative=1;
    std::optional<f32> matchup;
    f32 tier=1;
    bool tier_exempt=false,quarter_exempt=false;
};
struct BattleAreaAmountCells {
    std::optional<u8> hp,force;
    bool operator==(const BattleAreaAmountCells&)const=default;
};
struct BattleAreaAmountProposal {
    u16 requested_hp=0;
    f32 before_minimum=0;
    std::optional<f32> pre_matchup;
    BattleAreaAmountCells credit,defense;
    bool operator==(const BattleAreaAmountProposal&)const=default;
};

namespace battle_area_amount_detail {
inline bool factor(f32 v){return std::isfinite(v)&&v>=0&&v<=16;}
inline bool bank(const BattleAreaAmountBank& value,u16 projection,BattleAreaAmountCells* cells){
    if(value.hp_ladder.size()!=kBorgDamageLadderCells||value.force_ladder.size()!=kBorgDamageLadderCells||
       !value.hp_cap||value.mirrored_hp>value.hp_cap||!factor(value.setting_factor)||!factor(value.rank_factor))
        return false;
    const auto force=borg_damage_force_cell(value.mirrored_force,value.force_cap);
    if(!force||!factor(value.force_ladder[*force]))return false;
    cells->force=u8(*force);
    if(const auto hp=borg_damage_hp_cell(value.mirrored_hp,value.hp_cap,projection);hp){
        if(!factor(value.hp_ladder[*hp]))return false;
        cells->hp=u8(*hp);
    }
    return true;
}
inline f32 relative_delta(f32 scale){return f32(.5f*std::fma(1.f,scale,-1.f));}
} // namespace battle_area_amount_detail

// For an already qualified ordinary outgoing amount route. The caller
// supplies distinct credit and effective defender banks and the relation
// used for quartering; no inference from the actual HP recipient is made.
// Conditional boost/half/divisor lanes and immunity/admission are outside
// this operation. No live HP, token history, credit ledger, or Force write.
// Raw zero has a clean zero result without reading the banks. Invalid
// nonzero operands or a result outside the request range leave out untouched.
inline bool battle_area_amount_propose(const BattleAreaAmountInput& input,const BattleAreaAmountBank& credit,
                                        const BattleAreaAmountBank& defense,BattleAreaAmountProposal* out){
    using namespace battle_area_amount_detail;
    if(!out)return false;
    if(!input.raw_hp){*out={};return true;}
    const bool fighter=input.route==BattleAreaAmountRoute::Fighter;
    if((!fighter&&input.route!=BattleAreaAmountRoute::LinkedPlacement)||
       (input.relation!=BattleAreaAmountRelation::SameTeam&&input.relation!=BattleAreaAmountRelation::OpposingTeam)||
       fighter!=input.matchup.has_value()||(fighter&&!factor(*input.matchup))||
       !factor(input.carrier_relative)||!factor(input.defender_relative)||!factor(input.tier))return false;
    BattleAreaAmountProposal next;
    if(!bank(credit,0,&next.credit)||!bank(defense,input.raw_hp,&next.defense))return false;

    // This inlet adds a separately rounded relative adjustment; it is
    // not base * (1 + delta), nor a contracted base + base * delta.
    const f32 base=input.raw_hp,extra=f32(base*relative_delta(input.carrier_relative));
    f32 value=std::fma(1.f,extra,base);
    value*=credit.setting_factor;
    if(next.credit.hp)value*=credit.hp_ladder[*next.credit.hp];
    value*=credit.force_ladder[*next.credit.force];
    value*=credit.rank_factor;
    if(fighter){
        next.pre_matchup=value;
        value*=*input.matchup;
    }
    value*=defense.setting_factor;
    const f32 relative=f32(1.f/std::fma(1.f,relative_delta(input.defender_relative),1.f));
    value*=relative;
    if(next.defense.hp)value*=defense.hp_ladder[*next.defense.hp];
    value*=defense.force_ladder[*next.defense.force];
    value*=defense.rank_factor;
    if(!input.tier_exempt)value*=input.tier;
    if(input.relation==BattleAreaAmountRelation::SameTeam&&!input.quarter_exempt)value*=.25f;

    if(!std::isfinite(value)||value<0||value>=65536.f)return false;
    next.before_minimum=value;
    next.requested_hp=value<1.f?1:u16(value);
    *out=next;return true;
}

} // namespace gf
