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
const std::string even="placement-launch-even=parent|4|-32.116|25.874|0|1|16384\n";
const std::string cooldown="placement-cooldown=place|5\n";
const std::string command="placement-command=x|stock|parent|first-placed-v1\n";
const std::string filler=base+
    "projectile=fill|bullet|8|1|0|0|0|1|600|1|ignore-floor\n"
    "move=fill|b|10|grounded|3|1:0\nrelease=fill|1|none|0|fill\n";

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
    const auto schedule=profile(paid+carrier+even+cooldown+launch);
    check(schedule->moves[0].placement_cooldown==5&&schedule->projectiles[0].placement_launch_even&&
          schedule->projectiles[0].placement_launch_even->point_bone==4&&
          schedule->projectiles[0].placement_launch_even->yaw==16384,"bounded opt-ins bind independent of row order");
    for(const auto& bad:{paid+cooldown,paid+carrier+cooldown+cooldown,
                        paid+carrier+changed(cooldown,"|5","|4"),paid+carrier+changed(cooldown,"|5","|601"),
                        paid+carrier+changed(cooldown,"place|","missing|"),
                        changed(paid,"entry-stock=place|stock|1\n","")+carrier+cooldown,
                        changed(paid,"entry-stock=place|stock|1","entry-stock=place|stock|2")+carrier+cooldown,
                        paid+carrier+cooldown+"move=other|b|5|grounded|4|1:0\nrelease=other|1|stock|1|parent\n",
                        paid+carrier+even,paid+carrier+launch+even+even,
                        paid+carrier+launch+changed(even,"|4|","|32|")}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"unbound, ambiguous or out-of-scope schedule refused");
    }
    canary=*schedule;
    canary.moves[0].placement_cooldown=4;
    check(!borg_gameplay_profile_valid(canary),"constructed cooldown must outlast completion");
    canary=*schedule;
    canary.projectiles[0].placement_launch.reset();
    check(!borg_gameplay_profile_valid(canary),"constructed even route must have a base pose");
    const auto armed=profile(paid+command+carrier+cooldown);
    check(armed->placement_command&&armed->placement_command->stock==0&&armed->placement_command->projectile==0,
          "command binds the exact paying stock and parent independently of row order");
    for(const auto& bad:{paid+command,paid+carrier+command+command,
                        paid+carrier+changed(command,"|stock|","|unknown|"),paid+carrier+changed(command,"|parent|","|unknown|"),
                        paid+carrier+changed(command,"=x|","=b|"),paid+carrier+changed(command,"first-placed-v1","all"),
                        paid+carrier+"stock=other|2|on-return\n"+changed(command,"|stock|","|other|"),
                        paid+carrier+command+"move=other|b|5|grounded|4|1:0\nrelease=other|1|stock|1|parent\n",
                        paid+carrier+command+"move=brace|x|10|grounded|4|1:0\nguard=brace|1|2|1|2|all\n",
                        changed(paid,"variant=normal","variant=edited")+carrier+command}){
        check(!borg_read_gameplay_profile(bad,&canary,nullptr),"out-of-scope or ambiguous command row refused");
    }
    canary=*armed;
    canary.moves[0].button=BorgBattleButton::X;
    check(!borg_gameplay_profile_valid(canary),"an in-memory command cannot replace its paid B source");
    canary=*armed;
    canary.placement_command->stock=255;
    check(!borg_gameplay_profile_valid(canary),"an in-memory command cannot address an unbound stock");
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

constexpr u8 b=BorgBattleInputs::b;
constexpr BorgBattleInputs press{b,b,0},hold{0,b,0};
constexpr u8 x=BorgBattleInputs::x;
constexpr BorgBattleInputs command_press{x,x,0},command_hold{0,x,0};
struct GateOrigins final:IBorgBattleOrigins {
    struct Choice {unsigned owner;u8 bone;s16 yaw,paid;};
    u8 channel=0;
    mutable std::vector<Choice> seen;
    bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
    bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
        check(q.world().placement_query_current(q)&&q.frame()==1,"each selected pose is queried only at the paid marker");
        const auto& spec=q.spec();
        seen.push_back({q.owner(),spec.point_bone,spec.yaw,q.world().package_action(q.owner()).stocks[channel].current});
        *out={{300,150,0},{spec.yaw<0?-1.f:1.f,0,0}};
        return true;
    }
};
void gated_tick(NativeBattleMvp& world,const GateOrigins& origins,BorgBattleInputs a={},BorgBattleInputs b={}){
    check(world.step({},false,nullptr,nullptr,nullptr,nullptr,{a,b},&origins),"advance gated placement tick");
}

