#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "engine/core/headless_backends.hpp"
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;
constexpr f32 edge=3802.6435546875f;
constexpr BattleMvpVec top{3920,110,-950};
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"installed ground drop: %s\n",why);std::abort();}
}
class Files final:public IFileSystem{
public:
    std::vector<u8> floor;
    bool file_size(const std::string& path,u64* bytes)override{
        if(!bytes)return false;
        if(path.ends_with("/floor.stih")){*bytes=floor.size();return true;}
        std::error_code e;
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(path,e))||e)return false;
        *bytes=std::filesystem::file_size(path,e);return !e;
    }
    bool read(const std::string& path,std::vector<u8>& out)override{
        if(path.ends_with("/floor.stih")){out=floor;return true;}
        u64 bytes=0;if(!file_size(path,&bytes)||!bytes||bytes>(32u<<20))return false;
        std::ifstream src(path,std::ios::binary);out.resize(std::size_t(bytes));
        return bool(src.read(reinterpret_cast<char*>(out.data()),std::streamsize(bytes)));
    }
    bool exists(const std::string& path)override{u64 bytes=0;return file_size(path,&bytes);}
    bool write(const std::string&,const u8*,std::size_t)override{return false;}
    bool erase(const std::string&)override{return false;}
};
struct Result{
    unsigned crossing=0,lower=0;
    BattleMvpVec crossed_root{};
    bool grounded=false;
    BattleMvpVec peer_at_cross{};
};
Result exercise(Files& files,const char* assets,const char* root,std::string_view id,
                std::optional<f32> limit,bool will_drop){
    const auto catalog=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,2> package;
    std::string error;
    if(!pc::load_borg_battle_package(root,catalog,id,"normal",&package[0],&error)||
       !pc::load_borg_battle_package(root,catalog,"gg4e08:000a","normal",&package[1],&error))check(false,error.c_str());
    check(package[0].definition->ground_drop_limit==limit&&!package[1].definition->ground_drop_limit,
          "the actual generated subject/peer profiles have the declared scope");
    const std::array visual{package[0].visuals(),package[1].visuals()};
    headless::Render backend;RenderEngine render(backend);
    NativeBattleMvpView view;NativeBattleMvp world;
    BattleMvpConfig config;
    config.packages={package[0].definition,package[1].definition};config.arena_half=7500;
    config.spawn={BattlePoint{top[0],top[2]},BattlePoint{3650,-650}};
    config.spawn_query_y={110,10};
    if(!render.initialize({},nullptr,&error)||
       !view.load_packages(files,assets,render,std::span(config.packages).first(2),visual,&error)||
       !world.start(config,&view)||!view.update(world,&error))check(false,error.c_str());
    check(world.actors()[0].position==top,"actual view starts the subject on the upper plane");
    const auto draw=[&]{
        render.begin_frame({});render.reset_arena();
        check(view.draw(render,world,640,480,&error)>0&&render.end_frame()&&
              view.package_body_draws(0)>0&&view.package_body_draws(1)>0,"both installed bodies submit on this frame");
    };
    draw();
    const auto peer_start=world.actors()[1].position;
    std::array<GamePadState,2> pad{};
    pad[0].dpad_left=true;pad[1].dpad_down=true;
    Result out;
    for(unsigned n=1;n<=100;++n){
        if(out.crossing)pad[0]={};
        if(!world.step(pad,false,&view)||!view.update(world,&error))check(false,error.c_str());
        const auto& subject=world.actors()[0];
        if(!out.crossing&&subject.position[0]<edge){
            out.crossing=n;out.crossed_root=subject.position;out.grounded=subject.grounded;
            out.peer_at_cross=world.actors()[1].position;
            check(subject.grounded!=will_drop&&subject.position[1]==(will_drop?110.f:10.f)&&subject.vertical_speed==0,
                  "the installed walking body publishes its actual drop-versus-snap decision");
            draw();
        }
        if(out.crossing&&subject.grounded&&subject.position[1]==10&&!out.lower){
            out.lower=n;
            if(n!=out.crossing)draw();
            break;
        }
    }
    check(out.crossing&&out.lower&&out.peer_at_cross!=peer_start&&
          !world.hits()&&!world.shots_spawned(),"independently moving peer and an uninterrupted ground route");
    render.shutdown();
    return out;
}
}

int main(int argc,char** argv){
    check(argc==1||argc==4,"expected BASE_BORGS ENABLED_BORGS STAGE_ART");
    if(argc==1)return 0;
    Files files;
    files.floor.resize(215748);
    check(std::fread(files.floor.data(),1,files.floor.size(),stdin)==files.floor.size()&&
          std::getc(stdin)==EOF&&!std::ferror(stdin),"bounded original primary st42 collision grid");
    for(const auto& [id,limit]:std::array{std::pair{"gg4e08:0102",40.f},std::pair{"gg4e08:0600",140.f}}){
        const auto base=exercise(files,argv[3],argv[1],id,{},true);
        const auto opted=exercise(files,argv[3],argv[2],id,limit,limit==40);
        check(base.crossing==opted.crossing&&base.crossed_root[0]==opted.crossed_root[0]&&
              base.crossed_root[2]==opted.crossed_root[2]&&base.peer_at_cross==opted.peer_at_cross,
              "the authored limit does not change approach or steering");
        if(limit==40)check(base.lower==opted.lower,"the narrow opt-in retains the baseline fall on a 100-unit drop");
        std::printf("installed-ground-drop: %s %u %u %u %.0f %u %.0f\n",id,base.crossing,
                    base.lower,opted.lower,base.crossed_root[1],unsigned(opted.grounded),opted.crossed_root[1]);
    }
}
