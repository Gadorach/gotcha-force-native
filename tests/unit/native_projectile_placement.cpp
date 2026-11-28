#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;
using Phase=BattlePlacementPhase;

void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"native placement: %s\n",why);std::abort();}
}

const std::string base=
    "GFBORG-GAMEPLAY 1\nvariant=normal\nhealth=100\nmovement=grounded-v1|5|13|15\n"
    "rig-prefix=body.prefix\npose-profile=body.pose\nidle=0:0\nwalk=0:1\nair=0:2\ndash=0:3\n";
const std::string paid=base+
    "stock=stock|2|on-return\nprojectile=parent|orb|1|5|0|0|0|28|60|9|ignore-floor\n"
    "move=place|b|10|grounded|4|1:0\nentry-stock=place|stock|1\nrelease=place|1|stock|1|parent\n";
const std::string probe=base+
    "projectile=probe|bullet|1|90|0|0|0|5|30|3|ignore-floor\n"
    "move=shoot|b|10|grounded|4|1:0\nrelease=shoot|1|none|0|probe\n";
const std::string carrier="projectile-placement=parent|dual-role-v1|7\n";
const std::string receive="placement-hit=probe\n";
const std::string launch="placement-launch=parent|8|32.116|25.874|0|1|-16384\n";

std::shared_ptr<const BorgGameplayProfile> profile(std::string_view text){
    auto result=std::make_shared<BorgGameplayProfile>();
    std::string error;
    if(!borg_read_gameplay_profile(text,result.get(),&error))check(false,error.c_str());
    return result;
}

std::string changed(std::string text,std::string_view before,std::string_view after){
    const auto at=text.find(before);
    check(at!=text.npos,"find fixture row");
    text.replace(at,before.size(),after);return text;
}

void parser(){
    auto parsed=profile(paid+carrier);
    check(parsed->projectiles[0].placement_hp==7&&!parsed->projectiles[0].hits_placements&&
          profile(probe+receive)->projectiles[0].hits_placements,"two explicit roles parsed independently");
    const auto pose=profile(paid+carrier+launch);
    check(pose->projectiles[0].placement_launch&&pose->projectiles[0].placement_launch->point_bone==8&&
          pose->projectiles[0].placement_launch->direction_bone==1&&pose->projectiles[0].placement_launch->yaw==-16384,
          "launch roles and signed yaw remain separate profile inputs");
    BorgGameplayProfile canary=*parsed;
    for(auto bad:{paid+carrier+carrier,paid+carrier+"placement-hit=parent\n",paid+"placement-hit=unknown\n",
                  paid+"projectile-placement=parent|wrong|1\n",paid+"projectile-placement=parent|dual-role-v1|0\n",
                  paid+"projectile-placement=parent|dual-role-v1|1001\n",
                  changed(paid,"on-return","180")+carrier,changed(paid,"|stock|1|parent","|stock|2|parent")+carrier,
                  changed(paid,"parent|orb|1","parent|orb|2")+carrier,
                  changed(paid,"grounded|4","any|4")+carrier,
                  changed(paid,"variant=normal","variant=edited")+carrier,
                  paid+carrier+"return-stock=parent|expiry\n",paid+carrier+"blast=parent|expiry|80|12|all\n",
                  probe+receive+"projectile-placement=probe|dual-role-v1|1\n"}){
        std::string error;
        check(!borg_read_gameplay_profile(bad,&canary,&error)&&!error.empty()&&canary.projectiles[0].placement_hp==7,
              "unsupported role, stock, trigger, effect or duplicate leaves prior output untouched");
    }
    canary.projectiles[0].hits_placements=true;
    check(!borg_gameplay_profile_valid(canary),"programmatically contradictory roles also refuse");
    for(auto bad:{paid+"return-stock=parent|expiry\n"+launch,paid+carrier+launch+launch,
                  paid+carrier+changed(launch,"parent","unknown"),paid+carrier+changed(launch,"|8|","|32|"),
                  paid+carrier+changed(launch,"|1|-16384","|32|-16384"),
                  paid+carrier+changed(launch,"32.116","nan"),paid+carrier+changed(launch,"32.116","501"),
                  paid+carrier+changed(launch,"-16384","-32769"),paid+carrier+changed(launch,"-16384","32768"),
                  changed(paid,"|5|0|0|0|28","|5|1|0|0|28")+carrier+launch,
                  paid+carrier+launch+"launch-heading=parent|body\n"}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"invalid launch spec or conflicting launch policy refused");
    }
}

