#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "engine/core/headless_backends.hpp"
#include "platform/pc/borg_gameplay_load.hpp"
#include "stage_ground_fixture.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;
constexpr f32 edge=60,upper=50;
constexpr BorgBattleInputs cast_edge{BorgBattleInputs::x,BorgBattleInputs::x,0};
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"native size receiver: %s\n",why);std::abort();}
}
constexpr std::string_view body=R"(GFBORG-GAMEPLAY 1
variant=normal
movement=grounded-v1|5.00|13|15
rig-prefix=visual/body.prefix
pose-profile=visual/body.pose
body-record=0
idle=0:0
walk=0:1
air=0:24
dash=0:2
)";
constexpr std::string_view cast_rows=R"(health=150
stock=cast-stock|3|600
projectile=orb|orb|1|100|0|0|0|1|1|0|ignore-floor
origin=orb|0|0|0|0|fixed
launch-heading=orb|body
size-contact=orb|1
move=cast|x|10|grounded|4|3:14
release=cast|1|cast-stock|1|orb
)";
constexpr std::string_view receive_rows=R"(health=180
move=unused|b|10|grounded|6|3:0
melee=unused|2|4|50|10|60|30|1
area-receiver-sphere=0|0|0|0|22|12
ground-drop-limit=40
)";

auto profile(const std::string& rows){
    BorgGameplayProfile p;
    std::string error;
    if(!borg_read_gameplay_profile(std::string(body)+rows,&p,&error))check(false,error.c_str());
    return std::make_shared<BorgGameplayProfile>(std::move(p));
}
auto receiver(bool excluded=false){
    return profile(std::string(receive_rows)+"size-receiver=16|16|17|"+(excluded?"grow":"none")+"|1,1.4\n");
}

struct Floor final:IBattleMvpTerrain{
    f32 high;
    explicit Floor(f32 height=upper):high(height){}
    // The authored grid includes the upper triangle at the shared edge.
    bool height(f32 x,f32,f32,f32* out)const override{*out=x<=edge?high:0.f;return true;}
};
struct Origins final:IBorgBattleOrigins{
    NativeBattleMvpView* view;
    BattleMvpVec inlet{};
    bool deny=false;
    mutable unsigned offers=0,queries=0;
    mutable BattleMvpVec current{};
    mutable f32 scale=0;
    explicit Origins(NativeBattleMvpView* v):view(v){}
    bool socket(unsigned owner,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec* out)const override{
        check(owner==0,"only the authored caster offers a muzzle");
        ++offers;*out=inlet;return true;
    }
    bool area_receivers(const BattleMvpAreaReceiverQuery& q,std::span<BattleMvpAreaReceiverPoints> out)const override{
        ++queries;
        const auto& world=q.world();
        const auto size=world.recipient_size(q.target());
        check(q.target()==1&&size&&world.area_receiver_query_current(q)&&!world.bound_pose_publishable()&&out.size()==1,
              "one read-only current receiver query for the sized seat");
        scale=size->applied;
        if(deny)return false;
        if(view){
            std::array<BattleMvpAreaReceiverPoints,1> repeat{};
            check(!view->update(world,nullptr)&&
                  view->package_area_receivers(q,out)&&view->package_area_receivers(q,repeat)&&
                  repeat[0].first==out[0].first,"installed pose can be read twice but not committed during contact");
        }else out[0].first=world.actors()[1].position;
        check(world.recipient_size(q.target())==size,
              "speculative pose queries do not tick or consume size");
        current=out[0].first;
        return true;
    }
};

