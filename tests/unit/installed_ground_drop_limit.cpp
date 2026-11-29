#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "engine/core/headless_backends.hpp"
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"installed ground drop: %s\n",why);std::abort();}
}
class Files final:public IFileSystem{
public:
    std::vector<u8> floor;
    bool file_size(const std::string& path,u64* bytes)override{
        if(!bytes)return false;
        if(!floor.empty()&&path.ends_with("/floor.stih")){*bytes=floor.size();return true;}
        std::error_code e;
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(path,e))||e)return false;
        *bytes=std::filesystem::file_size(path,e);return !e;
    }
    bool read(const std::string& path,std::vector<u8>& out)override{
        if(!floor.empty()&&path.ends_with("/floor.stih")){out=floor;return true;}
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
    BattleMvpVec previous_root{};
    bool grounded=false;
    BattleMvpVec peer_at_cross{};
    std::vector<BattleMvpVec> approach;
};
struct Route{
    std::string_view id,peer;
    f32 limit;
    BattleMvpVec start,peer_start;
    f32 edge,lower;
    bool right,short_ledge;
    bool authored=false;
};
Result exercise(Files& files,const char* assets,const char* root,const Route& route,
                bool opted,bool will_drop){
    const std::optional<f32> limit=opted?std::optional{route.limit}:std::nullopt;
    const auto catalog=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,2> package;
    std::string error;
    if(!pc::load_borg_battle_package(root,catalog,route.id,"normal",&package[0],&error)||
       !pc::load_borg_battle_package(root,catalog,route.peer,"normal",&package[1],&error))check(false,error.c_str());
    check(package[0].definition->ground_drop_limit==limit&&!package[1].definition->ground_drop_limit,
          "the actual generated subject/peer profiles have the declared scope");
    const std::array visual{package[0].visuals(),package[1].visuals()};
    headless::Render backend;RenderEngine render(backend);
    NativeBattleMvpView view;NativeBattleMvp world;
    BattleMvpConfig config;
    config.packages={package[0].definition,package[1].definition};config.arena_half=route.authored?1800.f:7500.f;
    config.spawn={BattlePoint{route.start[0],route.start[2]},BattlePoint{route.peer_start[0],route.peer_start[2]}};
    config.spawn_query_y={route.start[1],route.peer_start[1]};
    if(!render.initialize({},nullptr,&error)||
       !view.load_packages(files,assets,render,std::span(config.packages).first(2),visual,&error)||
       !world.start(config,&view)||!view.update(world,&error))check(false,error.c_str());
    check(world.actors()[0].position==route.start,"actual view starts the subject on the upper plane");
    const auto draw=[&]{
        render.begin_frame({});render.reset_arena();
        check(view.draw(render,world,640,480,&error)>0&&render.end_frame()&&
              view.package_body_draws(0)>0&&view.package_body_draws(1)>0,"both installed bodies submit on this frame");
    };
    draw();
    const auto peer_start=world.actors()[1].position;
    std::array<GamePadState,2> pad{};
    if(route.authored)pad[0].dpad_up=true;
    else{pad[0].dpad_left=!route.right;pad[0].dpad_right=route.right;pad[1].dpad_down=true;}
    const auto movement_frame=NativeBattleMvpView::roster_movement_frame(world);
    Result out;
    const auto search_ticks=route.authored?360u:route.short_ledge?160u:100u;
    for(unsigned n=1;n<=search_ticks;++n){
        if(out.crossing)pad[0]={};
        const auto before=world.actors()[0].position;
        const auto grounded=world.actors()[0].grounded;
        if(!world.step(pad,false,&view,nullptr,route.authored?&movement_frame:nullptr)||
           !view.update(world,&error))check(false,error.c_str());
        const auto& subject=world.actors()[0];
        if(!out.crossing){
            out.approach.push_back(before);
            f32 selected=0;
            check(view.height(subject.position[0],subject.position[2],before[1],&selected),"accepted native endpoint has a floor");
            const auto lane=subject.position[route.authored?2:0];
            if((route.right?lane>route.edge:lane<route.edge)&&selected==route.lower){
                const auto drop=f32(before[1]-selected);
                if(!grounded||drop<=0||will_drop!=(drop>limit.value_or(config.step_height)))
                    std::fprintf(stderr,"%.*s tick %u: entering %.6f, sampled %.6f, limit %.6f, grounded %u\n",
                                 int(route.id.size()),route.id.data(),n,before[1],selected,limit.value_or(config.step_height),unsigned(grounded));
                check(grounded&&drop>0&&will_drop==(drop>limit.value_or(config.step_height)),
                      "measured drop distinguishes the declared limits");
                out.crossing=n;out.crossed_root=subject.position;out.previous_root=before;out.grounded=subject.grounded;
                out.peer_at_cross=world.actors()[1].position;
                check(subject.grounded!=will_drop&&subject.position[1]==(will_drop?before[1]:selected)&&subject.vertical_speed==0,
                      "the installed walking body publishes its actual drop-versus-snap decision");
                draw();
            }else check(subject.grounded,"no premature departure on the ledge approach");
        }
        if(out.crossing&&subject.grounded&&subject.position[1]==route.lower&&!out.lower){
            out.lower=n;
            if(n!=out.crossing)draw();
            break;
        }
    }
    check(out.crossing&&out.lower&&(out.peer_at_cross==peer_start)==route.authored&&
          !world.hits()&&!world.shots_spawned(),"expected peer behavior and an uninterrupted ground route");
    render.shutdown();
    return out;
}
std::array<Result,2> compare(Files& files,const char* assets,const char* base_root,const char* opted_root,
                             const Route& route,bool base_drop,bool opted_drop){
    auto base=exercise(files,assets,base_root,route,false,base_drop);
    auto opted=exercise(files,assets,opted_root,route,true,opted_drop);
    check(base.crossing==opted.crossing&&base.crossed_root[0]==opted.crossed_root[0]&&
          base.crossed_root[2]==opted.crossed_root[2]&&base.peer_at_cross==opted.peer_at_cross&&
          base.approach==opted.approach,"the authored limit does not change the approach or steering");
    return {std::move(base),std::move(opted)};
}
void read_floor(Files& files,std::size_t size){
    files.floor.resize(size);
    check(std::fread(files.floor.data(),1,size,stdin)==size,"bounded original primary collision grid");
}

