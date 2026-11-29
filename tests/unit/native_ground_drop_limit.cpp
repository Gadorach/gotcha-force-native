#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/native_battle_mvp.hpp"
#include "engine/gameplay/stage_ground_surface.hpp"

namespace {
using namespace gf;
constexpr f32 edge=3802.6435546875f;
constexpr BattleMvpVec start{3920,110,-950};
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"native ground drop: %s\n",why);std::abort();}
}
struct Floor final:IBattleMvpTerrain{
    std::array<StihGrid,3> grids;
    bool read_stage(bool exact=true,std::array<unsigned,3> sizes={215748,126948,36484}){
        for(unsigned i=0;i<sizes.size();++i){
            std::vector<u8> raw(sizes[i]);
            if(std::fread(raw.data(),1,raw.size(),stdin)!=raw.size()||
               !grids[i].load({raw.data(),raw.size()},nullptr))return false;
        }
        return !exact||(std::getc(stdin)==EOF&&!std::ferror(stdin));
    }
    bool height(f32 x,f32 z,f32 ref,f32* out)const override{
        if(!grids[0].loaded()){*out=x>=edge?110:10;return true;}
        StageGroundActor actor;
        actor.fields_declared=true;actor.current24=actor.previous30=ref;
        constexpr StageGroundParameters scene{-7500,7500,500,0,-.5f,9000,-5000,true};
        StageGroundSurfaceResult surface;
        if(!stage_ground_surface({&grids[0],&grids[1],&grids[2]},scene,actor,{x,ref,z},45,&surface,nullptr)||
           !surface.inside||!surface.selected)return false;
        *out=surface.height;return true;
    }
};
const std::string profile=R"(GFBORG-GAMEPLAY 1
variant=normal
health=200
movement=grounded-v1|10|13|15
rig-prefix=body.prefix
pose-profile=body.pose
idle=0:0
walk=0:1
air=0:7
dash=0:2
move=kick|b|10|grounded|14|1:1
melee=kick|4|6|88|20|52|44|12
)";

void parser(){
    BorgGameplayProfile out;
    check(borg_read_gameplay_profile(profile+"ground-drop-limit=0\n",&out,nullptr)&&out.ground_drop_limit==0,
          "zero is a deliberate downward limit");
    auto edited=profile;edited.replace(edited.find("normal"),6,"edited");
    for(const auto& bad:{profile+"ground-drop-limit=-1\n",profile+"ground-drop-limit=301\n",
                        profile+"ground-drop-limit=nan\n",profile+"ground-drop-limit=40\nground-drop-limit=140\n",
                        edited+"ground-drop-limit=40\n"}){
        check(!borg_read_gameplay_profile(bad,&out,nullptr)&&out.ground_drop_limit==0,
              "unsupported limits refuse transactionally");
    }
}

void endpoints(const Floor& stage){
    NativeBorgContactRequest request;
    request.arena_half=7500;request.position={3810,110,-950};request.delta={-10,0};
    NativeBorgContactResult got;
    request.ground_drop_limit=40;
    check(native_borg_resolve_contact(request,&stage,&got)&&got.position==BattleMvpVec{3800,110,-950}&&!got.grounded,
          "observed upper crossing with 40 keeps Y and leaves the physical floor");
    request.position={3812,110,-950};request.delta={-12,0};request.ground_drop_limit=140;
    check(native_borg_resolve_contact(request,&stage,&got)&&got.position==BattleMvpVec{3800,10,-950}&&got.grounded,
          "observed within-limit crossing snaps on its accepted step");
    request.ground_drop_limit=100;
    check(native_borg_resolve_contact(request,&stage,&got)&&got.position[1]==10&&got.grounded,
          "exact drop equality still snaps");
    request.position={3800,10,-950};request.delta={10,0};request.ground_drop_limit=140;
    check(native_borg_resolve_contact(request,&stage,&got),"return toward the upper floor");
    request.ground_drop_limit.reset();
    NativeBorgContactResult baseline;
    check(native_borg_resolve_contact(request,&stage,&baseline)&&baseline.position==got.position&&
          baseline.terrain_blocked==got.terrain_blocked&&baseline.grounded==got.grounded&&
          (stage.grids[0].loaded()||(got.terrain_blocked&&got.position==request.position)),
          "the high drop allowance cannot widen climbing or choose a different floor");
    request.position={3810,110,-950};request.delta={-10,0};request.other_active=true;
    request.other_position={3720,110,-950};request.ground_drop_limit=140;
    check(native_borg_resolve_contact(request,&stage,&got)&&got.body_hit&&got.grounded&&got.position[1]==110,
          "native peer contact can cut the crossing before the floor decision");
    request.grounded=false;
    check(!native_borg_resolve_contact(request,&stage,&got),"detached airborne callers cannot use the ground limit");
}