struct Run {unsigned crossing=0,landed=0;BattleMvpVec crossing_root{};};
Run run(const BattleMvpConfig& config,const IBattleMvpTerrain& floor,NativeBattleMvpView* view=nullptr,
        RenderEngine* render=nullptr,bool excluded=false,bool deny=false){
    NativeBattleMvp world;
    std::string error;
    if(!world.start(config,&floor)||(view&&!view->update(world,&error)))check(false,error.c_str());
    check(world.actors()[1].position==BattleMvpVec{0,upper,0}&&world.has_size_contact()&&
          world.has_ground_drop_limit()&&world.recipient_size(1)&&!world.recipient_size(0),"one installed size owner");
    Origins origins(view);origins.deny=deny;
    const auto draw=[&]{
        if(!view)return;
        render->begin_frame({});render->reset_arena();
        check(view->draw(*render,world,640,480,&error)>0&&render->end_frame()&&view->package_body_draws(0)&&
              view->package_body_draws(1),"both installed bodies submit");
    };
    draw();
    constexpr unsigned maximum=78;
    unsigned contacts=0,refused=0,debits=0;
    Run result;
    for(unsigned n=1;n<=maximum;++n){
        std::array<GamePadState,2> pads{};
        std::array<BorgBattleInputs,2> inputs{};
        if(n==1||n==8||n==23)inputs[0]=cast_edge;
        if(n>28&&!result.crossing)pads[1].dpad_right=true;
        const auto prior=world.recipient_size(1)->remaining;
        if(n==12){
            check(world.set_paused(true)&&world.step(pads,false,&floor,nullptr,nullptr,nullptr,inputs,&origins)&&
                  world.tick()==n-1&&world.recipient_size(1)->remaining==prior&&world.set_paused(false),
                  "pause does not advance the recipient lease");
        }
        const auto queries=origins.queries;
        const auto offers=origins.offers;
        auto inlet=world.actors()[1].position;
        if(view){
            Mat4 matrix;
            check(view->package_pose_matrix(world,1,0,&matrix),"previous installed pose for declared test muzzle");
            constexpr BattleMvpVec local{};
            mat4_transform_point(matrix,local.data(),inlet.data());
        }
        // The cast aim remains along +Z. The declared test inlet gives a
        // swept path across the previous sphere's Z with a gap along Y.
        inlet[1]+=n>=8&&n<=10?0.f:26.f;inlet[2]-=65.f;
        origins.inlet=inlet;
        if(!world.step(pads,false,&floor,nullptr,nullptr,nullptr,inputs,&origins))check(false,"round rejected a regular tick");
        const auto& target=world.actors()[1];
        auto size=world.recipient_size(1);
        check(target.health==180&&world.actors()[0].health==150&&!world.hits()&&!target.damage_taken&&
              !world.actors()[0].damage_credited&&world.last_attacker()==255&&world.last_receiver()==255&&
              world.team_force()==config.team_force&&size,"no HP, credit or Force write");
        bool contacted=false;
        for(const auto& e:world.package_events()){
            if(e.kind==Event::StockSpent)++debits;
            if(e.kind==Event::ProjectileContact){check(e.actor==0&&e.recipient==1&&!e.value,"zero-HP contact");contacted=true;++contacts;}
            if(e.kind==Event::SizeContactRefused){
                check(e.recipient==1&&e.value==u16(deny?BorgSizeContactRefusal::PoseUnavailable:BorgSizeContactRefusal::Excluded),
                      "explicit missing-pose or mask refusal");
                ++refused;
            }
        }
        if(origins.offers!=offers){
            check(origins.queries==queries+1,"fresh cast uses exactly one receiver publication");
            if(!deny){
                const bool centre=n>=8&&n<=10;
                const f32 gap=std::hypot(origins.current[0]-inlet[0],origins.current[1]-inlet[1]);
                check(centre?gap<23:gap>23&&gap<31.8f,"authored pass discriminates current neutral and grown core radii");
                const bool grown=n>20&&!excluded;
                check(contacted==(centre||grown)&&origins.scale==(grown?1.4f:1.f),"actual contact uses the current published core");
                if(contacted&&!excluded){
                    check(size->remaining==900&&size->target==1.4f&&size->applied==origins.scale,
                          "scene request changes target but not pair publication");
                }
            }
        }
        if(!excluded&&!deny&&prior==900&&n>8&&n<20)
            check(size->remaining==899&&f32_to_bits(size->applied)==0x3F866666,
                  "next visit begins the applied ramp");
        if(view&&!view->update(world,&error))check(false,error.c_str());
        if(!result.crossing&&target.position[0]>=edge){
            result.crossing=n;result.crossing_root=target.position;
            check(!target.grounded&&target.position[1]==upper&&
                  size->applied==(excluded||deny?1.f:1.4f),
                  "fixed 40-unit limit still drops at 50 even though 40 times 1.4 would snap");
            draw();
        }
        if(result.crossing&&target.grounded&&target.position[1]==0.f){result.landed=n;break;}
    }
    check(origins.offers==3&&debits==3&&world.shots_spawned()==3&&contacts==(deny?0u:excluded?1u:2u)&&
          refused==(deny?3u:excluded?1u:0u)&&result.crossing&&result.landed>result.crossing,
          "one miss, one centre overlap, grown-only overlap and separate supported landing");
    check(world.start(config,&floor)&&world.recipient_size(1)==BattleMvpSizeSample{},"new round does not inherit size state");
    return result;
}

void same_route(const Run& a,const Run& b){
    check(a.crossing==b.crossing&&a.landed==b.landed&&a.crossing_root==b.crossing_root,
          "size does not change the approach, drop decision or lower-floor visit");
}
BattleMvpConfig duel(bool excluded=false){
    BattleMvpConfig config;
    config.packages={profile(std::string(cast_rows)),receiver(excluded)};
    config.spawn={BattlePoint{0,-190},BattlePoint{0,0}};
    config.team_force={48,62};
    return config;
}