BattleMvpConfig setup(std::string_view left,std::string_view right,f32 gap=220){
    BattleMvpConfig c;
    c.packages={profile(left),profile(right)};
    c.spawn={BattlePoint{0,0},BattlePoint{0,gap}};
    return c;
}

void tick(NativeBattleMvp& world,bool left=false,bool right=false,const IBattleMvpTerrain* terrain=nullptr){
    const auto b=[](bool enabled){return enabled?BorgBattleInputs{BorgBattleInputs::b,BorgBattleInputs::b,0}:BorgBattleInputs{};};
    check(world.step({},false,terrain,nullptr,nullptr,nullptr,{b(left),b(right)}),"advance ordinary shared tick");
}

const BorgBattleEvent* event(const NativeBattleMvp& world,Event kind,u32 object=0){
    for(const auto& e:world.package_events())if(e.kind==kind&&(!object||e.object==object))return &e;
    return nullptr;
}

bool ordered(const NativeBattleMvp& world,std::initializer_list<Event> expected){
    auto next=expected.begin();
    for(const auto& e:world.package_events())if(next!=expected.end()&&e.kind==*next)++next;
    return next==expected.end();
}

void no_carrier(bool placement){
    const auto filler=base+
        "projectile=fill|bullet|8|1|0|0|0|1|600|1|ignore-floor\n"
        "move=fill|b|10|grounded|3|1:0\nrelease=fill|1|none|0|fill\n";
    NativeBattleMvp world;
    const auto c=setup(paid+(placement?carrier:"return-stock=parent|expiry\n"),filler,800);
    check(world.start(c),"start paid release with eventual carrier exhaustion");
    for(unsigned i=0;i<NativeBattleMvp::max_projectiles/8;++i){
        tick(world,false,true);tick(world);tick(world);tick(world);
    }
    check(world.shots_spawned()==NativeBattleMvp::max_projectiles&&
          std::none_of(world.projectiles().begin(),world.projectiles().end(),[](const auto& v){return v.slot_free();}),
          "ordinary authored projectiles fill the real pool");
    tick(world,true);tick(world);
    check(world.shots_spawned()==NativeBattleMvp::max_projectiles&&
          ordered(world,{Event::StockSpent,Event::EmitRefused})&&!event(world,Event::PlacementPublished)&&!event(world,Event::ProjectileShapeRefused),
          "no capacity means no new carrier or shape");
    const auto* returned=event(world,Event::StockReturned);
    check(world.package_action(0).stocks[0].current==(placement?2:1)&&
          (placement?(returned&&returned->object==0&&ordered(world,{Event::StockSpent,Event::EmitRefused,Event::StockReturned})):!returned),
          "only placement returns a refused debit on the same visit, naming no object");
}