void cohort(const Floor& stage){
    for(unsigned i=0;i<8;++i){
        std::array<u8,9*4> row{};
        check(std::fread(row.data(),1,row.size(),stdin)==row.size(),"bounded cohort endpoint");
        std::array<f32,9> field;
        for(unsigned k=0;k<field.size();++k)field[k]=load_be_f32(row.data()+4*k);
        const auto [x0,y0,z0,x1,y1,z1,from,to,limit]=field;
        check(x0>=edge&&x1<edge&&z0==z1&&from==110&&to==10&&y0==from&&
              (y1==from||y1==to)&&limit>0&&limit<=300,"exact cross-edge endpoint domain");
        f32 floor_from=0,floor_to=0;
        check(stage.height(x0,z0,y0,&floor_from)&&stage.height(x1,z1,y0,&floor_to)&&
              floor_from==from&&floor_to==to,"native grid selects the same old and new planes");
        NativeBorgContactRequest request;
        request.arena_half=7500;request.position={x0,y0,z0};request.delta={x1-x0,z1-z0};
        request.ground_drop_limit=limit;
        NativeBorgContactResult got;
        check(native_borg_resolve_contact(request,&stage,&got)&&got.position==BattleMvpVec{x1,y1,z1}&&
              got.grounded==(y1==to),"native support applies the actual source crossing decision");
    }
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact end of ledge cohort");
    std::puts("Ledge cohort: eight native endpoint/plane verdicts PASS");
}

void threshold(const Floor& stage,unsigned height,unsigned count=2){
    unsigned changes=0;
    for(unsigned i=0;i<count;++i){
        std::array<u8,9*4> row{};
        check(std::fread(row.data(),1,row.size(),stdin)==row.size(),"bounded threshold endpoint");
        std::array<f32,9> field;
        for(unsigned k=0;k<field.size();++k)field[k]=load_be_f32(row.data()+4*k);
        const auto [x0,y0,z0,x1,y1,z1,from,to,limit]=field;
        check(z0==z1&&std::abs(x1-x0)>0&&std::abs(x1-x0)<=32&&from-to==f32(height)&&y0==from&&
              (y1==from||y1==to)&&limit>0&&limit<=300,"exact threshold endpoint domain");
        f32 floor_from=0,floor_to=0;
        check(stage.height(x0,z0,y0,&floor_from)&&stage.height(x1,z1,y0,&floor_to)&&
              floor_from==from&&floor_to==to,"threshold grids select both original planes");
        const auto test=[&](std::optional<f32> drop_limit,f32 expected_y){
            NativeBorgContactRequest request;
            request.arena_half=7500;request.position={x0,y0,z0};request.delta={x1-x0,z1-z0};
            request.ground_drop_limit=drop_limit;
            NativeBorgContactResult got;
            check(native_borg_resolve_contact(request,&stage,&got)&&got.position==BattleMvpVec{x1,expected_y,z1}&&
                  got.grounded==(expected_y==to),"keeps the accepted X/Z with the expected support verdict");
        };
        test(limit,y1);
        const auto baseline=height>45?from:to;
        test({},baseline);
        changes+=unsigned(baseline!=y1);
    }
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact end of ledge thresholds");
    std::printf("Ledge threshold %u: %u native endpoint verdicts, %u differ from default\n",height,count,changes);
}