struct ScaledRoute{
    const char* name;
    s8 change;
    unsigned coefficient,move_start,contact_visit,probe_visit;
    f32 gap;
    bool falls,fixed=false,dash=false;
};
constexpr std::array scaled_routes{
    ScaledRoute{"entering-shrink", -2,140,29,37,43,17.f,false},
    ScaledRoute{"inner-shrink", -2,140,29,37,43,16.f,false},
    ScaledRoute{"later-shrink", -2,140,30,37,0,0,true},
    ScaledRoute{"fixed-shrink", -2,140,30,37,0,0,false,true},
    ScaledRoute{"unit-growth", 1,80,29,0,0,0,true},
    ScaledRoute{"settled-growth", 1,80,29,2,0,0,false},
    ScaledRoute{"dash-growth", 1,80,29,2,0,0,true,false,true},
};
constexpr std::string_view receiver_shape_rows(){
    return receive_rows.substr(0,receive_rows.find("ground-drop-limit="));
}
BattleMvpConfig scaled_duel(const ScaledRoute& route){
    auto cast=std::string(cast_rows);
    if(route.change<0)cast.replace(cast.find("size-contact=orb|1"),sizeof("size-contact=orb|1")-1,"size-contact=orb|-2");
    auto rows=std::string(receiver_shape_rows())+(route.change<0?"size-receiver=14|16|16|none|0.7,0.81,1\n":
                                                                 "size-receiver=16|16|17|none|1,1.4\n");
    rows+=(route.fixed?"ground-drop-limit=":"scaled-ground-drop-limit=entering-scale-v1|")+
        std::to_string(route.coefficient)+"\n";
    auto config=duel();
    config.packages={profile(cast),profile(rows)};
    return config;
}
struct ScaledCrossing{
    BattleMvpVec root{};
    f32 entering=0,applied=0,limit=0;
    unsigned tick=0;
    bool operator==(const ScaledCrossing&)const=default;
};
ScaledCrossing scaled_crossing(const ScaledRoute& route,const BattleMvpConfig& config,const IBattleMvpTerrain& terrain,
                               NativeBattleMvpView* view=nullptr,RenderEngine* render=nullptr){
    NativeBattleMvp world;
    std::string error;
    check(!world.start(config),"a scaled or fixed route still needs a terrain owner");
    if(!world.start(config,&terrain)||(view&&!view->update(world,&error)))check(false,error.c_str());
    check(world.actors()[1].position==BattleMvpVec{0,100,0}&&world.has_ground_drop_limit(),
          "starts on the declared upper plane");
    Origins origins(view);
    Floor foreign(100);
    check(!world.step({},false,&foreign)&&world.tick()==0&&world.recipient_size(1)==BattleMvpSizeSample{},
          "foreign terrain leaves the size and support visit untouched");
    ScaledCrossing crossing;
    unsigned contacts=0,spends=0;
    const auto goal=route.change<0?.7f:1.4f;
    for(unsigned n=1;n<=60;++n){
        if(crossing.tick&&route.falls)break;
        const auto before=*world.recipient_size(1);
        const auto old_root=world.actors()[1].position;
        std::array<GamePadState,2> pads{};
        std::array<BorgBattleInputs,2> inputs{};
        if(n>=route.move_start&&!crossing.tick)pads[1].dpad_right=true;
        pads[1].l=route.dash&&n==route.move_start;
        if(n+1==route.contact_visit||n+1==route.probe_visit)inputs[0]=cast_edge;
        auto point=old_root;
        if(view&&(n==route.contact_visit||n==route.probe_visit)){
            Mat4 previous;
            check(view->package_pose_matrix(world,1,0,&previous),"previous posed centre for the declared test muzzle");
            constexpr BattleMvpVec local{};
            mat4_transform_point(previous,local.data(),point.data());
        }
        if(n==route.probe_visit){
            point[0]+=5;point[1]+=route.gap-100; // the tested step takes the root to the lower plane
        }
        point[2]-=65;
        origins.inlet=point;
        const auto queries=origins.queries;
        check(world.step(pads,false,&terrain,nullptr,nullptr,nullptr,inputs,&origins),"advance the scaled walk world");
        const auto after=*world.recipient_size(1);
        const auto& receiver=world.actors()[1];
        check(receiver.health==180&&world.actors()[0].health==150&&!world.hits()&&
              !receiver.damage_taken&&!world.actors()[0].damage_credited&&world.team_force()==config.team_force,
              "the size/support comparison cannot debit HP, credit or Force");
        bool contact=false;
        for(const auto& event:world.package_events()){
            if(event.kind==Event::StockSpent)++spends;
            if(event.kind==Event::ProjectileContact){check(event.recipient==1&&!event.value,"size contact is zero HP");++contacts;contact=true;}
            check(event.kind!=Event::SizeContactRefused,"a valid posed route cannot fall back or refuse its size query");
        }
        if(n==route.contact_visit)
            check(contact&&before.applied==1.f&&after.applied==1.f&&after.target==goal&&after.remaining==900,
                  "the first admitted contact changes the target, not the entering or applied scale");
        if(view&&!view->update(world,&error))check(false,error.c_str());
        if(!crossing.tick&&receiver.position[0]>edge){
            check(old_root[0]<=edge&&old_root[1]==100&&receiver.grounded!=route.falls&&
                  receiver.position[1]==(route.falls?100.f:0.f),"actual walk must take the frozen support verdict");
            if(route.dash)check(receiver.position[0]-old_root[0]==config.packages[1]->dash,
                                "the default limit was consumed by an actual dash step");
            const auto limit=route.dash?config.step_height:route.fixed?f32(route.coefficient):
                *character_scaled_support_limit(f32(route.coefficient),before.applied);
            crossing={receiver.position,before.applied,after.applied,limit,n};
            if(route.probe_visit){
                check(n==route.probe_visit&&origins.queries==queries+1&&
                      f32_to_bits(before.applied)==0x3F3FFFFF&&f32_to_bits(limit)==0x42D1FFFF&&
                      origins.scale==.7f&&after.applied==.7f&&after.target==.7f,
                      "support uses about 105 from entering size; current collision already uses .70");
                const f32 lateral=std::hypot(origins.current[0]-point[0],origins.current[1]-point[1]);
                const f32 current_reach=f32(22.f*origins.scale)+1.f,old_reach=f32(22.f*before.applied)+1.f;
                check(origins.current[2]>point[2]&&origins.current[2]<point[2]+100&&lateral<old_reach&&
                      (lateral<=current_reach)==(route.gap<17)&&contact==(route.gap<17),
                      "old core would hit both probes; only the inside current-core probe hits");
            }
            if(view){
                render->begin_frame({});render->reset_arena();
                check(view->draw(*render,world,640,480,&error)>0&&render->end_frame()&&view->package_body_draws(0)&&
                      view->package_body_draws(1),"both installed bodies submit at the decisive crossing");
            }
        }else if(crossing.tick){
            check(receiver.grounded&&receiver.position[1]==0.f,"the next refresh cannot undo a completed snap");
            break;
        }
    }
    const auto expected_spends=unsigned(route.contact_visit!=0)+unsigned(route.probe_visit!=0);
    check(crossing.tick&&spends==expected_spends&&world.shots_spawned()==expected_spends&&
          contacts==unsigned(route.contact_visit!=0)+unsigned(route.probe_visit&&route.gap<17),
          "the bounded crossing uses only the declared fresh casts");
    return crossing;
}

void scaled_routes_match(std::span<const ScaledCrossing,7> rows){
    const auto same_xz=[](const auto& a,const auto& b){return a.root[0]==b.root[0]&&a.root[2]==b.root[2];};
    check(rows[0]==rows[1]&&rows[0].tick==43&&same_xz(rows[0],rows[2])&&rows[2].tick==44&&rows[2].limit==98.f&&
          rows[2].entering==.7f&&rows[2].applied==.7f&&rows[3].tick==44&&same_xz(rows[2],rows[3])&&
          rows[3].limit==140&&rows[3].applied==.7f,"one visit later the updated scale drops; a fixed row still snaps");
    check(same_xz(rows[4],rows[5])&&rows[4].tick==rows[5].tick&&rows[4].limit==80&&rows[5].limit==112&&
          rows[5].entering==1.4f&&rows[6].limit==45&&rows[6].applied==1.4f,
          "settled growth reverses the walk, but a dash keeps the legacy limit");
}

