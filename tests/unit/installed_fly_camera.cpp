#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include "engine/core/headless_backends.hpp"
#include "engine/gameplay/native_battle_mvp_view.hpp"
#include "platform/pc/borg_gameplay_load.hpp"
#include "platform/pc/stage_package_scan.hpp"

namespace {
using namespace gf;
void check(bool pass,std::string_view why){
    if(!pass){std::fprintf(stderr,"installed Fly camera: %.*s\n",int(why.size()),why.data());std::exit(1);}
}
void check(bool pass,const std::string* why){check(pass,*why);}

void run(const std::filesystem::path& root,std::string_view id){
    const auto bank=root/"borgs",stages=root/"stages";
    const auto packages=pc::scan_borg_packages(bank);
    std::string error;
    std::array<pc::BorgBattlePackageFiles,2> files;
    check(pc::load_borg_battle_package(bank,packages,id,"normal",&files[0],&error),&error);
    check(pc::load_borg_battle_package(bank,packages,"test:target","normal",&files[1],&error),&error);
    check(bool(files[0].definition->fly_toggle),"installed Fly profile required");
    auto catalog=pc::scan_stage_packages(stages);
    std::shared_ptr<const StagePackageSnapshot> stage;
    check(pc::pin_stage_package(stages,catalog,"example:workshop",&stage,&error),&error);
    headless::Render backend;
    RenderEngine render(backend);
    check(render.initialize({},nullptr,&error),&error);
    NativeBattleMvpView view;
    check(view.bind_stage(*stage,render,&error),&error);
    BattleMvpConfig config;
    config.declared_actors=3;config.teams_declared=true;config.teams={0,1,1};
    config.packages={files[0].definition,files[1].definition,files[1].definition};
    const std::array<std::string_view,3> markers{"pilot","jump-first","jump-second"};
    check(view.configure_stage_roster(view.stage_id(),markers,&config,&error),&error);
    const std::array assets{files[0].visuals(),files[1].visuals(),files[1].visuals()};
    check(view.load_packages(render,std::span(config.packages).first(3),assets,&error),&error);
    NativeBattleMvp world;
    check(world.start(config,&view)&&view.update(world,&error),&error);
    const auto opening=view.roster_framing(world,900,540);
    check(bool(opening.bodies[0]),"opening publishes current visible geometry");
    BattleCameraEnvelope expected;
    check(expected.observe(world.actors()[0].position,opening.bodies[0]->low,opening.bodies[0]->high),"seed stable reach");
    const auto first_width=opening.bodies[0]->high[0]-opening.bodies[0]->low[0];
    bool changed=false,stable=true;
    f32 reach=0,below=0,above=0;
    for(unsigned n=1;n<=95;++n){
        const std::array<GamePadState,kBattleMvpMaxActors> pads{};
        std::array<BorgBattleInputs,kBattleMvpMaxActors> inputs{};
        if(n==1)inputs[0].pressed=BorgBattleInputs::x;
        check(world.step_roster(pads,inputs,false,&view)&&view.update(world,&error),&error);
        const auto& actor=world.actors()[0];
        check(actor.package_fly.powered()&&!actor.grounded,"camera comparison follows actual Fly movement");
        for(const auto& [width,height]:{std::pair{900,540},std::pair{420,740}}){
            const auto frame=view.roster_framing(world,width,height);
            auto bodies=frame.bodies;
            check(bool(bodies[0]),"fresh visible bounds are still available to the HUD and occlusion");
            changed|=std::abs(bodies[0]->high[0]-bodies[0]->low[0]-first_width)>1.f;
            const auto& pos=actor.position;
            reach=std::max({reach,pos[0]-bodies[0]->low[0],bodies[0]->high[0]-pos[0],
                                 pos[2]-bodies[0]->low[2],bodies[0]->high[2]-pos[2]});
            below=std::max(below,pos[1]-bodies[0]->low[1]);above=std::max(above,bodies[0]->high[1]-pos[1]);
            check(expected.bounds(actor.position,&bodies[0]->low,&bodies[0]->high),"translate opening envelope with root");
            const auto camera=NativeBattleMvpView::roster_camera_for(world,width,height,bodies);
            for(unsigned k=0;k<3;++k)
                stable&=std::abs(camera.target[k]-frame.camera.target[k])<.002f&&
                        std::abs(camera.eye[k]-frame.camera.eye[k])<.002f;
            for(unsigned i=0;i<8;++i){
                BattleMvpVec corner;
                for(unsigned k=0;k<3;++k)corner[k]=(i&(1u<<k))?frame.bodies[0]->high[k]:frame.bodies[0]->low[k];
                f32 x,y;
                check(frame.camera.project(corner.data(),&x,&y,nullptr)&&x>=0&&x<=width&&y>=0&&y<=height,
                      "actual animated body remains inside both viewports");
            }
        }
    }
    if(!stable)std::fprintf(stderr,"%.*s: opening envelope %.1f/%.1f/%.1f; sampled reach %.1f/%.1f/%.1f\n",
        int(id.size()),id.data(),expected.radius,expected.below,expected.above,reach,below,above);
    check(stable,"camera does not refit to the animation's folded/extended wings");
    check(changed,"real model geometry changes as animation advances");
    check(world.start(config,&view),"restart replaces the camera round");
    check(!view.roster_framing(world,900,540).bodies[0],"restart refuses the old pose");
    view.reset_control_test_pose();
    check(view.update(world,&error)&&view.roster_framing(world,900,540).camera.cache_key()==opening.camera.cache_key(),
          "restart seeds fresh camera bounds");
    render.shutdown();
    std::printf("%.*s: 95 Fly ticks framed without wing-driven rescaling\n",int(id.size()),id.data());
}
} // namespace

int main(int argc,char** argv){
    if(argc==1)return 77; // the optional installed test never bundles retail assets
    check(argc==2,"supply the local Fly demo directory");
    run(argv[1],"gg4e08:0a00");
    run(argv[1],"gg4e08:0b00");
}
