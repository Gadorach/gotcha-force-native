#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/borg_mobility_hud.hpp"

namespace {
using namespace gf;
using Phase=CharacterFlyPhase;

const std::string mover=R"(GFBORG-GAMEPLAY 1
variant=normal
health=180
movement=grounded-v1|5.00|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
body-record=0
idle=0:0
walk=0:1
air=0:7
dash=0:2
move=kick|b|10|grounded|14|1:1
melee=kick|4|6|88|20|52|44|12
air-action-budget=6
)";
const std::string row="fly-toggle=10000|2000|450|80|4|31|3\n";

void check(bool pass,const char* message){
    if(!pass){std::fprintf(stderr,"native Fly: %s\n",message);std::abort();}
}
std::shared_ptr<const BorgGameplayProfile> load(std::string_view rules){
    BorgGameplayProfile p;
    std::string error;
    if(!borg_read_gameplay_profile(rules,&p,&error)){std::fputs(error.c_str(),stderr);std::abort();}
    return std::make_shared<const BorgGameplayProfile>(std::move(p));
}
void step(NativeBattleMvp& world,GamePadState pad={},BorgBattleInputs input={}){
    std::array<GamePadState,kBattleMvpMaxActors> pads{};
    std::array<BorgBattleInputs,kBattleMvpMaxActors> actions{};
    pads[0]=pad;actions[0]=input;
    check(world.step_roster(pads,actions,false,nullptr),"accepted native battle visit");
}
void fly(const std::shared_ptr<const BorgGameplayProfile>& p,bool toggle){
    check(p->fly_toggle&&p->air_action_budget==6,"only declared grounded package receives Fly");
    const auto& rules=*p->fly_toggle;
    check(rules.capacity==10000&&rules.refill==2000&&rules.handoff==450&&rules.burn==80&&rules.windup==4,
          "exact normal Fly meter operands");
    BattleMvpConfig c;
    c.packages={p,load(mover)};
    c.spawn={BattlePoint{0,0},BattlePoint{0,800}};
    NativeBattleMvp world;
    check(world.start(c),"Fly test package opens normally");
    if(toggle){
        GamePadState jump; jump.b=true;step(world,jump);
        for(unsigned k=0;k<10;++k)step(world);
    }
    const auto start_y=world.actors()[0].position[1];
    const auto points=world.actors()[0].package_air_points_used;
    const auto& a=world.actors()[0];
    const auto state=[&](Phase phase,int amount){return a.package_fly.phase==phase&&a.package_fly.meter.value736==amount;};
    step(world,{},BorgBattleInputs{BorgBattleInputs::x,BorgBattleInputs::x,0});
    check(state(Phase::Windup,10000)&&!a.grounded&&a.position[1]>start_y,"fresh X owns the entering visit without a debit");
    for(unsigned n=2;n<5;++n){
        step(world,{},BorgBattleInputs{0,BorgBattleInputs::x,0});
        check(state(Phase::Windup,10000),"held X leaves handoff clock intact");
    }
    step(world);
    check(state(Phase::Active,9550),"four visits later: one paid handoff");
    const unsigned exit=toggle?30:126;
    int fuel=9550;
    for(unsigned n=6;n<exit;++n){
        GamePadState air_jump;air_jump.b=n==12;air_jump.l=n==12;
        step(world,air_jump);
        fuel=std::max(0,fuel-80);
        check(state(Phase::Active,fuel)&&a.package_air_points_used==points,
              "release continues flight; one debit and no additional jump or dash count");
    }
    step(world,{},BorgBattleInputs{u8(toggle?BorgBattleInputs::x:0),0,0});
    check(state(Phase::Recovery,toggle?7630:0),"fresh X or depletion exits before another debit");
    for(unsigned n=1;n<rules.recovery;++n){
        step(world);
        check(state(Phase::Recovery,fuel),"recovery holds the meter");
    }
    step(world);
    check(state(Phase::FallEntry,fuel),"recovery ends on a separate fall-selection visit");
    step(world);
    check(state(Phase::Idle,fuel),"fall entry clears inhibit after the meter visit");
    step(world);
    check(state(Phase::Idle,std::min(fuel+2000,10000))&&world.shots_spawned()==0&&world.hits()==0&&
          borg_mobility_hud(*p,a)->kind==BorgMobilityKind::Fly,"next visit refills; Fly publishes no attack");
    GamePadState reset;reset.y=true;step(world,reset);
    check(state(Phase::Idle,10000)&&a.grounded,"restarting resets Fly without retaining the previous actor clock");
}

void refuse(){
    BorgGameplayProfile p;
    auto combat=mover;combat.replace(combat.find("move=kick|b"),11,"move=kick|x");
    auto edited=mover;edited.replace(edited.find("normal"),6,"edited");
    for(const auto& text:{mover+row+row,mover+row+"powered-flight=3|10\n", combat+row,
                         edited+row,mover+"fly-toggle=10000|2000|450|80|0|31|3\n"}){
        check(!borg_read_gameplay_profile(text,&p,nullptr),"refuse mixed, alternate, conflicting or invalid Fly");
    }
    CharacterFlyState state{{9123,0,0},Phase::Active,0};
    character_fly_visit(state,*load(mover+row)->fly_toggle,false,false,true);
    check(state.phase==Phase::Idle&&state.meter.value736==9123,"interruption cancels with no debit or refund");
    NativeBattleMvp world;
    BattleMvpConfig c;c.packages={load(mover),load(mover)};
    c.spawn={BattlePoint{0,0},BattlePoint{0,800}};
    check(world.start(c),"unmodified baseline opens");
    step(world,{},BorgBattleInputs{BorgBattleInputs::x,0,0});
    check(world.actors()[0].grounded&&world.actors()[0].package_fly.phase==Phase::Idle,
          "X does not create flight on an unmodified package");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--installed"){
        for(unsigned i=0;i<19;++i){
            std::array<u8,4> b{};
            check(std::fread(b.data(),1,b.size(),stdin)==b.size(),"bounded installed profile prefix");
            const auto length=(u32(b[0])<<24)|(u32(b[1])<<16)|(u32(b[2])<<8)|b[3];
            check(length&&length<=kBorgGameplayBytes,"bounded installed profile length");
            std::string rules(length,'\0');
            check(std::fread(rules.data(),1,rules.size(),stdin)==rules.size(),"complete installed profile");
            auto p=load(rules);fly(p,false);fly(p,true);
        }
        check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact installed Fly cohort");
        std::puts("native Fly: 19 installed models through exhaustion, toggle and refill PASS");
        return 0;
    }
    check(argc==1,"expected default or installed mode");
    refuse();
    auto p=load(mover+row);
    fly(p,false);fly(p,true);
}