void scaled_authored(){
    BorgGameplayProfile out;
    const auto row=std::string(body)+std::string(receiver_shape_rows());
    constexpr std::string_view size="size-receiver=16|16|17|none|1,1.4\n";
    constexpr std::string_view limit="scaled-ground-drop-limit=entering-scale-v1|80\n";
    const auto good=row+std::string(size)+std::string(limit);
    check(borg_read_gameplay_profile(good,&out,nullptr)&&out.scaled_ground_drop_limit==80,"scoped size-dependent row parses");
    for(const auto& bad:{row+std::string(limit),good+"ground-drop-limit=40\n",good+std::string(limit),
                        row+"size-receiver=16|16|17|none|1,4\n"+std::string(limit),
                        row+"size-receiver=16|16|17|none|.7,1\n"+std::string(limit)}){
        check(!borg_read_gameplay_profile(bad,&out,nullptr)&&out.scaled_ground_drop_limit==80,
              "unsupported size/support combinations are refused transactionally");
    }
    const Floor floor(100);
    std::array<ScaledCrossing,scaled_routes.size()> rows;
    for(unsigned i=0;i<rows.size();++i)
        rows[i]=scaled_crossing(scaled_routes[i],scaled_duel(scaled_routes[i]),floor);
    scaled_routes_match(rows);
}

void authored(){
    const Floor floor;
    const auto c=duel();
    auto bad=c;
    bad.packages[1]=bad.packages[0];
    NativeBattleMvp world;
    check(!world.start(bad,&floor),"declared cast without a receiving sphere refused");
    bad=c;bad.declared_actors=3;bad.packages[2]=bad.packages[1];
    check(!world.start(bad,&floor),"unqualified roster mix refused");
    bad=c;bad.allow_multi_source=true;
    check(!world.start(bad,&floor),"source-owned motion refused");
    auto invalid=std::make_shared<BorgGameplayProfile>(*c.packages[0]);
    invalid->projectiles.front().damage=1;
    check(!borg_gameplay_profile_valid(*invalid),"size cast cannot also request HP");
    invalid=std::make_shared<BorgGameplayProfile>(*c.packages[1]);
    invalid->area_receivers[0].collider_root_y=0;
    check(!borg_gameplay_profile_valid(*invalid),"collider-root substitution refused");
    const auto normal=run(c,floor);
    same_route(normal,run(duel(true),floor,nullptr,nullptr,true));
    same_route(normal,run(c,floor,nullptr,nullptr,false,true));
}

class Files final:public IFileSystem{
public:
    std::vector<u8> floor;
    bool file_size(const std::string& path,u64* out)override{
        if(!out)return false;
        if(path.ends_with("/floor.stih")){*out=floor.size();return true;}
        std::error_code err;
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(path,err))||err)return false;
        const auto size=std::filesystem::file_size(path,err);
        if(err||!size||size>(32u<<20))return false;
        *out=size;return true;
    }
    bool read(const std::string& path,std::vector<u8>& out)override{
        if(path.ends_with("/floor.stih")){out=floor;return true;}
        u64 size;
        if(!file_size(path,&size))return false;
        std::ifstream stream(path,std::ios::binary);
        out.resize(std::size_t(size));
        return bool(stream.read(reinterpret_cast<char*>(out.data()),std::streamsize(size)));
    }
    bool exists(const std::string& path)override{u64 size;return file_size(path,&size);}
    bool write(const std::string&,const u8*,std::size_t)override{return false;}
    bool erase(const std::string&)override{return false;}
};
auto floor_bytes(f32 height){
    std::vector<StihTriangle> triangles;
    const auto rect=[&](f32 x0,f32 x1,f32 y){
        auto a=stage_ground_fixture::triangle(y),b=a;
        a.vertices={{{x0,y,-1000},{x0,y,1000},{x1,y,-1000}}};
        b.vertices={{{x1,y,1000},{x1,y,-1000},{x0,y,1000}}};
        triangles.push_back(a);triangles.push_back(b);
    };
    rect(-1000,edge,height);rect(edge,1000,0);
    return stage_ground_fixture::bytes(triangles);
}
auto installed_bodies(const char* root,const char* caster="gg4e08:0902"){
    const auto packages=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,2> files;
    std::string error;
    if(!pc::load_borg_battle_package(root,packages,caster,"normal",&files[0],&error)||
       !pc::load_borg_battle_package(root,packages,"gg4e08:000a","normal",&files[1],&error))check(false,error.c_str());
    check(!borg_package_casts_size(*files[0].definition)&&!files[1].definition->size_receiver,"default files remain unmodified");
    return files;
}
void installed(const char* root,const char* stage){
    const auto files=installed_bodies(root);
    std::string error;
    const std::array assets{files[0].visuals(),files[1].visuals()};
    Files terrain;
    terrain.floor=floor_bytes(upper);
    headless::Render backend;RenderEngine render(backend);
    if(!render.initialize({},nullptr,&error))check(false,error.c_str());
    const auto exercise=[&](bool blocked){
        NativeBattleMvpView view;
        const auto config=duel(blocked);
        if(!view.load_packages(terrain,stage,render,std::span(config.packages).first(2),assets,&error))
            check(false,error.c_str());
        return run(config,view,&view,&render,blocked);
    };
    const auto growing=exercise(false);
    same_route(growing,exercise(true));
    std::printf("installed size receiver: crossing %u, lower-floor contact %u in both runs\n",growing.crossing,growing.landed);
    terrain.floor=floor_bytes(100);
    std::array<ScaledCrossing,scaled_routes.size()> rows;
    for(unsigned i=0;i<rows.size();++i){
        NativeBattleMvpView view;
        const auto config=scaled_duel(scaled_routes[i]);
        if(!view.load_packages(terrain,stage,render,std::span(config.packages).first(2),assets,&error))
            check(false,error.c_str());
        rows[i]=scaled_crossing(scaled_routes[i],config,view,&view,&render);
        const auto& r=rows[i];
        std::printf("installed scaled support: %s %u %08X %08X %08X %.0f\n",scaled_routes[i].name,r.tick,
                    f32_to_bits(r.entering),f32_to_bits(r.applied),f32_to_bits(r.limit),r.root[1]);
    }
    scaled_routes_match(rows);
    render.shutdown();
}

