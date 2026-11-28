#include <bit>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include "engine/gameplay/native_battle_mvp.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;
using Placement=BattlePlacementPhase;

constexpr std::string_view base=R"(GFBORG-GAMEPLAY 1
variant=normal
health=100
movement=grounded-v1|5|13|15
rig-prefix=body.prefix
pose-profile=body.pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
)";
constexpr std::string_view probe=R"(move=probe|b|10|grounded|4|1:0
projectile=probe|bullet|1|1|0|0|0|3|8|10|ignore-floor
release=probe|1|none|0|probe
)";
constexpr std::string_view placed="projectile-placement=parent|dual-role-v1|1\n";
constexpr std::string_view launch="placement-launch=parent|0|0|0|0|0|0\n";
const std::string flight="placement-flight=parent|speed-first-bob-v1|0.1|0|384|40|150|0.125\n";
const std::string quick="placement-flight=parent|speed-first-bob-v1|5|4096|384|40|150|0.125\n";
constexpr u8 b=BorgBattleInputs::b,x=BorgBattleInputs::x;
constexpr BorgBattleInputs press{b,b,0},command{x,x,0};

void check(bool good,const char* why){
    if(!good){std::fprintf(stderr,"native placement flight: %s\n",why);std::abort();}
}
std::string attack(unsigned life=180){
    return std::string(base)+"stock=stock|2|on-return\nprojectile=parent|orb|1|5|0|0|0|20|"+
        std::to_string(life)+"|11|ignore-floor\nmove=place|b|10|grounded|4|none\n"
        "entry-stock=place|stock|1\nrelease=place|1|stock|1|parent\n";
}
std::string changed(std::string text,std::string_view from,std::string_view to){
    const auto at=text.find(from);
    check(at!=text.npos,"find fixture field");text.replace(at,from.size(),to);return text;
}
std::shared_ptr<const BorgGameplayProfile> read_profile(std::string_view text){
    auto profile=std::make_shared<BorgGameplayProfile>();
    std::string error;
    if(!borg_read_gameplay_profile(text,profile.get(),&error))check(false,error.c_str());
    return profile;
}
BattleMvpConfig config(std::string_view rules,std::string extra={}){
    BattleMvpConfig config;
    config.packages={read_profile(rules),read_profile(std::string(base)+std::string(probe)+extra)};
    config.spawn={BattlePoint{0,0},BattlePoint{-800,0}};
    return config;
}
const BorgBattleEvent* event(const NativeBattleMvp& world,Event kind,u32 object=0){
    for(const auto& e:world.package_events())if(e.kind==kind&&(!object||e.object==object))return &e;
    return nullptr;
}
struct Poses final:IBorgBattleOrigins {
    BattleMvpPlacementLaunch payload{{300,144,40},{1,0,0}};
    mutable unsigned launches=0;
    bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
    bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
        check(q.world().placement_query_current(q)&&q.frame()==1&&q.owner()==0,"current owned launch only");
        ++launches;*out=payload;return true;
    }
};
struct Terrain final:IBattleMvpTerrain {
    enum class Result {Good,Unknown,Unwritten,Nonfinite};
    Result result=Result::Good;
    f32 stop_height=0;
    mutable unsigned queries=0;
    mutable BattleMvpVec query{};
    bool height(f32 x,f32 z,f32 y,f32* out)const override{
        if(x<200||y<100){*out=0;return true;} // independent actor floor
        ++queries;query={x,y,z};
        if(result==Result::Unknown)return false;
        if(result!=Result::Unwritten)*out=result==Result::Nonfinite?
            std::numeric_limits<f32>::infinity():stop_height;
        return true;
    }
};
void tick(NativeBattleMvp& world,const Poses& poses,const Terrain* terrain,BorgBattleInputs input={}){
    check(world.step({},false,terrain,nullptr,nullptr,nullptr,{input,{}},&poses),"advance shared native scheduler");
}
void open(NativeBattleMvp& world,const Poses& poses,const Terrain* terrain){
    tick(world,poses,terrain,press);tick(world,poses,terrain);
    check(poses.launches==1&&world.projectiles()[0].placement_published(),"one paid marker and dual-role publication");
}
void parser(){
    const auto root=attack();
    const auto plain=root+std::string(placed);
    check(!read_profile(plain)->projectiles[0].placement_flight,"old placement is constant-speed");
    const auto data=read_profile(root+flight+std::string(placed));
    check(data->projectiles[0].placement_flight->phase_step==384&&
          data->projectiles[0].placement_flight->anchor_fall==.125f,"flight binds independently of row order");
    for(const auto& bad:{root+flight,plain+flight+flight,plain+changed(flight,"parent","missing"),
                        plain+changed(flight,"bob-v1","bob-v2"),plain+changed(flight,"|0.1","|nan"),
                        plain+changed(flight,"|0.1","|6"),plain+changed(flight,"|0|384","|65536|384"),
                        plain+changed(flight,"|384|","|0|"),plain+changed(flight,"|384|","|4097|"),
                        plain+changed(flight,"|40|150","|301|150"),plain+changed(flight,"|150|","|-1|"),
                        plain+changed(flight,"|0.125","|0"),changed(plain,"|5|0|0|","|5|1|0|")+flight,
                        changed(plain,"|5|0|0|","|5|0|1|")+flight,changed(plain,"variant=normal","variant=edited")+flight}){
        BorgGameplayProfile result;
        check(!borg_read_gameplay_profile(bad,&result,nullptr),"out-of-scope flight operands refused");
    }
    auto invalid=*data;
    invalid.projectiles[0].placement_flight->phase_step=0;
    check(!borg_gameplay_profile_valid(invalid),"programmatic zero phase step refused");
    constexpr auto slow="slow-field=probe|1|128|10|0|0|100|75|keep-guidance\n";
    constexpr auto pull="field=probe|1|sphere|128|128|128|10|0|0|0|0|0|80\nfield-shot-pull=probe|all|2\n";
    NativeBattleMvp world;
    check(world.start(config(plain,slow))&&!world.start(config(plain+flight,slow)),
          "unit-visit flight refuses a shot-speed field in any admitted package");
    check(world.start(config(plain,pull))&&!world.start(config(plain+flight,pull)),
          "unit-visit flight refuses a shot-pull field in any admitted package");
    check(world.start(config(plain+flight,changed(slow,"|100|75|","|75|100|"))),
          "actor-only fields do not modify the placement speed clock");
}
void stop_and_command(bool before_stop){
    const auto rules=attack()+std::string(placed)+std::string(launch)+quick+
        "placement-command=x|stock|parent|first-placed-v1\n"
        "placement-terminal-area=parent|command|10|5|20|2|11\n";
    NativeBattleMvp world;Poses poses;Terrain terrain;terrain.stop_height=-100;
    check(world.start(config(rules),&terrain),"open qualified floor and explicit phase");
    open(world,poses,&terrain);
    const auto id=world.projectiles()[0].id;
    const auto original=poses.payload.point;
    const auto& shot=world.projectiles()[0];
    check(shot.position==original&&shot.life==180&&shot.placement_motion->speed==5&&terrain.queries==0,
          "publication does not translate, consume lifetime or ask for a floor");
    if(!before_stop){
        tick(world,poses,&terrain);
        const auto& state=*shot.placement_motion;
        check(terrain.queries==1&&terrain.query==original&&shot.position==original&&shot.life==179&&
              state.speed==0&&state.bobbing&&state.phase==4096&&state.minimum_anchor_y==50&&
              event(world,Event::PlacementFlightStopped,id)&&event(world,Event::PlacementFlightStopped,id)->value==4096,
              "floor is sampled once at the unchanged stop root; phase is declared");
        const f32 old_anchor=state.anchor_y;
        terrain.stop_height=200; // No requery, even if the stage answer changes.
        tick(world,poses,&terrain);
        check(state.phase==4480&&state.anchor_y==old_anchor-.125f&&state.minimum_anchor_y==50&&
              shot.position[1]==std::fma(40.f,native_placement_phase_sine(4480),old_anchor)&&
              shot.position!=original&&terrain.queries==1&&world.placement_shape(id)->centre==shot.position,
              "bob outputs from the old anchor and retains one floor threshold; the authored sphere follows the root");
    }
    const auto root=shot.position;
    tick(world,poses,&terrain,command);
    check(event(world,Event::PlacementCommand,id)&&event(world,Event::PlacementAreaBound)&&
          !event(world,Event::PlacementFlightStopped,id)&&shot.placement==Placement::StockDue&&
          world.projectiles()[1].position==root,
          "command takes priority over the next flight update and passes only the committed root");
    check(terrain.queries==unsigned(!before_stop),"a command before stop makes no speculative floor query");
    tick(world,poses,&terrain);
    check(event(world,Event::StockReturned,id)&&!world.placement_shape(id),"parent stock returns independently of child");
    tick(world,poses,&terrain);
    check(shot.slot_free()&&event(world,Event::Retired,id),"carrier returns after stock");
}