void gated_sequence(){
    const auto config=setup(changed(paid,"stock=stock|2|on-return\n","stock=decoy|2|on-return\nstock=stock|2|on-return\n")+
                            carrier+launch+even+cooldown,probe,800);
    NativeBattleMvp world;
    GateOrigins provider;
    provider.channel=1;
    check(world.start(config),"start independent placement gate with another stock channel");
    const auto& action=world.package_action(0);
    gated_tick(world,provider,press);
    check(ordered(world,{Event::PlacementCooldownArmed,Event::Started})&&!event(world,Event::StockSpent)&&
          action.placement_cooldown[0]==5&&action.stocks[1].current==2,"arm at accepted input, not at the marker");
    gated_tick(world,provider,hold);
    check(provider.seen.size()==1&&provider.seen[0].bone==8&&provider.seen[0].yaw==-16384&&provider.seen[0].paid==1&&
          action.stocks[0].current==2&&action.placement_cooldown[0]==4&&world.projectiles()[0].velocity[0]==-5,
          "one debit selects the odd pose from its paying channel, not the untouched even pool");
    gated_tick(world,provider);gated_tick(world,provider);
    gated_tick(world,provider,press);
    const auto* blocked=event(world,Event::PlacementCooldownRefused);
    check(blocked&&blocked->value==1&&!event(world,Event::Started)&&!event(world,Event::StockSpent),
          "fresh B with one unit remaining is refused even on the completion visit");
    gated_tick(world,provider,hold);
    check(!action.placement_cooldown[0]&&!event(world,Event::Started)&&provider.seen.size()==1,
          "keeping a refused edge held through zero does not retry it");
    gated_tick(world,provider);gated_tick(world,provider,press);gated_tick(world,provider);
    check(provider.seen.size()==2&&provider.seen[1].bone==4&&provider.seen[1].yaw==16384&&provider.seen[1].paid==0&&
          world.projectiles()[1].velocity[0]==5&&world.shots_spawned()==2,"post-debit zero selects the even pose");
    for(unsigned i=0;i<3;++i)gated_tick(world,provider);
    gated_tick(world,provider,press);
    check(ordered(world,{Event::PlacementCooldownArmed,Event::EntryStockRefused})&&!event(world,Event::Started)&&
          action.placement_cooldown[0]==5&&provider.seen.size()==2,"open fresh B with empty stock arms but has no action");
    gated_tick(world,provider);
    gated_tick(world,provider,press);
    check(event(world,Event::PlacementCooldownRefused)&&!event(world,Event::EntryStockRefused)&&
          action.placement_cooldown[0]==3,"positive cooldown is checked before stock and is never rearmed by a blocked edge");
    const auto before=world.tick();
    check(world.set_paused(true),"pause active round");
    gated_tick(world,provider);
    check(world.tick()==before&&action.placement_cooldown[0]==3,"game pause advances no actor visits");
    check(world.start(config)&&!action.placement_cooldown[0],"new round does not inherit the placement clock");
}

