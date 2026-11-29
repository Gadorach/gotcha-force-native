#include <cstdio>
#include <cstdlib>
#include <string>
#include "engine/gameplay/native_battle_mvp.hpp"

namespace {
using namespace gf;
constexpr auto prefix=R"(GFBORG-GAMEPLAY 1
variant=normal
health=200
movement=grounded-v1|6|13|12
rig-prefix=body.prefix
pose-profile=body.pose
)";
constexpr auto plane="body-motion=static-cruise\n";

void check(bool ok,const char* what){
    if(!ok){std::fprintf(stderr,"native Blue Striker boost: %s\n",what);std::abort();}
}
std::shared_ptr<const BorgGameplayProfile> profile(std::string_view rows){
    auto p=std::make_shared<BorgGameplayProfile>();
    std::string error;
    if(!borg_read_gameplay_profile(std::string(prefix)+std::string(rows),p.get(),&error)){
        std::fprintf(stderr,"%s\n",error.c_str());std::abort();
    }
    return p;
}
BattleMvpConfig configure(std::string_view row){
    BattleMvpConfig c;
    c.arena_half=6000;
    c.spawn={BattlePoint{0,0},BattlePoint{1200,400}};
    c.packages={profile(std::string(plane)+std::string(row)+
                        "move=kick|b|10|airborne|14|none\nmelee=kick|4|6|88|20|52|44|12\n"),
                profile("idle=0:0\nwalk=0:1\nair=0:7\ndash=0:2\nmove=kick|b|10|grounded|14|1:1\nmelee=kick|4|6|88|20|52|44|12\n")};
    return c;
}
void tick(NativeBattleMvp& world,bool down,unsigned visit){
    std::array<GamePadState,kBattleMvpMaxActors> pad{};
    std::array<BorgBattleInputs,kBattleMvpMaxActors> actions{};
    pad[0].b=down;
    pad[0].dpad_left=true;
    pad[1].dpad_down=visit<20;
    check(world.step_roster(pad,actions,false),"both native actors advance");
    check(!world.actors()[0].grounded&&world.actors()[0].position[1]==240&&world.actors()[1].grounded,
          "resource check stays airborne above the authored native floor");
}