// Test-only overlay on the installed definitions. The source's local clip
// and bone choices are useful inlets, not a recovered native cast trajectory.
struct PosedSizeRoute {
    s8 steps=1;
    bool full_table=false,excluded=false,follow_expiry=false;
    f32 goal()const{return excluded?1.f:std::array{.7f,.81f,1.f,1.4f,1.8f}[unsigned(steps+2)];}
};
BattleMvpConfig posed_ledge_config(const std::array<pc::BorgBattlePackageFiles,2>& files,bool powered,bool recipient_effect,
                                  PosedSizeRoute route){
    auto patra=std::make_shared<BorgGameplayProfile>(*files[0].definition);
    auto sasuke=std::make_shared<BorgGameplayProfile>(*files[1].definition);
    const auto stock=u8(patra->stocks.size()),projectile=u8(patra->projectiles.size());
    patra->stocks.push_back({"growth-stock",2,600});
    BorgBattleProjectileDefinition shot;
    shot.id="growth-orb";shot.visual=BorgAttackVisual::Orb;shot.count=1;shot.speed=powered?15.f:36.f;
    shot.radius=50;shot.lifetime=30;shot.size_contact_steps=route.steps;
    if(powered){
        shot.socket=BorgBattleSocket{7,{-10,0,90},false};
        shot.size_carrier=BorgSizeCarrier{45,5,3,50,2,3};
    }else shot.socket=BorgBattleSocket{7,{},true};
    if(recipient_effect){
        patra->impact_record_bank="visual/fixture-effects.hsd";
        shot.size_recipient_effect=BorgSizeRecipientEffect{1,15,15,15,{0,20,0},21,3,100,8};
    }
    patra->projectiles.push_back(shot);
    BorgBattleMove cast;
    cast.id="posed-growth";cast.button=BorgBattleButton::X;cast.context=BorgBattleContext::Grounded;
    cast.priority=10;cast.duration=24;cast.clip={4,1};
    cast.releases.push_back({18,stock,1,projectile});
    patra->moves.push_back(cast);
    BorgSizeProfile scale;
    scale.minimum=scale.base=16;scale.maximum=17;scale.scales[16]=1;scale.scales[17]=1.4f;
    if(route.full_table){
        scale.minimum=14;scale.maximum=18;scale.scales[14]=.7f;scale.scales[15]=.81f;scale.scales[18]=1.8f;
        scale.exclude_growth=route.excluded&&route.steps>0;
        scale.exclude_shrink=route.excluded&&route.steps<0;
    }
    check(!sasuke->ground_drop_limit&&!sasuke->scaled_ground_drop_limit&&sasuke->area_receivers.empty(),
          "posed-ledges needs the unchanged normal movement package");
    sasuke->size_receiver=scale;
    sasuke->area_receivers={{BorgAreaReceiverKind::Sphere,2,{0,-14,0},{},22,0}};
    sasuke->scaled_ground_drop_limit=40;
    BattleMvpConfig c;
    c.packages={patra,sasuke};
    c.spawn={BattlePoint{1245,4140},BattlePoint{995,4100}};c.spawn_query_y={0,50};
    c.arena_half=7500;c.team_force={48,62};
    return c;
}

struct InstalledPoses final:IBorgBattleOrigins{
    const NativeBattleMvpView& view;
    const NativeBattleMvp& world;
    mutable unsigned socket_reads=0,receiver_reads=0,effect_reads=0;
    mutable BattleMvpVec origin{},receiver_centre{},effect_anchor{};
    explicit InstalledPoses(const NativeBattleMvpView& v,const NativeBattleMvp& w):view(v),world(w){}
    bool socket(unsigned owner,const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,
                const BorgBattleSocket& spec,BattleMvpVec* out)const override{
        check(owner==0&&tick==world.tick()&&frame==18&&spec.bone==7&&
              !world.bound_pose_publishable(),"the release samples its own installed pose visit");
        ++socket_reads;
        if(!view.package_socket(owner,actor,tick,move,frame,spec,nullptr,out))return false;
        BattleMvpVec again;
        check(view.package_socket(owner,actor,tick,move,frame,spec,nullptr,&again)&&again==*out,
              "release socket reads cannot advance the pose");
        origin=*out;
        return true;
    }
    bool area_receivers(const BattleMvpAreaReceiverQuery& q,std::span<BattleMvpAreaReceiverPoints> out)const override{
        check(&q.world()==&world&&q.target()==1&&out.size()==1&&world.area_receiver_query_current(q),
              "one current installed receiver in the cast route");
        if(!view.package_area_receivers(q,out))return false;
        ++receiver_reads;
        receiver_centre=out[0].first;
        return true;
    }
    bool recipient_effect_anchor(const BattleMvpRecipientEffectQuery& q,BattleMvpVec* out)const override{
        check(&q.world()==&world&&q.recipient()==1&&world.recipient_effect_query_current(q)&&
              world.recipient_size(1)->applied==1.05f,"the installed effect uses next-visit recipient pose and scale");
        ++effect_reads;
        if(!view.package_recipient_effect_anchor(q,out))return false;
        effect_anchor=*out;return true;
    }
};

