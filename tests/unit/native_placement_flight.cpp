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
const std::string swept="placement-shape=parent|swept-sphere-v1|0.5\n";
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
    std::optional<BattleMvpPlacementLaunch> second;
    unsigned owner=0;
    mutable unsigned launches=0;
    bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
    bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
        check(q.world().placement_query_current(q)&&q.frame()==1&&q.owner()==owner,"current owned launch only");
        *out=launches&&second?*second:payload;++launches;return true;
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
    check(read_profile(root+swept+std::string(placed))->projectiles[0].placement_sweep_threshold==.5f&&
          !read_profile(plain)->projectiles[0].placement_sweep_threshold,
          "shape publication opts in independently of the motion row");
    for(const auto& bad:{root+swept,plain+swept+swept,plain+changed(swept,"parent","missing"),
                        plain+changed(swept,"swept-sphere-v1","swept-sphere-v2"),
                        plain+changed(swept,"0.5","0"),plain+changed(swept,"0.5","33"),plain+changed(swept,"0.5","nan")}){
        BorgGameplayProfile result;
        check(!borg_read_gameplay_profile(bad,&result,nullptr),"unsupported swept publication binding refused");
    }
    invalid=*read_profile(plain+swept);
    invalid.projectiles[0].placement_sweep_threshold=0.f;
    check(!borg_gameplay_profile_valid(invalid),"programmatic zero shape threshold refused");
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
void stop_and_command(bool before_stop,bool publish_sweep=false){
    const auto rules=attack()+std::string(placed)+std::string(launch)+quick+(publish_sweep?swept:"")+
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
        const auto shape=world.placement_shape(id);
        check(state.phase==4480&&state.anchor_y==old_anchor-.125f&&state.minimum_anchor_y==50&&
              shot.position[1]==std::fma(40.f,native_placement_phase_sine(4480),old_anchor)&&
              shot.position!=original&&terrain.queries==1&&shape&&
              (publish_sweep?shape->kind==NativePlacementShapeKind::Capsule&&shape->centre!=shot.position&&
                   shape->endpoints[0]==original&&shape->endpoints[1]==shot.position:shape->centre==shot.position),
              "bob uses the old anchor and one floor threshold; only opted geometry publishes the segment");
    }
    const auto root=shot.position;
    tick(world,poses,&terrain,command);
    check(event(world,Event::PlacementCommand,id)&&event(world,Event::PlacementAreaBound)&&
          !event(world,Event::PlacementFlightStopped,id)&&shot.placement==Placement::StockDue&&
          world.projectiles()[1].position==root&&!world.placement_shape(id)&&!shot.placement_publication,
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

void direct_contact(bool publish_sweep){
    auto c=config(attack()+std::string(placed)+std::string(launch)+flight+(publish_sweep?swept:""));
    c.spawn[1]={100,0};
    NativeBattleMvp world;Poses poses;
    poses.payload.point={33,60,0}; // born outside the padded body, reaches it at the second advance
    check(world.start(c),"open shared outgoing contact control");
    open(world,poses,nullptr);
    tick(world,poses,nullptr);
    check(!world.hits()&&bool(event(world,Event::PlacementShapeChanged))==publish_sweep,
          "publication cannot add an outgoing body hit");
    tick(world,poses,nullptr);
    check(world.hits()==1&&world.actors()[1].health==89&&world.projectiles()[0].placement==Placement::StockDue&&
          event(world,Event::Hit)&&!event(world,Event::PlacementFlightFloorRefused),"existing body contact still closes a moving placement");
}

void swept_geometry(){
    using Kind=NativePlacementShapeKind;
    const BattleMvpVec origin{0,0,0},end{10,0,0};
    const auto rest=native_placement_geometry(origin,origin,1,.5f);
    const auto edge=native_placement_geometry(origin,{.5f,0,0},1,.5f);
    const auto beyond=native_placement_geometry(origin,{std::nextafter(.5f,1.f),0,0},1,.5f);
    const auto cap=native_placement_geometry(origin,end,1,.5f);
    check(rest.kind==Kind::Sphere&&rest.broad_radius==1&&edge.kind==Kind::Sphere&&edge.broad_radius==1.5f&&
          beyond.kind==Kind::Capsule&&cap.kind==Kind::Capsule&&cap.centre==BattleMvpVec{5,0,0}&&cap.broad_radius==6&&
          cap.radius==1&&cap.endpoints[0]==origin&&cap.endpoints[1]==end,"threshold and broad field are independent of the core");
    const auto side=native_placement_shape_entry({5,-5,0},{0,10,0},cap,1);
    const auto along=native_placement_shape_entry({-4,0,0},{13,0,0},cap,1);
    check(side&&*side==.3f&&along&&*along==2.f/13.f&&native_placement_shape_entry({5,2,0},{},cap,1)==0.f&&
          !native_placement_shape_entry({5,3,0},{},cap,1)&&!native_placement_shape_entry({-4,3,0},{14,0,0},cap,1),
          "cap, side and inclusive contact use the core, not the generous published broad field");
}

void receive_sweep(bool enabled,unsigned owner){
    const auto receiver=changed(changed(attack(),"|orb|1|5|","|orb|1|60|"),"|20|180|","|1|180|")+
        std::string(placed)+std::string(launch)+changed(flight,"|0.1|","|10|")+(enabled?swept:"");
    BattleMvpConfig c;
    c.packages[owner]=read_profile(receiver);
    c.packages[1-owner]=read_profile(std::string(base)+changed(std::string(probe),"|bullet|1|1|0|0|0|3|","|bullet|1|1.5|0|0|0|1|")+
                                     "placement-hit=probe\n");
    c.spawn[owner]={0,0};c.spawn[1-owner]={800,0};
    NativeBattleMvp world;Poses poses;poses.payload={{740,60,0},{-1,0,0}};poses.owner=owner;
    check(world.start(c),"admit velocity and dual-role contact controls");
    const auto step=[&](BorgBattleInputs input={}){
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{input,input},&poses),"advance simultaneous projectile pass");
    };
    step(press);step();step();
    const auto& target=world.projectiles()[owner];
    const auto id=target.id;
    const auto shape=world.placement_shape(id);
    check(target.owner==owner&&target.position[0]==690&&shape&&shape->hp==1&&!world.hits()&&
          shape->kind==(enabled?NativePlacementShapeKind::Capsule:NativePlacementShapeKind::Sphere),
          "incoming direct shot has not reached the published placement");
    step();
    const auto* hit=event(world,Event::PlacementHit,id);
    check(bool(hit)==enabled&&!world.hits()&&(enabled?
          (hit->value==1&&target.placement==Placement::StockDue&&!world.placement_shape(id)&&
           world.projectiles()[1-owner].position[0]==742):
          (target.placement_published()&&target.position[0]==650)),
          "direct shot sees the old capsule cap, never the post-motion root, in either carrier cell order");
    step();
    check(bool(event(world,Event::StockReturned,id))==enabled,"receiving HP closure keeps its existing deferred return");
}