void no_shape(){
    NativeBattleMvp world;
    auto c=setup(paid+carrier,paid+carrier,800);
    c.impact_shape_slots=1;
    check(world.start(c),"same shape pool for both paid carriers");
    tick(world,true,true);tick(world);
    const auto& accepted=world.projectiles()[0];
    const auto& refused=world.projectiles()[1];
    const auto a=accepted.id,b=refused.id;
    const auto shape=world.placement_shape(a);
    check(shape&&shape->object==a&&shape->hp==7&&shape->radius==28&&shape->owner==0&&shape->centre==accepted.position&&
          !world.placement_shape(b)&&refused.placement==Phase::StockDue&&!refused.active&&!refused.slot_free()&&
          world.package_action(1).stocks[0].current==1&&world.shots_spawned()==2&&
          event(world,Event::PlacementPublished,a)&&event(world,Event::ProjectileShapeRefused,b)&&
          event(world,Event::PlacementClosed,b)&&!event(world,Event::StockReturned)&&!event(world,Event::Retired,b),
          "one published shape consumes one cell; the other carrier is allocated but not usable");
    tick(world);
    check(world.package_action(1).stocks[0].current==2&&refused.placement==Phase::CellDue&&
          !refused.slot_free()&&event(world,Event::StockReturned,b)&&!world.placement_shape(b)&&!event(world,Event::Retired,b),
          "next visit returns the paid unit but still owns the carrier cell");
    tick(world);
    const auto* closed=event(world,Event::Retired,b);
    check(closed&&refused.slot_free()&&!event(world,Event::StockReturned)&&world.placement_shape(a),
          "third visit returns only the refused carrier; survivor shape is unchanged");
    tick(world);
    check(!event(world,Event::Retired,b)&&!event(world,Event::StockReturned)&&world.hits()==0,"no automatic retry, second return or damage");
}

void receives(bool admitted){
    NativeBattleMvp world;
    check(world.start(setup(paid+carrier,probe+(admitted?receive:""))),"start shared carrier contact");
    tick(world,true);tick(world);
    const auto id=world.projectiles()[0].id;
    check(world.placement_shape(id)&&world.projectiles()[0].life==60,"birth keeps the declared countdown");
    tick(world,false,true);tick(world);
    auto shape=world.placement_shape(id);
    if(!admitted){
        tick(world);
        check(!event(world,Event::PlacementHit)&&world.placement_shape(id)->hp==7&&world.actors()[0].health==97,
              "ordinary unopted shot passes the shape and keeps its body rule");
        return;
    }
    check(shape&&shape->hp==4&&world.hits()==0&&world.actors()[0].health==100&&world.actors()[1].damage_credited==0&&
          event(world,Event::PlacementHit,id)&&event(world,Event::PlacementHit,id)->value==3,
          "explicit direct shot consumes itself on the same shape, with no actor credit");
    for(unsigned n=0;n<2;++n){
        tick(world);tick(world);tick(world);tick(world,false,true);tick(world);
    }
    check(!world.placement_shape(id)&&!world.projectiles()[0].slot_free()&&event(world,Event::PlacementHit,id)&&
          event(world,Event::PlacementHit,id)->value==1&&event(world,Event::PlacementClosed,id)&&world.hits()==0,
          "lethal carrier hit spends neither actor HP nor accounting and immediately closes both roles");
    tick(world);
    check(event(world,Event::StockReturned,id)&&!world.projectiles()[0].slot_free(),"return the paying actor's stock after close");
    tick(world);
    check(event(world,Event::Retired,id)&&world.projectiles()[0].slot_free()&&!world.placement_shape(id),"return the cell separately");
}

void outgoing_and_expiry(){
    NativeBattleMvp world;
    check(world.start(setup(paid+carrier,probe,100)),"close body contact during publication");
    tick(world,true);tick(world);
    const auto object=world.projectiles()[0].id;
    check(ordered(world,{Event::PlacementPublished,Event::Hit,Event::PlacementClosed})&&event(world,Event::Hit,object)&&
          world.actors()[1].health==91&&!world.placement_shape(object),"outgoing uses the same newly admitted object, then both roles close");
    tick(world);tick(world);
    check(world.projectiles()[0].slot_free()&&world.package_action(0).stocks[0].current==2,"close returns once");

    check(world.start(setup(changed(paid,"|28|60|","|28|3|")+carrier,probe,800)),"short authored lifetime");
    tick(world,true);tick(world);
    const auto& shot=world.projectiles()[0];
    check(shot.life==3&&shot.placement_published(),"opening visit is not a countdown tick");
    tick(world);check(shot.life==2&&shot.placement_published(),"first active decrement");
    tick(world);check(shot.life==1&&shot.placement_published(),"second active decrement");
    tick(world);check(shot.life==0&&!shot.placement_published()&&shot.placement==Phase::StockDue,"expiry closes before return");
}