void refusal(Terrain::Result result,bool no_terrain=false){
    const auto rules=attack()+std::string(placed)+std::string(launch)+quick+
        "placement-terminal-area=parent|expiry|10|5|20|2|11\n";
    NativeBattleMvp world;Poses poses;Terrain current;current.result=result;
    const auto* terrain=no_terrain?nullptr:&current;
    check(world.start(config(rules),terrain),"positive flight does not require an early floor lookup");
    open(world,poses,terrain);
    const auto id=world.projectiles()[0].id;
    const auto& shot=world.projectiles()[0];
    tick(world,poses,terrain);
    check(shot.position==poses.payload.point&&!shot.placement_motion->bobbing&&shot.placement_motion->speed==5&&
          shot.placement==Placement::StockDue&&!world.placement_shape(id)&&event(world,Event::PlacementFlightFloorRefused,id)&&
          !event(world,Event::PlacementFlightStopped,id)&&!event(world,Event::PlacementAreaRequested,id)&&!world.hits()&&
          current.queries==unsigned(!no_terrain)&&world.package_action(0).stocks[0].current==1,
          "unavailable floor closes placement before bob or child, without a fabricated zero");
    tick(world,poses,terrain);
    check(event(world,Event::StockReturned,id)&&world.package_action(0).stocks[0].current==2,"faulted flight returns one payment");
    tick(world,poses,terrain);
    check(shot.slot_free()&&!event(world,Event::StockReturned,id)&&current.queries==unsigned(!no_terrain),
          "floor failure never retries or returns stock twice");
}

