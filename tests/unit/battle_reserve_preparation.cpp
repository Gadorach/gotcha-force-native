#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/battle_reserve_preparation.hpp"
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;

void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"reserve preparation: %s\n",why);std::abort();}
}

std::shared_ptr<const BorgGameplayProfile> profile(unsigned hp){
    const std::string rules="GFBORG-GAMEPLAY 1\nvariant=normal\nhealth="+std::to_string(hp)+R"(
ko-force-cost=90
movement=grounded-v1|5|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
body-record=0
idle=0:0
walk=0:1
air=0:24
dash=0:2
move=opening-slash|b|10|grounded|24|1:1
range=opening-slash|150
melee=opening-slash|9|14|88|38|52|44|12
)";
    auto parsed=std::make_shared<BorgGameplayProfile>();
    check(borg_read_gameplay_profile(rules,parsed.get(),nullptr),"authored normal package");
    return parsed;
}

BattleMvpConfig config(std::shared_ptr<const BorgGameplayProfile> attacker,
                       std::shared_ptr<const BorgGameplayProfile> receiver,unsigned force){
    BattleMvpConfig c;
    c.packages={std::move(attacker),std::move(receiver)};
    c.spawn={BattlePoint{0,0},BattlePoint{0,100}};
    c.ko_force_pools=BattleKoForcePools{180,u16(force)};
    c.round_rule=BattleMvpRoundRule::ForceExhaustion;
    return c;
}

void visit(NativeBattleMvp& world,bool press=false){
    const std::array<GamePadState,2> pads{};
    std::array<BorgBattleInputs,2> inputs{};
    if(press)inputs[0].pressed=inputs[0].held=BorgBattleInputs::b;
    check(world.step_roster(pads,inputs,false),"shared native combat visit");
}

void fight(NativeBattleMvp& world){
    for(unsigned n=1;n<=180&&world.result()==BattleMvpResult::Fighting;++n)
        visit(world,n>=8&&(n-8)%32==0);
}

void refuse_and_freeze(){
    const auto defender=profile(1),reserve=profile(220);
    const auto c=config(profile(60),defender,180);
    NativeBattleMvp world;
    check(world.start(c),"start two physical seats");
    BattleReservePreparation preparation,late,wrong_seat;
    check(!preparation.declare(world,2,"test:third",reserve)&&
          !preparation.declare(world,1,"bad",reserve)&&
          !preparation.declare(world,1,"test:old",defender),"refuse extra seat, invalid identity or old binding");
    auto alternate=std::make_shared<BorgGameplayProfile>(*reserve);
    alternate->variant="alternate";
    check(!preparation.declare(world,1,"test:alternate",alternate),"refuse alternate reserve");
    check(preparation.declare(world,1,"test:reserve",reserve)&&
          wrong_seat.declare(world,0,"test:reserve",reserve)&&
          !preparation.declare(world,1,"test:reserve",reserve)&&
          !preparation.at_boundary(world)&&!preparation.body_prepared(world)&&
          !preparation.prepare_body(world,"test:reserve",reserve,{},{},{},{}),"a declaration is not a prepared or live actor");
    fight(world);
    check(world.result()==BattleMvpResult::ContinuationRequired&&world.tick()==17&&
          preparation.at_boundary(world)&&!wrong_seat.at_boundary(world)&&
          !late.declare(world,1,"test:reserve",reserve),"only the predeclared exact KO boundary may prepare");
    const auto clone=std::make_shared<BorgGameplayProfile>(*reserve);
    check(!preparation.prepare_body(world,"test:reserve",clone,{},{},{},{})&&
          !preparation.prepare_body(world,"test:other",reserve,{},{},{},{})&&
          !preparation.prepare_body(world,"test:reserve",reserve,{},{},{},{})&&
          !preparation.body_prepared(world),"reject substituted definition, foreign ID and invalid body bytes");
    visit(world,true);
    check(world.tick()==17&&world.actor_count()==2&&world.actors()[1].health==0&&
          world.config().packages[1]==defender&&(*world.ko_force_remaining())[1]==90,
          "absent valid delivery cannot touch old seat ownership or Force");
    check(world.start(c),"restart exact same slots and profiles");
    fight(world);
    check(world.tick()==17&&world.result()==BattleMvpResult::ContinuationRequired&&!preparation.at_boundary(world),
          "same tick and package pointer in a new round do not revive an old declaration");
    const auto depleted=config(c.packages[0],defender,90);
    BattleReservePreparation no_force;
    check(world.start(depleted)&&no_force.declare(world,1,"test:reserve",reserve),"declare before exact depletion");
    fight(world);
    check(world.result()==BattleMvpResult::GRedWins&&!no_force.at_boundary(world),"exhaustion win never offers a handoff");
    auto default_rule=c;
    default_rule.round_rule=BattleMvpRoundRule::Elimination;
    check(world.start(default_rule)&&!late.declare(world,1,"test:reserve",reserve),"accounting-only mode has no reserve capability");
}