void short_ledges(const char* base_root,const char* opted_root,const char* art){
    constexpr std::array routes{
        Route{"gg4e08:000a","gg4e08:0000",40,{997,50,4100},{150,0,300},826.01327f,5,false,true},
        Route{"gg4e08:0004","gg4e08:0000",50,{-3404,50,-3098},{150,0,300},-3304.61885f,0,true,true},
        Route{"gg4e08:0501","gg4e08:0000",70,{-4050,70,-381},{150,0,300},-3950.0029296875f,0,true,true},
    };
    Files files;
    for(unsigned i=0;i<routes.size();++i){
        if(i!=1)read_floor(files,i==0?94812u:38260u);
        const auto& route=routes[i];
        const auto [base,opted]=compare(files,art,base_root,opted_root,route,i!=0,i==0);
        const auto id=route.id;
        std::printf("installed-short-ledge: %.*s %u %u %u %08X %08X %08X\n",int(id.size()),id.data(),
                    base.crossing,base.lower,opted.lower,f32_to_bits(base.previous_root[1]),
                    f32_to_bits(base.crossed_root[1]),f32_to_bits(opted.crossed_root[1]));
    }
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact end of short ledge grids");
}

void p076_ledges(const char* base_root,const char* opted_root,const char* art){
    Files files;
    for(bool high:{false,true}){
        read_floor(files,high?38260u:215748u);
        for(std::string_view id:{"gg4e08:0600","gg4e08:0608","gg4e08:0616","gg4e08:061c"}){
            const Route route{id,"gg4e08:000a",140,high?BattleMvpVec{-3000,185,-2800}:BattleMvpVec{3920,110,-950},
                              high?BattleMvpVec{150,0,300}:BattleMvpVec{3650,10,-650},
                              high?-2884.899733f:3802.6435546875f,high?0.f:10.f,high,true};
            const auto [base,opted]=compare(files,art,base_root,opted_root,route,true,high);
            if(high)check(base.lower==opted.lower,"an over-limit p076 drop keeps the authored landing timeline");
            else check(opted.lower==opted.crossing&&base.lower>opted.lower,"the within-limit p076 case snaps on the step");
            std::printf("installed-p076-ledge: %.*s %u %u %u %u %08X %08X\n",int(id.size()),id.data(),high?185u:100u,
                        base.crossing,base.lower,opted.lower,f32_to_bits(base.crossed_root[1]),f32_to_bits(opted.crossed_root[1]));
        }
    }
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact end of p076 primary grids");
}

