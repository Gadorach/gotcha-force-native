#include <array>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include "engine/gameplay/battle_area_amount.hpp"

namespace {
using namespace gf;
using Route=BattleAreaAmountRoute;
using Relation=BattleAreaAmountRelation;
using Bank=BattleAreaAmountBank;
using Input=BattleAreaAmountInput;
using Proposal=BattleAreaAmountProposal;
using Ladder=std::array<f32,kBorgDamageLadderCells>;

void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"area amount: %s\n",why);std::abort();}
}
void owned(){
    Ladder hp{},force{},receive_hp{},receive_force{};
    for(auto* row:{&hp,&force,&receive_hp,&receive_force})row->fill(1);
    Bank credit{1,1,hp,force,220,220,150,300},defense{1,1,receive_hp,receive_force,220,220,0,300};
    Input hit{20,Route::Fighter,Relation::SameTeam,1,1,1};
    Proposal out;
    hp[0]=5;receive_hp[0]=2;force[16]=.5f;receive_force[31]=2;
    check(battle_area_amount_propose(hit,credit,defense,&out)&&out.requested_hp==10&&out.pre_matchup==10&&
          out.credit==BattleAreaAmountCells{{},16}&&out.defense==BattleAreaAmountCells{0,31},
          "skip credit HP above 200 but project defender HP from raw power; Force stays independent");
    hit.carrier_relative=2;
    check(battle_area_amount_propose(hit,credit,defense,&out)&&out.requested_hp==15&&out.defense.hp==0,
          "carrier relative scaling cannot change the raw-HP projection cell");
    hit.raw_hp=19;
    check(battle_area_amount_propose(hit,credit,defense,&out)&&!out.defense.hp&&out.defense.force==31,
          "the defender HP cutoff does not skip its Force cell");
    hit.raw_hp=20;hit.carrier_relative=1;hit.route=Route::LinkedPlacement;hit.matchup.reset();
    check(battle_area_amount_propose(hit,credit,defense,&out)&&!out.pre_matchup&&out.requested_hp==10,
          "a linked placement keeps its supplied defense but does not apply a model matchup");
    hit.quarter_exempt=true;
    check(battle_area_amount_propose(hit,credit,defense,&out)&&out.requested_hp==40,
          "team-quarter exemption is distinct from selecting the linked role");

    auto last=out;
    hit.matchup=1;
    check(!battle_area_amount_propose(hit,credit,defense,&out)&&out==last,
          "a linked placement with a matchup is unsupported and leaves the request intact");
    hit.route=Route::Fighter;hit.matchup.reset();
    check(!battle_area_amount_propose(hit,credit,defense,&out)&&out==last,"fighter route requires an explicit model matchup");
    hit.matchup=1;defense.force_cap=0;
    check(!battle_area_amount_propose(hit,credit,defense,&out)&&out==last,"zero Force cap refuses, not a neutral lookup");
    defense.force_cap=300;
    receive_hp[0]=std::numeric_limits<f32>::quiet_NaN();
    check(!battle_area_amount_propose(hit,credit,defense,&out)&&out==last,"invalid selected coefficient refuses transactionally");
    hit.raw_hp=0;
    check(battle_area_amount_propose(hit,{},{},&out)&&out==Proposal{},"zero raw bypasses row access and the positive-base minimum");

    hp.fill(1);force.fill(1);receive_hp.fill(1);receive_force.fill(1);
    credit.setting_factor=1.25f;credit.rank_factor=1.8f;defense.setting_factor=2;
    hit={6,Route::Fighter,Relation::OpposingTeam,1,1,1};
    check(battle_area_amount_propose(hit,credit,defense,&out)&&out.requested_hp==27&&
          f32_to_bits(out.before_minimum)==0x41D80000u,"ordered multiplies land on 27 instead of reordered 26.999998");
    credit.setting_factor=credit.rank_factor=defense.setting_factor=1;
    hit.raw_hp=9;hit.carrier_relative=bits_to_f32(0x3E4CCCCDu);
    check(battle_area_amount_propose(hit,credit,defense,&out)&&out.pre_matchup&&f32_to_bits(*out.pre_matchup)==0x40ACCCCCu,
          "carrier relative multiply must round before adding the base");
    hit.raw_hp=1;hit.carrier_relative=1;hit.tier=.25f;
    check(battle_area_amount_propose(hit,credit,defense,&out)&&out.requested_hp==1&&out.before_minimum==.25f,
          "positive raw selects the explicit final minimum");
    last=out;
    hit.raw_hp=256;hit.tier=1;credit.setting_factor=defense.setting_factor=16;
    check(!battle_area_amount_propose(hit,credit,defense,&out)&&out==last,"out-of-range result must not saturate or wrap");
}