void gated_refunds(){
    NativeBattleMvp world;
    GateOrigins provider;
    const auto placement=paid+carrier+launch+even+cooldown;
    check(world.start(setup(placement,filler,800)),"open no-carrier retry control");
    for(unsigned i=0;i<NativeBattleMvp::max_projectiles/8;++i){
        gated_tick(world,provider,{},press);
        for(unsigned n=0;n<3;++n)gated_tick(world,provider);
    }
    gated_tick(world,provider,press);gated_tick(world,provider);
    check(ordered(world,{Event::StockSpent,Event::EmitRefused,Event::StockReturned})&&
          world.package_action(0).stocks[0].current==2&&world.package_action(0).placement_cooldown[0]==4,
          "no carrier returns the paid unit during the marker without resetting the input clock");
    for(unsigned n=0;n<3;++n)gated_tick(world,provider);
    gated_tick(world,provider,press);gated_tick(world,provider);
    check(event(world,Event::StockReturned)&&provider.seen.size()==2&&provider.seen[0].bone==8&&
          provider.seen[1].bone==8&&provider.seen[0].paid==1&&provider.seen[1].paid==1,
          "earliest repeat payment after a no-carrier refund selects the same odd pose");

    auto config=setup(changed(paid,"|28|60|","|28|3|")+carrier,placement,800);
    config.impact_shape_slots=1;
    provider.seen.clear();
    check(world.start(config),"open no-shape retry control");
    gated_tick(world,provider,press,press);gated_tick(world,provider);
    check(event(world,Event::ProjectileShapeRefused)&&world.package_action(1).stocks[0].current==1&&
          world.package_action(1).placement_cooldown[0]==4,"the first paid carrier has no shape while another owns the pool");
    gated_tick(world,provider);
    check(event(world,Event::StockReturned)&&world.package_action(1).stocks[0].current==2&&
          world.package_action(1).placement_cooldown[0]==3,"delayed shape refund also leaves the clock alone");
    gated_tick(world,provider);gated_tick(world,provider);
    gated_tick(world,provider,{},press);
    check(event(world,Event::PlacementCooldownArmed)&&event(world,Event::Started)&&!event(world,Event::StockSpent),
          "the first zero visit admits a new press without moving its release marker");
    gated_tick(world,provider);
    check(event(world,Event::PlacementPublished)&&provider.seen.size()==2&&provider.seen[0].owner==1&&
          provider.seen[1].owner==1&&provider.seen[0].bone==8&&provider.seen[1].bone==8&&provider.seen[1].paid==1,
          "the retry publishes with the same post-refund pose, not a per-attempt toggle");
}

void command_tick(NativeBattleMvp& world,BorgBattleInputs left={},BorgBattleInputs right={},bool jump=false){
    std::array<GamePadState,2> pads{};
    pads[0].b=jump;
    check(world.step(pads,false,nullptr,nullptr,nullptr,nullptr,{left,right}),"advance placement command tick");
}
bool command_refused(const NativeBattleMvp& world,BorgPlacementCommandRefusal reason){
    const auto* refusal=event(world,Event::PlacementCommandRefused);
    return refusal&&refusal->value==u16(reason)&&!refusal->object&&!event(world,Event::PlacementCommand);
}
void command_order(){
    NativeBattleMvp world;
    const auto config=setup(paid+carrier+cooldown+command,probe,800);
    check(world.start(config),"open opt-in command");
    const auto& action=world.package_action(0);
    command_tick(world,command_press);
    check(command_refused(world,BorgPlacementCommandRefusal::StockFull)&&action.stocks[0].current==2&&
          !event(world,Event::Started)&&!world.shots_spawned(),"full stock refuses without starting any move");

    command_tick(world,press);command_tick(world);
    const auto first=world.projectiles()[0].id;
    command_tick(world);command_tick(world);command_tick(world);command_tick(world,press);command_tick(world);
    const auto second=world.projectiles()[1].id;
    check(world.placement_shape(first)&&world.placement_shape(second)&&action.stocks[0].current==0,
          "pay two held-in-world placements before the command");
    command_tick(world,command_press);
    const auto* selected=event(world,Event::PlacementCommand,first);
    check(selected&&selected->move==BorgBattleActionState::none&&selected->value==0&&
          ordered(world,{Event::PlacementCommand,Event::PlacementClosed})&&event(world,Event::PlacementClosed,first)&&
          !event(world,Event::Started)&&!event(world,Event::StockSpent)&&!event(world,Event::StockReturned)&&
          !world.placement_shape(first)&&world.placement_shape(second)&&world.projectiles()[0].placement==Phase::StockDue&&
          action.move==0&&action.frame==2&&action.placement_cooldown[0]==3&&action.stocks[0].current==0,
          "fresh X closes only the first parent during active B, without occupying the actor's move or clock");
    command_tick(world,command_hold);
    check(event(world,Event::StockReturned,first)&&!event(world,Event::PlacementCommand)&&
          world.projectiles()[0].placement==Phase::CellDue&&world.placement_shape(second)&&action.stocks[0].current==1,
          "next visit returns the first parent's unit without freeing its cell or consuming held X");
    command_tick(world,command_hold);
    check(event(world,Event::Retired,first)&&!event(world,Event::StockReturned)&&!event(world,Event::PlacementCommand)&&
          world.projectiles()[0].slot_free()&&world.placement_shape(second),
          "third visit frees only the first cell with no second command");

    command_tick(world,press);command_tick(world);
    const auto third=world.projectiles()[0].id;
    check(third>second&&world.placement_shape(third)&&world.placement_shape(second),
          "next placement recycles the earlier storage slot but not its order");
    command_tick(world,command_press);
    check(event(world,Event::PlacementCommand,second)&&world.placement_shape(third)&&!world.placement_shape(second),
          "fresh X selects the older object in the higher slot, not the newest in the recycled slot");
    command_tick(world);
    check(event(world,Event::StockReturned,second),"second parent owns its own return token");
    command_tick(world,command_press);
    check(event(world,Event::PlacementCommand,third)&&event(world,Event::Retired,second)&&
          !event(world,Event::StockSpent)&&action.stocks[0].current==1,"fresh X can close the remaining parent without any debit");
    command_tick(world,command_hold);
    check(event(world,Event::StockReturned,third)&&!event(world,Event::PlacementCommand)&&action.stocks[0].current==2,
          "all paid units return exactly once, including the recycled cell");
    command_tick(world,command_hold);
    check(event(world,Event::Retired,third)&&world.projectiles()[0].slot_free()&&world.shots_spawned()==3&&!world.hits(),
          "commands never create a child, blast or contact credit");
}