void current_area_receiver(bool enabled){
    const auto rules=changed(changed(attack(),"|orb|1|5|","|orb|1|50|"),"|20|180|","|1|180|")+
        "projectile-placement=parent|dual-role-v1|7\n"+std::string(launch)+(enabled?swept:"")+
        "placement-command=x|stock|parent|first-placed-v1\n"
        "placement-terminal-area=parent|command|5|1|8|2|11\nplacement-terminal-area-hit=parent|owned|4\n";
    NativeBattleMvp world;Poses poses;
    poses.payload={{-180,150,0},{1,0,0}};poses.second=BattleMvpPlacementLaunch{{10,150,0},{1,0,0}};
    check(world.start(config(rules)),"admit area-to-owned-placement with constant motion");
    open(world,poses,nullptr);
    for(unsigned i=0;i<3;++i)tick(world,poses,nullptr);
    tick(world,poses,nullptr,press);tick(world,poses,nullptr);
    const auto& parent=world.projectiles()[0];
    const auto& sibling=world.projectiles()[1];
    const auto first=parent.id,second=sibling.id;
    check(poses.launches==2&&parent.position[0]==120&&sibling.position[0]==60,"known roots before command");
    tick(world,poses,nullptr,command);
    const auto& area=world.projectiles()[2];
    const auto area_id=area.id;
    check(area.position[0]==120&&sibling.position[0]==110&&!event(world,Event::PlacementAreaHit),
          "area binds to carrier root without querying while unpublished");
    tick(world,poses,nullptr);
    const auto* hit=event(world,Event::PlacementAreaHit,second);
    check(sibling.position[0]==160&&area.placement_area_published()&&sibling.placement_hp==(enabled?3:7)&&
          (enabled?(hit&&hit->source_object==area_id&&hit->value==4):!hit)&&event(world,Event::StockReturned,first)&&
          !world.hits()&&world.package_action(0).stocks[0].current==1,
          "area uses the newly published capsule, not the old inlet or current endpoint alone");
    tick(world,poses,nullptr);
    check(!event(world,Event::PlacementAreaHit,second)&&sibling.placement_hp==(enabled?3:7),
          "area and carrier keep independent one-hit and HP custody");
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

void source_motion_report(bool publish_sweep){
    Poses poses;unsigned life=0;
    check(bool(std::cin>>life)&&(life==180||life==600),"bounded source timer");
    for(auto* vector:{&poses.payload.point,&poses.payload.direction})for(auto& field:*vector){
        u32 word=0;
        check(bool(std::cin>>std::hex>>word),"source launch word");
        field=std::bit_cast<f32>(word);
    }
    std::string extra;
    check(!(std::cin>>extra)&&std::cin.eof(),"end of bounded motion input");
    NativeBattleMvp world;Terrain terrain;
    auto c=config(attack(life)+std::string(placed)+std::string(launch)+flight+(publish_sweep?swept:""));
    c.impact_shape_slots=1;
    check(world.start(c,&terrain),
                                               "open supplied motion replay");
    open(world,poses,&terrain);
    const auto& shot=world.projectiles()[0];
    const auto id=shot.id;
    auto previous=poses.payload.point;
    for(unsigned n=1;n<=160;++n){
        if(n!=1)tick(world,poses,&terrain);
        const auto shape=world.placement_shape(id);
        check(shape&&shape->radius==20&&shot.previous==previous&&!world.hits()&&
              (publish_sweep?shape->endpoints[1]==shot.position:shape->centre==shot.position),
              "one slot sustains both publication roles without changing the matched root");
        const auto& state=*shot.placement_motion;
        std::printf("native-placement-motion: %u %u %u %04X %08X",n,shot.life,unsigned(state.bobbing),state.phase,
                    std::bit_cast<u32>(state.speed));
        for(auto value:shot.position)std::printf(" %08X",std::bit_cast<u32>(value));
        std::printf(" %08X %08X\n",std::bit_cast<u32>(state.anchor_y),std::bit_cast<u32>(state.minimum_anchor_y));
        if(publish_sweep){
            std::printf("native-placement-shape: %u %u",n,unsigned(shape->kind));
            for(auto value:shape->centre)std::printf(" %08X",std::bit_cast<u32>(value));
            std::printf(" %08X %08X",std::bit_cast<u32>(shape->radius),std::bit_cast<u32>(shape->broad_radius));
            if(shape->kind==NativePlacementShapeKind::Capsule)
                for(const auto& end:shape->endpoints)for(auto value:end)std::printf(" %08X",std::bit_cast<u32>(value));
            std::putchar('\n');
        }
        previous=shot.position;
    }
    check(terrain.queries==1&&poses.launches==1&&world.package_action(0).stocks[0].current==1,"no extra floor, pose or stock authority");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--motion-report"){source_motion_report(false);return 0;}
    if(argc==2&&std::string_view(argv[1])=="--shape-report"){source_motion_report(true);return 0;}
    check(argc==1,"unsupported native placement flight operation");
    parser();stop_and_command(true);stop_and_command(false);stop_and_command(false,true);
    for(const auto result:{Terrain::Result::Unknown,Terrain::Result::Unwritten,Terrain::Result::Nonfinite})refusal(result);
    refusal(Terrain::Result::Good,true);
    direct_contact(false);direct_contact(true);expiry_and_wrap();
    swept_geometry();
    for(const bool enabled:{false,true}){
        receive_sweep(enabled,0);receive_sweep(enabled,1);current_area_receiver(enabled);
    }
}
