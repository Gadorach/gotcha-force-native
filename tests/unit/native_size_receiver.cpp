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
void installed(const char* root,const char* stage){
    const auto packages=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,2> files;
    std::string error;
    if(!pc::load_borg_battle_package(root,packages,"gg4e08:0902","normal",&files[0],&error)||
       !pc::load_borg_battle_package(root,packages,"gg4e08:000a","normal",&files[1],&error))check(false,error.c_str());
    check(!borg_package_casts_size(*files[0].definition)&&!files[1].definition->size_receiver,"default files remain unmodified");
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
}

int main(int argc,char** argv){
    check(argc==1||argc==3,"usage: native_size_receiver [BORG_ROOT STAGE_ART]");
    authored();
    scaled_authored();
    if(argc==3)installed(argv[1],argv[2]);
}