void command_refusals_and_owner(){
    NativeBattleMvp world;
    const auto policy=paid+carrier+command;
    check(world.start(setup(policy,policy,800)),"open two independent owners using the same local projectile index");
    command_tick(world,{u8(b|x),u8(b|x),0});
    check(command_refused(world,BorgPlacementCommandRefusal::SimultaneousPress)&&event(world,Event::Started),
          "simultaneous fresh buttons refuse X without replacing normal B");

    check(world.start(setup(policy,policy,800)),"reset the simultaneous-edge control");
    command_tick(world,{},press);command_tick(world,press);
    const auto rival=world.projectiles()[0].id;
    command_tick(world,command_press);
    const auto own=world.projectiles()[1].id;
    check(command_refused(world,BorgPlacementCommandRefusal::NoPublishedParent)&&event(world,Event::StockSpent)&&
          event(world,Event::PlacementPublished,own)&&world.placement_shape(rival),
          "the command cannot use a newborn before publication or choose the other owner");
    command_tick(world,command_hold);
    check(!event(world,Event::PlacementCommand)&&world.placement_shape(own),"refusal never queues a request for the next visit");
    command_tick(world);
    command_tick(world,command_press);
    check(event(world,Event::PlacementCommand,own)&&world.placement_shape(rival),
          "a later fresh command still chooses only its owner, even with an older rival");
    command_tick(world,{},command_press);
    check(event(world,Event::PlacementCommand,rival)&&event(world,Event::StockReturned,own)&&
          world.package_action(0).stocks[0].current==2&&world.package_action(1).stocks[0].current==1,
          "both actors retain separate stock and command custody");

    check(world.start(setup(policy,probe,800)),"restart for grounded-only command control");
    command_tick(world,press);command_tick(world);
    const auto active=world.projectiles()[0].id;
    command_tick(world,command_press,{},true);
    check(!world.actors()[0].grounded&&command_refused(world,BorgPlacementCommandRefusal::OwnerUnavailable)&&
          world.placement_shape(active),"jump and fresh X do not command from the unqualified airborne context");
    command_tick(world,command_hold);
    check(!event(world,Event::PlacementCommand)&&world.placement_shape(active),"airborne refusal does not queue");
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
    gated_sequence();
    gated_refunds();
    command_order();
    command_refusals_and_owner();
}