void direct_contact(){
    auto c=config(attack()+std::string(placed)+std::string(launch)+flight);
    c.spawn[1]={100,0};
    NativeBattleMvp world;Poses poses;
    poses.payload.point={33,60,0}; // born outside the padded body, reaches it at the second advance
    check(world.start(c),"open shared outgoing contact control");
    open(world,poses,nullptr);
    tick(world,poses,nullptr);
    check(!world.hits(),"new motion is tested through the normal segment, not a larger proxy");
    tick(world,poses,nullptr);
    check(world.hits()==1&&world.actors()[1].health==89&&world.projectiles()[0].placement==Placement::StockDue&&
          event(world,Event::Hit)&&!event(world,Event::PlacementFlightFloorRefused),"existing body contact still closes a moving placement");
}

void expiry_and_wrap(){
    NativeBattleMvp world;Poses poses;
    const auto rules=attack(1)+std::string(placed)+std::string(launch)+flight+
        "placement-terminal-area=parent|expiry|10|5|20|2|11\n";
    check(world.start(config(rules)),"short authored motion can expire before stop");
    open(world,poses,nullptr);
    const auto id=world.projectiles()[0].id;
    tick(world,poses,nullptr);
    auto root=poses.payload.point;root[0]+=4.9f;
    check(event(world,Event::PlacementAreaRequested,id)&&world.projectiles()[1].position==root&&
          world.projectiles()[0].placement==Placement::StockDue&&!event(world,Event::PlacementFlightStopped,id),
          "authored expiry closes at the completed motion endpoint, not at an invented stop");
    auto spec=*read_profile(rules)->projectiles[0].placement_flight;
    spec.initial_phase=65535;
    NativePlacementFlight state{{1,0,0},.05f};
    const auto from=poses.payload.point;
    const auto floor=[](const auto&)->std::optional<f32>{return 0;};
    const auto stop=native_step_placement_flight(spec,state,from,floor);
    check(stop.step==NativePlacementFlightStep::Stopped&&stop.end==from&&state.phase==65535,"explicit high phase seeds unchanged position");
    const auto next=native_step_placement_flight(spec,state,from,[](const auto&)->std::optional<f32>{
        check(false,"settled placement must not requery floor");return {};
    });
    check(next.step==NativePlacementFlightStep::Advanced&&state.phase==383&&next.end[1]>from[1],
          "phase advances across wrap with no extra stop/floor transition");
}

void source_motion_report(){
    Poses poses;unsigned life=0;
    check(bool(std::cin>>life)&&(life==180||life==600),"bounded source timer");
    for(auto* vector:{&poses.payload.point,&poses.payload.direction})for(auto& field:*vector){
        u32 word=0;
        check(bool(std::cin>>std::hex>>word),"source launch word");
        field=std::bit_cast<f32>(word);
    }
    std::string extra;
    check(!(std::cin>>extra)&&std::cin.eof(),"end of bounded motion input");
    NativeBattleMvp world;Terrain terrain;check(world.start(config(attack(life)+std::string(placed)+std::string(launch)+flight),&terrain),
                                               "open supplied motion replay");
    open(world,poses,&terrain);
    const auto& shot=world.projectiles()[0];
    const auto id=shot.id;
    auto previous=poses.payload.point;
    for(unsigned n=1;n<=160;++n){
        if(n!=1)tick(world,poses,&terrain);
        const auto shape=world.placement_shape(id);
        check(shape&&shape->centre==shot.position&&shape->radius==20&&shot.previous==previous&&!world.hits(),
              "published sphere remains separate from pre-motion root and shared collision");
        const auto& state=*shot.placement_motion;
        std::printf("native-placement-motion: %u %u %u %04X %08X",n,shot.life,unsigned(state.bobbing),state.phase,
                    std::bit_cast<u32>(state.speed));
        for(auto value:shot.position)std::printf(" %08X",std::bit_cast<u32>(value));
        std::printf(" %08X %08X\n",std::bit_cast<u32>(state.anchor_y),std::bit_cast<u32>(state.minimum_anchor_y));
        previous=shot.position;
    }
    check(terrain.queries==1&&poses.launches==1&&world.package_action(0).stocks[0].current==1,"no extra floor, pose or stock authority");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--motion-report"){source_motion_report();return 0;}
    check(argc==1,"unsupported native placement flight operation");
    parser();stop_and_command(true);stop_and_command(false);
    for(const auto result:{Terrain::Result::Unknown,Terrain::Result::Unwritten,Terrain::Result::Nonfinite})refusal(result);
    refusal(Terrain::Result::Good,true);
    direct_contact();expiry_and_wrap();
}