void installed(const char* root){
    const auto catalogue=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles tau,bomber;
    std::string error;
    const bool ok=pc::load_borg_battle_package(root,catalogue,"gg4e08:0807","normal",&tau,&error)&&
                  pc::load_borg_battle_package(root,catalogue,"gg4e08:0106","normal",&bomber,&error);
    check(ok,error.c_str());
    check(tau.definition->health==60&&tau.definition->ko_force_cost==90&&bomber.definition->health==220,
          "actual normal Tau/Time Bomber package scope");
    const auto c=config(tau.definition,tau.definition,180);
    NativeBattleMvp world;
    BattleReservePreparation prep;
    check(world.start(c)&&prep.declare(world,1,bomber.identity.id,bomber.definition),"declare exact outgoing seat and incoming package");
    const auto bytes=bomber.visuals(),older=tau.visuals();
    NativeBattleMvpBorg old_view;
    check(old_view.load_package(tau.definition,older.model,older.prefix,older.pose,older.motions,&error),
          "load the old Tau presentation through the same Borg loader");
    check(old_view.update(world.actors()[1],world.tick(),&error),"old seat has its own initial pose");
    fight(world);
    check(world.result()==BattleMvpResult::ContinuationRequired&&prep.at_boundary(world),"installed Tau reaches the same Force refusal");
    const auto tick=world.tick();
    check(!prep.prepare_body(world,bomber.identity.id,bomber.definition,bytes.model,bytes.prefix,bytes.pose,{},&error),
          "incomplete motion delivery must not stage a reserve body");
    if(!prep.prepare_body(world,bomber.identity.id,bomber.definition,bytes.model,bytes.prefix,bytes.pose,bytes.motions,&error))
        check(false,error.c_str());
    check(prep.body_prepared(world)&&prep.seat()==1&&prep.reserve_id()=="gg4e08:0106"&&
          !prep.prepare_body(world,bomber.identity.id,bomber.definition,bytes.model,bytes.prefix,bytes.pose,bytes.motions),
          "prepare one detached successor body, not another actor or duplicate delivery");
    visit(world,true);
    check(world.config().packages[1]==tau.definition&&world.tick()==tick&&world.actors()[1].health==0&&
          world.actor_count()==2&&world.result()==BattleMvpResult::ContinuationRequired&&
          *world.ko_force_remaining()==BattleKoForcePools{180,90}&&world.actors()[0].damage_credited==60,
          "preflight and later pad cannot release, resume or advance the old actor");
    std::printf("native-reserve: %u 1 60 0 220 90 1 2 continuation-required\n",tick);
    check(world.start(c)&&!prep.body_prepared(world)&&!prep.at_boundary(world),"prepared body no longer belongs after restart");
}
}

int main(int argc,char** argv){
    if(argc==3&&std::string_view(argv[1])=="--installed"){installed(argv[2]);return 0;}
    check(argc==1,"accepted options are --installed BORGS_ROOT");
    refuse_and_freeze();
}
