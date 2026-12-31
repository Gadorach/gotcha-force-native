#include <cstdio>
#include <cstdlib>
#include "engine/assets/battle_roster_preset.hpp"

namespace {
using namespace gf;
void check(bool valid,const char* message){
    if(!valid){std::fprintf(stderr,"roster preset: %s\n",message);std::exit(1);}
}
}

int main(){
    const std::string text="GFROSTER 1\r\n# Atelier \xc3\xa9\r\nstage=example:workshop\r\n"
        "fighter=0|example:flight-stick|normal|west\r\nfighter=1|example:jump-stick|clear|east\r\n"
        "fighter=1|example:jump-stick|normal|east-rear";
    BattleRosterPreset parsed;
    std::string error;
    check(battle_roster_read_preset(text,&parsed,&error),"valid three-fighter CRLF preset");
    check(parsed.stage=="example:workshop"&&parsed.fighters.size()==3&&
           !parsed.damage_indices&&parsed.fighters[1].variant=="clear"&&
           parsed.fighters[2]==BattleRosterPresetFighter{1,"example:jump-stick","normal","east-rear"},
          "ordered slots retain explicit variants and markers; admissibility is separate");
    const auto previous=parsed;
    const auto bad=[&](std::string invalid){
        check(!battle_roster_read_preset(invalid,&parsed,&error)&&parsed==previous&&!error.empty(),
              "invalid preset must not overwrite a previously validated value");
    };
    bad("GFROSTER 2\n");
    bad(text.substr(0,text.find("\r\nfighter=1|example:jump-stick|normal")));
    bad(text.substr(0,text.find("stage="))+text.substr(text.find("fighter=")));
    bad(text+"\nstage=example:other");
    bad(text+"\nfighter=0|example:flight-stick|normal|west");
    bad(text+"\nfighter=0|example:flight-stick||west-outer");
    bad(text+"\nfighter=0|../model.hsd|normal|west-outer");
    bad(text+"\nfighter=2|example:flight-stick|normal|west-outer");
    bad(text+"\nfighter=0|example:flight-stick|normal|west-outer|extra");
    bad(text+"\nsave=/tmp/save");
    for(const auto* value:{"0","6","02","two",""})bad(text+"\nrounds-to-win="+value);
    bad(text+"\nrounds-to-win=2\nrounds-to-win=3");
    for(const auto* value:{"0","601","01","1.5","+1","-1"," 1",""})bad(text+"\nround-seconds="+value);
    bad(text+"\nround-seconds=1\nround-seconds=2");
    for(const auto* value:{"0","3","01","one",""})bad(text+"\nlocals="+value);
    bad(text+"\nlocals=1\nlocals=2");
    for(const auto* value:{"","7,7","7,7:0","7,7:0,0","7,7:0,0,0,0",
                           "32,7:0,0,0","7:0,0,0","7,7:0,0,8","7,7:0,0,0:",
                           "7,7:0,0,0:0,1","7,7:0,0,0:0,1,2","7,7:0,0,0:0,1,1,",
                           "7,7:0,0,0:0,1,1:0","7,7:+0,0,0","7,7:0,,0,0"})
        bad(text+"\ndamage-indices="+value);
    bad(text+"\ndamage-indices=7,7:0,0,0\ndamage-indices=7,7:0,0,0:0,0,1");
    for(const auto* row:{"0|0|9","4|0|9","2|0|9","1|65536|9","1|+0|9","1|-1|9","1|0|600",
                         "1|0|-1","1|auto|start","1|0","1|0|9|extra","01|0|9"})
        bad(text+"\nopening-pose="+row);
    bad(text+"\nopening-pose=3|0|9\nopening-pose=3|auto|0");
    bad(text+"\n# invalid \xc0\xaf");
    bad(text+std::string(kBattleRosterPresetBytes,'\n'));
    auto swapped=text;
    swapped[swapped.find("fighter=")+8]='1';
    bad(swapped);
    auto coop=text;
    coop[coop.find("fighter=1")+8]='0';
    auto no_opponents=coop;
    no_opponents[no_opponents.find("fighter=1")+8]='0';
    bad(no_opponents);
    bad(coop+"\nfighter=0|example:flight-stick|normal|west-outer\nfighter=0|example:flight-stick|normal|west-rear");
    const auto third_enemy=text+"\nfighter=1|example:jump-stick|normal|east-outer";
    bad(third_enemy+"\nfighter=1|example:jump-stick|normal|east-far");
    const auto full=third_enemy+"\nfighter=0|example:flight-stick|normal|west-rear"
                                "\nfighter=0|example:flight-stick|normal|west-outer";
    bad(full+"\nfighter=0|example:flight-stick|normal|west-far");
    check(battle_roster_read_preset(full,&parsed,&error)&&parsed.fighters.size()==6&&error.empty(),
          "exact capacity of three fighters per team accepted");
    check(battle_roster_read_preset(full+"\ndamage-indices=31,31:7,7,7,7,7,7:1,1,1,1,1,1",&parsed,&error)&&
          parsed.damage_indices&&parsed.damage_indices->valid(6),"full damage row fits the six-actor preset");
    check(battle_roster_read_preset(coop,&parsed,&error)&&!parsed.rounds_to_win&&parsed.fighters[0].team==0&&parsed.fighters[1].team==0&&
          parsed.fighters[2].team==1,"co-op preserves the first two local slots and requires an opposing CPU");
    check(battle_roster_read_preset(coop+"\nrounds-to-win=2",&parsed,&error)&&parsed.rounds_to_win==2,
          "preset can opt in to a bounded series");
    check(battle_roster_read_preset(coop+"\nround-seconds=1",&parsed,&error)&&parsed.round_seconds==1&&!parsed.rounds_to_win,
          "single rounds can set a timer without scoring a series");
    check(battle_roster_read_preset(coop+"\nround-seconds=600\nrounds-to-win=2",&parsed,&error)&&
          parsed.round_seconds==600&&parsed.rounds_to_win==2,"timer and series are independent options");
    check(parsed.locals==2&&battle_roster_read_preset(coop+"\nlocals=1",&parsed,&error)&&parsed.locals==1&&
          parsed.fighters[1].team==0&&parsed.fighters[2].team==1,
           "one-local preset preserves the ordered ally and opponent slots; omitted locals still means two");
    check(battle_roster_read_preset(coop+"\nopening-pose=1|16384|start\nopening-pose=3|0|9",&parsed,&error)&&
          parsed.opening_pose[0]==BattleOpeningPose{16384,{}}&&!parsed.opening_pose[1].declared()&&
          parsed.opening_pose[2]==BattleOpeningPose{0,9},"opening pose is physical, bounded and independent of team or aim");
    check(battle_roster_read_preset(coop+"\nopening-pose=3|auto|0",&parsed,&error)&&
          parsed.opening_pose[2]==BattleOpeningPose{{},0},"explicit zero idle seed is not an omitted declaration");
    check(battle_roster_read_preset(coop+"\ndamage-indices=0,31:1,2,7",&parsed,&error)&&
          parsed.damage_indices&&parsed.damage_indices->settings==std::array<u8,2>{0,31}&&
          parsed.damage_indices->ranks[1]==2&&parsed.damage_indices->rank_count==3&&
          parsed.damage_indices->bank_count==0,"preset can use indexed roles without overriding team banks");
    const auto team_keyed=parsed;
    check(battle_roster_read_preset(coop+"\ndamage-indices=0,31:1,2,7:0,1,0",&parsed,&error)&&
          parsed.damage_indices&&parsed.damage_indices->bank_count==3&&parsed.damage_indices->banks[1]==1&&
          parsed.damage_indices->banks[2]==0&&parsed.fighters==team_keyed.fighters&&parsed!=team_keyed,
          "bank-only edits preserve slot order but change the preset's identity");
    BattleMvpDamageIndices direct;
    check(battle_read_damage_indices("7,7:0,0:0,1",&direct)&&direct.valid(2),
          "shared parser also admits an indexed duel for the CLI");
    const auto admitted=direct;
    check(!battle_read_damage_indices("7,7:0,0:0",&direct)&&direct==admitted,
          "failed bank parse must not publish a partial row");
    const auto pair=text.substr(0,text.find("\r\nfighter=1|example:jump-stick|normal"));
    const auto normal_pair=std::string(pair).replace(pair.find("|clear|"),7,"|normal|");
    const std::string pools="\nko-force=180,180",reserve="\nreserve=p2|example:spare|normal|neutral-attack-v1";
    std::vector<BattleRosterPresetReserve> expected_reserves{{1,"example:spare","normal"}};
    check(battle_roster_read_preset(normal_pair+pools+reserve,&parsed,&error)&&parsed.fighters.size()==2&&
          parsed.reserves==expected_reserves&&
          parsed.ko_force==BattleKoForcePools{180,180},
          "two live fighters plus one exact detached reserve use the named startup policy");
    const auto tail="\nreserve=p2|example:tail|normal|neutral-attack-v1";
    expected_reserves.push_back({1,"example:tail","normal"});
    check(battle_roster_read_preset(normal_pair+pools+reserve+tail,&parsed,&error)&&
          parsed.reserves==expected_reserves,
          "two rows preserve authored FIFO order on one physical seat");
    const auto reserve_preset=parsed;
    for(const auto& invalid:{normal_pair+pools,normal_pair+reserve,pair+pools+reserve,text+pools+reserve,
                             normal_pair+pools+reserve+reserve,normal_pair+pools+pools+reserve,
                             normal_pair+pools+reserve+tail+"\nreserve=p2|example:third|normal|neutral-attack-v1",
                             normal_pair+pools+reserve+"\nreserve=p1|example:tail|normal|neutral-attack-v1",
                             normal_pair+pools+reserve+"\nlocals=1",normal_pair+pools+reserve+"\nround-seconds=3",
                             normal_pair+pools+reserve+"\nrounds-to-win=2",normal_pair+pools+reserve+"\ndamage-indices=7,7:0,0",
                             normal_pair+pools+reserve+"\nopening-pose=2|0|start",
                             normal_pair+pools+"\nreserve=p2|example:jump-stick|normal|neutral-attack-v1",
                             normal_pair+pools+"\nreserve=p3|example:spare|normal|neutral-attack-v1",
                             normal_pair+pools+"\nreserve=p1|example:spare|normal|immediate",
                             normal_pair+pools+"\nreserve=p1|example:spare|clear|neutral-attack-v1"})
        check(!battle_roster_read_preset(invalid,&parsed,&error)&&parsed==reserve_preset,
              "refuse unsupported reserve shape without mutation");
}