struct BoostCase {unsigned cost,refill,delay,seed;};
void matched(unsigned route,BoostCase spec){
    NativeBattleMvp world;
    const auto minimum=spec.seed+1;
    check(world.start(configure("cruise-boost=240|10000|"+std::to_string(spec.cost)+"|"+
          std::to_string(spec.refill)+"|"+std::to_string(spec.delay)+"|"+std::to_string(minimum)+"\n")),
          "qualified scalar profile starts");
    const unsigned empty=(10000+spec.cost-1)/spec.cost,depleted_exit=empty+1;
    const unsigned repress=depleted_exit+std::max(spec.delay+1,2u);
    const unsigned available=std::min(10000u,(repress-depleted_exit-spec.delay)*spec.refill);
    const unsigned early=spec.seed+2,late=early+5;
    const unsigned second_exit=repress+std::max(minimum,(available+spec.cost-1)/spec.cost);
    bool prior_down=false;
    for(unsigned visit=1;visit<=(route==0?early+spec.delay+1:route==1?late+spec.delay+1:second_exit+1);++visit){
        const bool down=route==0?visit==1:route==1?visit<late:visit<=depleted_exit||visit>=repress;
        const bool fresh=down&&!prior_down;
        const auto old=world.actors()[0];
        tick(world,down,visit);
        const auto& now=world.actors()[0];
        const auto before=old.package_boost_meter;
        const auto after=now.package_boost_meter;
        const bool ready=old.package_boosting&&old.package_boost_age==minimum;
        // The authored age is an elapsed handler-visit counter, not the
        // original remaining clock. Project only the qualified unit-rate range.
        const unsigned clock=now.package_boosting?minimum-now.package_boost_age:0;
        std::printf("blue-boost: %u %u %u %u %u %u %u %u %u %u %u %u %u\n",route,visit,
            unsigned(down),unsigned(fresh),old.package_boosting?28u:27u,unsigned(ready),
            unsigned(before.value736),unsigned(before.delay73a),now.package_boosting?28u:27u,
            unsigned(after.value736),unsigned(after.delay73a),
            unsigned(now.package_boosting&&now.package_boost_age==minimum),clock);
        const unsigned exit=route==0?early:route==1?late:depleted_exit;
        if(visit==minimum)check(now.package_boosting&&now.package_boost_age==minimum&&
                                unsigned(after.value736)==10000-minimum*spec.cost,
                                "opening the clock does not itself exit boost");
        if(visit==exit)check(!now.package_boosting&&after.value736==before.value736&&after.delay73a==int(spec.delay),
                              "exit after readiness, no exit debit or refill");
        if(visit>exit&&visit<=exit+spec.delay)
             check(!now.package_boosting&&after.value736==before.value736&&after.delay73a==int(exit+spec.delay-visit),
                   "only decrements delay, including the final delay visit");
        if(route<2&&visit==exit+spec.delay+1)
            check(!now.package_boosting&&after.value736==std::min(10000,int(before.value736)+int(spec.refill)),
                  "first refill follows the delay-only visits and obeys capacity");
        if(route==2&&visit==empty)check(now.package_boosting&&!after.value736&&after.delay73a==int(spec.delay),
                                        "held debit clamps the partial final stock to zero before exit");
        if(route==2&&visit>=repress&&visit<second_exit){
            const int left=std::max(0,int(available)-int((visit-repress+1)*spec.cost));
            check(now.package_boosting&&after.value736==left&&after.delay73a==int(spec.delay),
                  "refill-funded boost continues through the latch or the last debit");
            if(visit==repress)check(clock==spec.seed,"re-entry seeds its own clock");
        }
        if(route==2&&visit==second_exit)
            check(!now.package_boosting&&!after.value736&&after.delay73a==int(spec.delay),
                  "held depletion exits without refilling on the exit visit");
        prior_down=down;
    }
    check(world.actors()[1].position[2]>400,"authored opposing actor moved independently of the boost comparison");
}

void early_release_control(std::string_view row,unsigned exit,unsigned first_refill){
    NativeBattleMvp world;
    const auto c=configure(row);
    check(world.start(c),"authored control starts");
    bool saw_exit=false,saw_refill=false;
    for(unsigned visit=1;visit<=first_refill;++visit){
        const auto before=world.actors()[0];
        tick(world,visit==1,visit);
        const auto& now=world.actors()[0];
        if(before.package_boosting&&!now.package_boosting){
            check(!saw_exit&&visit==exit,"release timing control differs only by the declared minimum");
            saw_exit=true;
        }
        if(now.package_boost_meter.value736>before.package_boost_meter.value736){
            check(!saw_refill&&visit==first_refill,"delay and exit order in the control");
            saw_refill=true;
        }
    }
    check(saw_exit&&saw_refill,"control observed both exit and refill");
    std::printf("blue-control: %u %u %u %u\n",c.packages[0]->cruise->capacity,
                c.packages[0]->cruise->minimum,exit,first_refill);
}
}

int main(int argc,char** argv){
    const bool more_cost=argc==2&&std::string_view(argv[1])=="--cost-60";
    const bool fast_refill=argc==2&&std::string_view(argv[1])=="--zero-delay-2000";
    check(argc==1||more_cost||fast_refill,"unknown comparison");
    const BoostCase spec=fast_refill?BoostCase{50,2000,0,60}:BoostCase{more_cost?60u:50u,50,16,30};
    for(unsigned route=0;route<3;++route)matched(route,spec);
    if(more_cost||fast_refill)return 0;
    early_release_control("cruise-boost=240|240|12|12|8|4\n",5,14);
    early_release_control("cruise-boost=240|10000|50|50|16|30\n",31,48);
}