struct PosedLedgeResult{
    unsigned release=0,contact=0,crossing=0,lower=0,returned=0,refreshes=0;
    unsigned fx_reserved=0,fx_anchored=0,fx_returned=0,first_draws=0,second_draws=0;
    BattleMvpVec before{},at_cross{},muzzle{},hit_centre{},impact{},fx_anchor{};
    unsigned size_expiry=0,neutral_return=0;
    f32 used_limit=0,target=1,first_applied=1,first_expired=1;
    std::vector<BattleMvpVec> approach;
};
PosedLedgeResult posed_ledge(Files& terrain,const char* stage,RenderEngine& render,
                            const std::array<pc::BorgBattlePackageFiles,2>& files,unsigned arm,bool powered,ByteView effect_bank,
                            PosedSizeRoute route={}){
    constexpr unsigned press=12,release=30,walk=55;
    constexpr std::array<f32,3> start{995,50,4100};
    const bool cast=arm!=0,emits=arm==1,stale=arm==2;
    const f32 target=emits?route.goal():1.f;
    const bool snaps=target>1;
    NativeBattleMvpView view;
    NativeBattleMvp world;
    std::string error;
    const bool with_fx=effect_bank.size!=0;
    const auto config=posed_ledge_config(files,powered,with_fx,route);
    std::array visuals{files[0].visuals(),files[1].visuals()};
    if(with_fx)visuals[0].impact_record_bank=effect_bank;
    if(!view.load_packages(terrain,stage,render,std::span(config.packages).first(2),visuals,&error))
        check(false,error.empty()?"installed visual loading refused":error.c_str());
    check(world.start(config,&view),"installed size duel admission refused");
    if(!view.update(world,&error))check(false,error.empty()?"installed opening pose refused":error.c_str());
    check(world.actors()[1].position==start&&world.actors()[0].position==BattleMvpVec{1245,0,4140},
          "the installed world admits both declared st03 roots");
    InstalledPoses poses(view,world);
    PosedLedgeResult result;
    u32 object=0;
    u8 countdown=0;
    for(unsigned n=1;n<=(route.follow_expiry?1000u:130u);++n){
        const auto previous=world.actors()[1].position;
        const bool grounded=world.actors()[1].grounded;
        const auto before=*world.recipient_size(1);
        std::array<GamePadState,2> pads{};
        std::array<BorgBattleInputs,2> actions{};
        pads[1].dpad_left=n>=walk&&!result.crossing;
        if(cast&&n==press)actions[0]=cast_edge;
        const auto reads=poses.receiver_reads;
        check(world.step(pads,false,&view,nullptr,nullptr,nullptr,actions,&poses),"the posed cast world returns each visit");
        const auto& sasuke=world.actors()[1];
        const auto after=*world.recipient_size(1);
        check(world.tick()==n&&sasuke.health==180&&world.actors()[0].health==config.packages[0]->health&&!world.hits()&&!sasuke.damage_taken&&
              !world.actors()[0].damage_credited&&world.last_attacker()==255&&world.last_receiver()==255&&
              world.team_force()==config.team_force,
              "posed growth has no HP, credit or Force write");
        std::vector<Event> ordered;
        for(const auto& event:world.package_events()){
            switch(event.kind){
            case Event::StockSpent:
                check(cast&&n==release&&!result.release&&event.actor==0&&event.frame==18&&event.value==1,
                      "one stock is paid on the authored marker");
                result.release=n;ordered.push_back(event.kind);break;
            case Event::SocketLaunch:
                check(emits&&n==release&&event.value==7&&event.object,"the emitted carrier owns the joint-seven socket");
                object=event.object;ordered.push_back(event.kind);break;
            case Event::Emitted:
                check(event.object==object,"same carrier crosses socket and emission");
                ordered.push_back(event.kind);break;
            case Event::SocketRefused:case Event::EmitRefused:
                check(stale&&n==release,"only stale release refuses its socket");
                ordered.push_back(event.kind);break;
            case Event::ProjectileContact:
                check(emits&&!result.contact&&event.object==object&&event.recipient==1&&!event.value&&n<walk,
                      "one posed zero-HP collision from the emitted carrier");
                result.contact=n;ordered.push_back(event.kind);break;
            case Event::Retired:
                check(event.object==object&&!result.returned,"the sole carrier returns once");
                result.returned=n;ordered.push_back(event.kind);break;
            case Event::SizeContactRefused:
                check(route.excluded&&event.value==u16(BorgSizeContactRefusal::Excluded)&&event.recipient==1,
                      "only the authored polarity exclusion may refuse contact size");
                ordered.push_back(event.kind);break;
            case Event::ProjectileContactClosed:
                ordered.push_back(event.kind);break;
            case Event::SizeRecipientEffectReserved:
                check(with_fx&&emits&&n==result.contact&&event.object==object&&event.recipient==1&&event.value==3,
                      "the installed cast reserves all three presentation records");
                result.fx_reserved=n;break;
            case Event::SizeRecipientEffectAnchored:
                check(with_fx&&emits&&n==result.contact+1&&event.value==1,"one installed recipient joint snapshot");
                result.fx_anchored=n;result.fx_anchor=poses.effect_anchor;break;
            case Event::SizeRecipientEffectReturned:
                check(with_fx&&emits&&n==result.contact+32&&after.remaining==868,"separate installed presentation return");
                result.fx_returned=n;break;
            case Event::SizeRecipientEffectRefused:
                check(false,"qualified installed anchor and capacity should not refuse");
                break;
            default:break;
            }
        }
        const auto carrier=std::find_if(world.projectiles().begin(),world.projectiles().end(),
                                       [&](const auto& p){return object&&p.id==object;});
        if(cast&&n==release){
            check(poses.socket_reads==1&&ordered==(stale?std::vector{Event::StockSpent,Event::SocketRefused,Event::EmitRefused}:
                    std::vector{Event::StockSpent,Event::SocketLaunch,Event::Emitted}),"debit precedes the exact launch/refusal events");
            check(stale?world.shots_spawned()==0:
                  carrier!=world.projectiles().end()&&carrier->previous==poses.origin&&carrier->package_radius==50,
                  "the carrier starts at the queried socket, or never exists");
            if(emits)result.muzzle=poses.origin;
            if(emits&&powered){
                check(carrier->size_carrier&&carrier->position==poses.origin&&carrier->life==30&&
                      carrier->size_carrier->shape_lock==CarrierShapeHandle{1,0}&&poses.receiver_reads==reads+1,
                      "installed powered birth uses the resolved socket and one current aim sample without motion");
                countdown=carrier->size_carrier->countdown;
            }
        }else if(result.contact==n){
            std::vector expected{Event::ProjectileContact};
            if(route.excluded)expected.push_back(Event::SizeContactRefused);
            expected.push_back(powered?Event::ProjectileContactClosed:Event::Retired);
            check(ordered==expected&&poses.receiver_reads==reads+1&&
                   carrier!=world.projectiles().end()&&!carrier->active&&carrier->package_damage==0&&
                   before.applied==1.f&&after.applied==1.f&&after.target==target&&after.remaining==(route.excluded?0:900),
                   "contact closes the carrier; only the target changes on that visit");
            result.target=after.target;
            result.hit_centre=poses.receiver_centre;result.impact=carrier->position;
            const auto& p=result.impact;const auto& q=result.hit_centre;
            check(std::abs(std::hypot(p[0]-q[0],p[1]-q[1],p[2]-q[2])-(powered?22.f:72.f))<.002f,
                  "the moving orb stops at its authored point on the current posed core");
        }else if(powered&&result.returned==n){
            check(ordered==std::vector{Event::Retired}&&result.contact&&n==result.contact+3&&
                  carrier!=world.projectiles().end()&&carrier->slot_free(),"closed carrier returns through existing slot custody");
        }else check(ordered.empty(),"no fallback or additional debit/contact");
        if(emits&&powered&&n>release&&carrier!=world.projectiles().end()&&carrier->active){
            check(carrier->size_carrier&&poses.receiver_reads==reads+1&&carrier->life==30-(n-release),
                  "posed size carrier spends one powered visit on the frozen receiver publication");
            const auto& flight=*carrier->size_carrier;
            if(flight.shape_lock&&countdown==1&&flight.countdown==2)++result.refreshes;
            countdown=flight.countdown;
        }
        if(result.contact&&n==result.contact+1){
            const f32 first=target>1?1.05f:target<1?.95f:1.f;
            check(after.remaining==(route.excluded?0:899)&&after.applied==first,"first applied size follows the world contact");
            result.first_applied=after.applied;
        }
        if(route.full_table&&result.contact&&n>result.contact){
            const auto age=n-result.contact;
            const auto remaining=route.excluded||age>=900?0u:900-age;
            const f32 wanted=remaining?target:1.f;
            const auto applied=before.applied<wanted?std::min(wanted,f32(before.applied+.05f)):
                               before.applied>wanted?std::max(wanted,f32(before.applied-.05f)):before.applied;
            check(after.remaining==remaining&&after.target==wanted&&after.applied==applied,
                  "native size clock advances exactly once per visit, including the return ramp");
        }
        if((!route.follow_expiry||!result.lower)&&(!stale||n!=release-1))
            if(!view.update(world,&error))check(false,error.c_str());
        if(emits&&powered&&n==release){
            render.begin_frame({});render.reset_arena();
            check(view.draw(render,world,640,480,&error)>0&&render.end_frame()&&view.package_body_draws(0)&&
                  view.package_body_draws(1),"the authored carrier uses the installed shared view");
        }
        if(with_fx&&result.contact){
            const auto age=n-result.contact;
            unsigned held=0;
            for(const auto& fx:world.impact_records())if(fx.ticks&&fx.recipient_effect){
                ++held;
                if(age){
                    auto expected=result.fx_anchor;
                    if(const auto i=fx.recipient_effect->part;i)expected[0]+=i==1?-8.f:8.f;
                    check(fx.position==expected&&fx.recipient_scale==1.05f,"installed effect does not follow later size or position");
                }
            }
            check(held==(age<32?3u:0u),"presentation slots remain held after carrier return and after drawing stops");
            if(age==1||age==16||age==31||age==32){
                render.begin_frame({});render.reset_arena();
                check(view.draw(render,world,640,480,&error)>0&&render.end_frame(),"shared view submits the authored impact models");
                const auto draws=view.impact_record_draws();
                if(age==1){check(draws>0,"first wave has an actual mesh submission");result.first_draws=draws;}
                else if(age==16){check(draws>=2,"second wave has submissions from both parts");result.second_draws=draws;}
                else check(!draws,"hidden or returned effect writes no draw");
            }
        }
        if(!result.crossing){
            result.approach.push_back(previous);
            f32 floor=0;
            check(view.height(sasuke.position[0],sasuke.position[2],previous[1],&floor),"accepted installed floor sample");
            if(sasuke.position[0]<826.01327f&&floor==5.f){
                check(grounded&&previous[1]>45&&previous[1]<=50&&sasuke.grounded==snaps&&
                      sasuke.position[1]==(snaps?5.f:previous[1])&&after.applied==target,
                      "same native stage step, opposite support verdict");
                result.crossing=n;result.before=previous;result.at_cross=sasuke.position;
                result.used_limit=*character_scaled_support_limit(40.f,before.applied);
                render.begin_frame({});render.reset_arena();
                check(view.draw(render,world,640,480,&error)>0&&render.end_frame()&&
                      view.package_body_draws(0)&&view.package_body_draws(1),"both installed bodies submit at the crossing");
            }else check(sasuke.grounded,"no premature departure before the ledge");
        }
        if(result.crossing&&!result.lower&&sasuke.grounded&&sasuke.position[1]==5.f){
            result.lower=n;
            if(!snaps&&!route.follow_expiry)break;
        }
        if(snaps&&result.crossing&&n==result.crossing+1){
            check(sasuke.grounded&&sasuke.position[1]==5.f,"the native snap stays on the lower plane next visit");
            if(!route.follow_expiry)break;
        }
        if(route.follow_expiry&&result.contact){
            const unsigned end=result.contact+900;
            if(n==end-1)check(after.remaining==1&&after.applied==target&&after.target==target,"last leased size sample");
            if(n==end){
                check(!after.remaining&&after.target==1.f&&after.applied==(target>1?f32(target-.05f):f32(target+.05f)),
                      "live native expiry clears the target before the first return step");
                result.size_expiry=n;result.first_expired=after.applied;
            }
            if(n>=end&&after.applied==1.f){
                result.neutral_return=n;break;
            }
        }
    }
    check(bool(result.release)==cast&&bool(result.contact)==emits&&result.crossing&&result.lower&&
          poses.socket_reads==unsigned(cast)&&world.shots_spawned()==unsigned(emits)&&
          ((snaps&&result.lower==result.crossing)||(!snaps&&result.lower>result.crossing)),
          "the complete posed route keeps its release, contact and support ownership");
    if(emits&&powered)check(result.refreshes&&result.returned==result.contact+3,"powered lane reaches a refresh and separate return");
    if(route.follow_expiry)check(result.size_expiry&&result.neutral_return,"one complete native size lease returned to neutral");
    if(with_fx)check(poses.effect_reads==unsigned(emits)&&bool(result.fx_returned)==emits,
                     "only the accepted installed cast allocates and returns a recipient effect");
    return result;
}

