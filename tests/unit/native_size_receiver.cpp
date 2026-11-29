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
    bool height(f32 x,f32,f32,f32* out)const override{*out=x<edge?upper:0.f;return true;}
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
void installed(const char* root,const char* stage){
    const auto packages=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,2> files;
    std::string error;
    if(!pc::load_borg_battle_package(root,packages,"gg4e08:0902","normal",&files[0],&error)||
       !pc::load_borg_battle_package(root,packages,"gg4e08:000a","normal",&files[1],&error))check(false,error.c_str());
    check(!borg_package_casts_size(*files[0].definition)&&!files[1].definition->size_receiver,"default files remain unmodified");
    const std::array assets{files[0].visuals(),files[1].visuals()};
    std::vector<StihTriangle> triangles;
    const auto rect=[&](f32 x0,f32 x1,f32 y){
        auto a=stage_ground_fixture::triangle(y),b=a;
        a.vertices={{{x0,y,-1000},{x0,y,1000},{x1,y,-1000}}};
        b.vertices={{{x1,y,1000},{x1,y,-1000},{x0,y,1000}}};
        triangles.push_back(a);triangles.push_back(b);
    };
    rect(-1000,edge,upper);rect(edge,1000,0);
    Files terrain;
    terrain.floor=stage_ground_fixture::bytes(triangles);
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
    render.shutdown();
}
}

int main(int argc,char** argv){
    check(argc==1||argc==3,"usage: native_size_receiver [BORG_ROOT STAGE_ART]");
    authored();
    if(argc==3)installed(argv[1],argv[2]);
}