void p125_ledge(const char* base_root,const char* opted_root,const char* art){
    Files files;
    read_floor(files,94812u);
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact end of p125 primary grid");
    for(std::string_view id:{"gg4e08:0900","gg4e08:0908","gg4e08:090d"}){
        const Route route{id,"gg4e08:0000",40,{993,50,4100},{150,0,300},826.01327f,5,false,true};
        const auto [base,opted]=compare(files,art,base_root,opted_root,route,false,true);
        check(base.lower==base.crossing&&opted.lower>opted.crossing,"the p125 limit only changes the accepted down step");
        std::printf("installed-p125-ledge: %.*s %u %u %u %08X %08X %08X\n",int(id.size()),id.data(),
                    base.crossing,base.lower,opted.lower,f32_to_bits(base.previous_root[1]),
                    f32_to_bits(base.crossed_root[1]),f32_to_bits(opted.crossed_root[1]));
    }
}

void authored_ledges(const char* base_root,const char* opted_root,const char* stages){
    Files files;
    struct Case{std::string_view id;unsigned height,limit;};
    for(const auto& test:std::array{Case{"gg4e08:0600",100,140},Case{"gg4e08:0600",185,140},
             Case{"gg4e08:0900",45,40},Case{"gg4e08:0004",50,50},Case{"gg4e08:0501",70,70},
             Case{"gg4e08:0102",100,40}}){
        const auto assets=std::string(stages)+"/drop-"+std::to_string(test.height);
        const Route route{test.id,"test:target",f32(test.limit),{0,f32(test.height),-115},
                          {0,0,820},0,0,true,true,true};
        const auto [base,opted]=compare(files,assets.c_str(),base_root,opted_root,route,test.height>45,test.height>test.limit);
        std::printf("authored-ledge: %.*s height=%u crossing=%u lower=%u/%u\n",int(test.id.size()),test.id.data(),
                    test.height,base.crossing,base.lower,opted.lower);
    }
}
}

int main(int argc,char** argv){
    if(argc==5&&std::string_view(argv[1])=="--authored-ledges"){authored_ledges(argv[2],argv[3],argv[4]);return 0;}
    if(argc==5&&std::string_view(argv[1])=="--p125-ledge"){p125_ledge(argv[2],argv[3],argv[4]);return 0;}
    if(argc==5&&std::string_view(argv[1])=="--p076-ledges"){p076_ledges(argv[2],argv[3],argv[4]);return 0;}
    if(argc==5&&std::string_view(argv[1])=="--short-ledges"){short_ledges(argv[2],argv[3],argv[4]);return 0;}
    check(argc==1||argc==4,"expected BASE_BORGS ENABLED_BORGS STAGE_ART");
    if(argc==1)return 0;
    Files files;
    read_floor(files,215748);
    check(std::getc(stdin)==EOF&&!std::ferror(stdin),"exact end of primary st42 grid");
    for(const auto& [id,limit]:std::array{std::pair{"gg4e08:0102",40.f},std::pair{"gg4e08:0600",140.f}}){
        const Route route{id,"gg4e08:000a",limit,{3920,110,-950},{3650,10,-650},3802.6435546875f,10,false,false};
        const auto [base,opted]=compare(files,argv[3],argv[1],argv[2],route,true,limit==40);
        if(limit==40)check(base.lower==opted.lower,"the narrow opt-in retains the baseline fall on a 100-unit drop");
        std::printf("installed-ground-drop: %s %u %u %u %.0f %u %.0f\n",id,base.crossing,
                    base.lower,opted.lower,base.crossed_root[1],unsigned(opted.grounded),opted.crossed_root[1]);
    }
}