void stage_precedes_receiving(){
    struct Wall final:IBattleMvpTerrain {
        bool height(f32,f32,f32,f32* out)const override{*out=0;return true;}
        bool supports_projectile_stage()const override{return true;}
        bool projectile_stage(const BattleMvpVec&,const BattleMvpVec&,NativeBorgStageProjectileHit* out)const override{
            *out={true,.25f,1,7};return true;
        }
    } wall;
    NativeBattleMvp world;
    const auto c=setup(paid+carrier,changed(probe,"ignore-floor","stop-on-stage")+receive);
    check(!world.start(c)&&world.start(c,&wall),"a stage-shot still requires a supported stage");
    tick(world,true,false,&wall);tick(world,false,false,&wall);
    const auto id=world.projectiles()[0].id;
    tick(world,false,true,&wall);tick(world,false,false,&wall);
    const auto shape=world.placement_shape(id);
    check(shape&&shape->hp==7&&event(world,Event::StageImpact)&&!event(world,Event::PlacementHit)&&world.hits()==0,
          "an earlier stage contact occludes the shared shape and cannot debit its HP");
}

void launch_policy(){
    struct Origins final:IBorgBattleOrigins {
        BattleMvpPlacementLaunch sample{{3,60,10},{0,.6f,.8f}};
        mutable unsigned calls=0;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{
            check(false,"placement query must not silently use an ordinary socket");return false;
        }
        bool placement_launch(const BattleMvpPlacementQuery& query,BattleMvpPlacementLaunch* out)const override {
            check(query.world().placement_query_current(query)&&query.world().tick()==2&&query.owner()==0&&
                  query.move()==0&&query.frame()==1&&query.spec().yaw==-16384,"exact paid marker grants a current query");
            ++calls;*out=sample;return true;
        }
    } origins;
    NativeBattleMvp world;
    const auto config=setup(paid+carrier+launch,probe,800);
    const auto attempt=[&](const IBorgBattleOrigins* provider){
        check(world.start(config),"start exact placement launch definition");
        tick(world,true);
        check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{},provider),"ordinary paid marker dispatch");
    };
    attempt(&origins);
    const auto& shot=world.projectiles()[0];
    const auto* bound=event(world,Event::PlacementPoseLaunch,shot.id);
    check(origins.calls==1&&shot.placement_published()&&shot.previous==origins.sample.point&&
          shot.velocity==BattleMvpVec{0,3,4}&&bound&&bound->value==2049&&
          ordered(world,{Event::StockSpent,Event::PlacementPoseLaunch,Event::Emitted,Event::PlacementPublished})&&
          world.package_action(0).stocks[0].current==1,"full normalized pose direction drives the real shared carrier");
    for(bool missing:{false,true}){
        origins.sample.direction={0,0,2};
        attempt(missing?nullptr:&origins);
        check(!world.shots_spawned()&&!event(world,Event::PlacementPublished)&&
              ordered(world,{Event::StockSpent,Event::PlacementPoseRefused,Event::EmitRefused,Event::StockReturned})&&
              world.package_action(0).stocks[0].current==2,
              "invalid or missing pose creates no carrier and returns the paid unit without a proxy fallback");
    }
}
}

int main(){
    parser();
    no_carrier(false);no_carrier(true);
    no_shape();
    receives(false);receives(true);
    outgoing_and_expiry();
    stage_precedes_receiving();
    launch_policy();
}