unsigned move(const Floor& stage,std::string_view row,bool drops,bool opted){
    NativeBattleMvp world;
    auto body=std::make_shared<BorgGameplayProfile>(),peer=std::make_shared<BorgGameplayProfile>();
    check(borg_read_gameplay_profile(profile+std::string(row),body.get(),nullptr)&&
          borg_read_gameplay_profile(profile,peer.get(),nullptr),"authored duel profiles");
    BattleMvpConfig config;
    config.packages={body,peer};config.arena_half=7500;
    config.spawn={BattlePoint{start[0],start[2]},BattlePoint{150,300}};
    config.spawn_query_y[0]=110;
    if(opted)check(!world.start(config),"this option needs a terrain owner");
    check(world.start(config,&stage)&&world.actors()[0].position==start&&!world.tick(),"starts on the original upper floor");
    std::array<GamePadState,2> pads{};
    pads[0].dpad_left=true;pads[1].dpad_down=true;
    Floor foreign;
    if(opted)check(!world.step(pads,false,&foreign)&&!world.tick()&&world.actors()[0].position==start,
                   "reject a foreign terrain before moving or consuming a visit");
    unsigned crossed=0;
    bool landed=false;
    for(unsigned n=1;n<=80;++n){
        if(crossed)pads[0]={};
        check(world.step(pads,false,&stage),"advance both native actors");
        const auto& player=world.actors()[0];
        if(!crossed&&player.position[0]<edge){
            crossed=n;
            check(player.grounded!=drops&&player.position[1]==(drops?110.f:10.f)&&player.vertical_speed==0,
                  "the native accepted X/Z step publishes its declared drop verdict");
        }
        if(crossed&&n>crossed&&player.grounded){
            check(player.position[1]==10,"native touchdown stands on the lower floor");
            landed=true;break;
        }
    }
    check(crossed&&landed&&world.actors()[1].position[2]!=300&&!world.hits(),
          "independent peer moves while the player completes its route");
    return crossed;
}
}

int main(int argc,char** argv){
    Floor floor;
    if(argc==2&&std::string_view(argv[1])=="--p125-ledge"){
        check(floor.read_stage(false,std::array{94812u,52556u,14356u}),"bounded p125 st03 grids");
        threshold(floor,45,4);
        return 0;
    }
    if(argc==3&&std::string_view(argv[1])=="--p076-ledge"){
        const std::string_view value=argv[2];
        check(value=="100"||value=="185","declared p076 ledge height");
        check(value=="100"?floor.read_stage(false):floor.read_stage(false,std::array{38260u,108564u,28332u}),
              "bounded p076 ledge grids");
        threshold(floor,value=="100"?100u:185u,4);
        return 0;
    }
    if(argc==3&&std::string_view(argv[1])=="--threshold"){
        const std::string_view value=argv[2];
        check(value=="45"||value=="50"||value=="70","declared short ledge height");
        check(floor.read_stage(false,value=="70"?std::array{38260u,108564u,28332u}:std::array{94812u,52556u,14356u}),
              "bounded threshold grids");
        threshold(floor,value=="45"?45u:value=="50"?50u:70u);
        return 0;
    }
    if(argc==2&&std::string_view(argv[1])=="--cohort-st42"){
        check(floor.read_stage(false),"bounded cohort grids");
        cohort(floor);
        return 0;
    }
    if(argc==2&&std::string_view(argv[1])=="--st42")check(floor.read_stage(),"exact bounded static grid inlet");
    else check(argc==1,"expected a default or st42 test");
    parser();
    endpoints(floor);
    const auto base=move(floor,"",true,false);
    const auto narrow=move(floor,"ground-drop-limit=40\n",true,true);
    const auto equal=move(floor,"ground-drop-limit=100\n",false,true);
    const auto wide=move(floor,"ground-drop-limit=140\n",false,true);
    check(base==narrow&&base==equal&&base==wide,"downward policy does not change the walk to the edge");
    std::printf("Native drop limit: crossing %u; default/40 fall, 100/140 snap; rise and peer controls PASS\n",base);
}