void installed_posed_ledge(const char* root,const char* stage,bool powered,bool with_fx=false){
    Files terrain;
    terrain.floor.resize(94812);
    check(std::fread(terrain.floor.data(),1,terrain.floor.size(),stdin)==terrain.floor.size(),"bounded primary st03 grid");
    std::vector<u8> effect_bank(with_fx?417956:0);
    if(with_fx)check(std::fread(effect_bank.data(),1,effect_bank.size(),stdin)==effect_bank.size(),"bounded normal common model bank");
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact installed pose payload");
    const ByteView fx{effect_bank.data(),effect_bank.size()};
    const auto files=installed_bodies(root);
    headless::Render backend;RenderEngine render(backend);
    std::string error;
    if(!render.initialize({},nullptr,&error))check(false,error.c_str());
    const auto control=posed_ledge(terrain,stage,render,files,0,powered,fx);
    for(unsigned arm=0;arm<3;++arm){
        const auto row=arm?posed_ledge(terrain,stage,render,files,arm,powered,fx):control;
        check(row.approach==control.approach&&row.crossing==control.crossing&&
              row.at_cross[0]==control.at_cross[0]&&row.at_cross[2]==control.at_cross[2]&&
              (arm!=2||row.lower==control.lower),"only the accepted size changes support, not the approach");
        std::printf("installed-posed-ledge: %u %u %u %u %u %08X %08X %08X %08X %08X %08X %08X\n",arm,row.release,row.contact,
                    row.crossing,row.lower,f32_to_bits(row.before[1]),f32_to_bits(row.at_cross[1]),f32_to_bits(row.used_limit),
                    f32_to_bits(row.before[0]),f32_to_bits(row.before[2]),f32_to_bits(row.at_cross[0]),f32_to_bits(row.at_cross[2]));
        if(arm==1){
            std::printf("installed-posed-cast:");
            for(const auto& p:{row.muzzle,row.hit_centre,row.impact})
                for(auto v:p)std::printf(" %08X",f32_to_bits(v));
            std::putchar('\n');
            if(powered)std::printf("installed-powered-cast: %u %u\n",row.refreshes,row.returned);
            if(with_fx)std::printf("installed-recipient-effect: %u %u %u %u %u %08X %08X %08X\n",
                                  row.fx_reserved,row.fx_anchored,row.fx_returned,row.first_draws,row.second_draws,
                                  f32_to_bits(row.fx_anchor[0]),f32_to_bits(row.fx_anchor[1]),f32_to_bits(row.fx_anchor[2]));
        }
    }
    render.shutdown();
}