f32 read_word(){
    std::string token;
    u32 word=0;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded comparison word");
    const auto parse=std::from_chars(token.data(),token.data()+token.size(),word,16);
    check(parse.ec==std::errc{}&&parse.ptr==token.data()+token.size(),"hex comparison word");
    return bits_to_f32(word);
}
u32 read_unsigned(u32 maximum){
    u32 word=0;
    check(bool(std::cin>>word)&&word<=maximum,"bounded comparison integer");
    return word;
}
Bank read_bank(Ladder& hp,Ladder& force){
    auto mirror=u16(read_unsigned(65535)),cap=u16(read_unsigned(65535));
    auto f=read_unsigned(1u<<24),fc=read_unsigned(1u<<24);
    const auto setting=read_word(),rank=read_word();
    for(auto& v:hp)v=read_word();
    for(auto& v:force)v=read_word();
    return {setting,rank,hp,force,mirror,cap,f,fc};
}
std::optional<u8> cell(){
    const auto n=read_unsigned(kBorgDamageLadderCells);
    return n==kBorgDamageLadderCells?std::nullopt:std::optional{u8(n)};
}
void observed(){
    for(unsigned i=0;i<36;++i){
        Input hit;
        hit.raw_hp=u16(read_unsigned(65535));
        hit.route=read_unsigned(1)?Route::LinkedPlacement:Route::Fighter;
        hit.relation=read_unsigned(1)?Relation::SameTeam:Relation::OpposingTeam;
        hit.tier_exempt=read_unsigned(1)!=0;hit.quarter_exempt=read_unsigned(1)!=0;
        hit.carrier_relative=read_word();hit.defender_relative=read_word();
        const auto matchup=read_word();hit.tier=read_word();
        if(hit.route==Route::Fighter)hit.matchup=matchup;
        else check(f32_to_bits(matchup)==0,"no linked-placement model coefficient");
        Ladder ch{},cf{},dh{},df{};
        const auto credit=read_bank(ch,cf),defense=read_bank(dh,df);
        const auto expected=read_unsigned(65535);const auto prefix=read_word(),numeric=read_word();
        const BattleAreaAmountCells credit_cells{cell(),cell()},defense_cells{cell(),cell()};
        Proposal result;
        if(!battle_area_amount_propose(hit,credit,defense,&result)||result.requested_hp!=expected||
           result.credit!=credit_cells||result.defense!=defense_cells||
           bool(result.pre_matchup)!=(hit.route==Route::Fighter&&hit.raw_hp!=0)||
           f32_to_bits(result.pre_matchup.value_or(0))!=f32_to_bits(prefix)||
           f32_to_bits(result.before_minimum)!=f32_to_bits(numeric)){
            std::fprintf(stderr,"source area amount row %u: requested %u, expected %u\n",i,result.requested_hp,expected);
            check(false,"exact selected amount input result");
        }
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact source packet extent");
    std::puts("Area amount: 4 retained and 32 discarded input matches PASS");
}
} // namespace

int main(int argc,char** argv){
    owned();
    if(argc==2&&std::string_view(argv[1])=="--source-area-amount")observed();
    else check(argc==1,"expected no arguments or --source-area-amount with qualified words");
}