void installed_size_cohort(const char* root,const char* stage){
    Files terrain;
    terrain.floor.resize(94812);
    check(std::fread(terrain.floor.data(),1,terrain.floor.size(),stdin)==terrain.floor.size()&&
          std::getc(stdin)==EOF&&!std::ferror(stdin),"bounded shared primary st03 grid");
    struct Sibling {const char* id;s8 steps;};
    for(const auto& sibling: {Sibling{"gg4e08:0902",1},Sibling{"gg4e08:0907",-1},
                              Sibling{"gg4e08:0909",2},Sibling{"gg4e08:090c",-2}}){
        const auto files=installed_bodies(root,sibling.id);
        // Each installed body owns a distinct texture binding. Do not reuse
        // the previous body's shared texture IDs across different packages.
        headless::Render backend;RenderEngine render(backend);
        std::string error;
        if(!render.initialize({},nullptr,&error))check(false,error.c_str());
        const auto live=posed_ledge(terrain,stage,render,files,1,true,{}, {sibling.steps,true,false,true});
        const auto masked=posed_ledge(terrain,stage,render,files,1,true,{}, {sibling.steps,true,true,false});
        check(live.release==masked.release&&live.contact==masked.contact&&live.returned==masked.returned&&
              live.impact==masked.impact&&live.approach==masked.approach&&live.crossing==masked.crossing&&
              live.at_cross[0]==masked.at_cross[0]&&live.at_cross[2]==masked.at_cross[2],
              "the authored mask changes size only, not stock, contact, custody or approach");
        const std::array rows{live,masked};
        for(unsigned i=0;i<rows.size();++i){
            const auto& row=rows[i];
            std::printf("installed-size-cohort: %s %u %u %u %u %u %u %u %u %u %08X %08X %08X %08X %08X %08X %08X\n",
                        sibling.id+7,i,row.release,row.contact,row.returned,row.refreshes,row.crossing,row.lower,
                        row.size_expiry,row.neutral_return,f32_to_bits(row.target),f32_to_bits(row.first_applied),
                        f32_to_bits(row.first_expired),f32_to_bits(row.used_limit),f32_to_bits(row.impact[0]),
                        f32_to_bits(row.impact[1]),f32_to_bits(row.impact[2]));
        }
        render.shutdown();
    }
}
}

int main(int argc,char** argv){
    if(argc==4){
        const std::string_view mode=argv[1];
        if(mode=="--posed-ledge"||mode=="--carrier-ledge"||mode=="--recipient-effect-ledge"){
            installed_posed_ledge(argv[2],argv[3],mode!="--posed-ledge",mode=="--recipient-effect-ledge");return 0;
        }
        if(mode=="--size-cohort"){installed_size_cohort(argv[2],argv[3]);return 0;}
    }
    check(argc==1||argc==3,"usage: native_size_receiver [--posed-ledge|--carrier-ledge|--recipient-effect-ledge|--size-cohort] [BORG_ROOT STAGE_ART]");
    authored();
    scaled_authored();
    if(argc==3)installed(argv[1],argv[2]);
}
