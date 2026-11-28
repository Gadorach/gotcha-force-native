#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "engine/core/headless_backends.hpp"
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;
using Event=BorgBattleEventKind;

void check(bool ok,const char* reason){
    if(!ok){std::fprintf(stderr,"placement launch: %s\n",reason);std::abort();}
}
bool near(const BattleMvpVec& a,const BattleMvpVec& b){
    for(unsigned k=0;k<3;++k)if(!std::isfinite(a[k])||!std::isfinite(b[k])||std::abs(a[k]-b[k])>.0001f)return false;
    return true;
}
void math(){
    CharacterPoseRig rig;
    rig.loaded=rig.binding.loaded=true;
    rig.binding.bones.resize(9);
    CharacterWorldPose pose;
    pose.matrices.resize(9);
    for(unsigned i=0;i<9;++i){
        rig.binding.bones[i].joint_offset=4*(i+1);
        pose.joint_offsets.push_back(4*(i+1));
    }
    constexpr f32 quarter=1.5707963268f;
    const BattleMvpVec point_root{30,40,50},direction_root{600,700,800},scale{3,2,4},zero{};
    pose.matrices[8]=mat4_multiply(mat4_translation(point_root.data()),mat4_rotation_y(quarter));
    pose.matrices[1]=mat4_multiply(mat4_translation(direction_root.data()),mat4_multiply(mat4_rotation_z(quarter),mat4_scale(scale.data())));
    BorgBattlePlacementLaunch spec{8,1,{2,3,4},16384};
    BattleMvpPlacementLaunch sample;
    check(native_borg_placement_launch_from_pose(rig,pose,spec,&sample)&&near(sample.point,{34,43,48})&&
          near(sample.direction,{0,1,0}),"point uses its own translation and rotation while direction uses the other basis and normalizes");
    spec.yaw=-16384;
    check(native_borg_placement_launch_from_pose(rig,pose,spec,&sample)&&near(sample.point,{34,43,48})&&
          near(sample.direction,{0,-1,0}),"signed local yaw changes direction without moving the point");
    const auto saved=sample;
    std::swap(pose.joint_offsets[1],pose.joint_offsets[8]);
    check(!native_borg_placement_launch_from_pose(rig,pose,spec,&sample),"a pose with swapped identities is refused");
    std::swap(pose.joint_offsets[1],pose.joint_offsets[8]);
    pose.matrices[1]=mat4_scale(zero.data());
    check(!native_borg_placement_launch_from_pose(rig,pose,spec,&sample)&&sample.point==saved.point&&
          sample.direction==saved.direction,"degenerate direction does not publish even a valid point");
}

class Files final:public IFileSystem {
public:
    bool file_size(const std::string& name,u64* size)override{
        std::error_code e;
        if(!size||!std::filesystem::is_regular_file(std::filesystem::symlink_status(name,e))||e)return false;
        *size=std::filesystem::file_size(name,e);return !e;
    }
    bool read(const std::string& name,std::vector<u8>& bytes)override{
        u64 n=0;if(!file_size(name,&n)||!n||n>(32u<<20))return false;
        std::ifstream file(name,std::ios::binary);
        bytes.resize(std::size_t(n));return bool(file.read(reinterpret_cast<char*>(bytes.data()),std::streamsize(n)));
    }
    bool exists(const std::string& name)override{u64 n=0;return file_size(name,&n);}
    bool write(const std::string&,const u8*,std::size_t)override{return false;}
    bool erase(const std::string&)override{return false;}
};

// Local authored witness over the installed model/rig. No authored
// close-B action, source pose cue, stock table or area is copied into it.
std::shared_ptr<const BorgGameplayProfile> authored(const pc::BorgBattlePackageFiles& body,BorgBattlePlacementLaunch spec){
    auto p=std::make_shared<BorgGameplayProfile>(*body.definition);
    p->moves.clear();p->projectiles.clear();p->stocks={{"test-stock",2,0}};
    BorgBattleProjectileDefinition projectile;
    projectile.id="parent";projectile.visual=BorgAttackVisual::Orb;projectile.count=1;
    projectile.speed=5;projectile.radius=18;projectile.lifetime=120;projectile.damage=9;
    projectile.placement_hp=1;projectile.placement_launch=spec;
    p->projectiles.push_back(projectile);
    BorgBattleMove move;
    move.id="authored-placement";move.button=BorgBattleButton::B;move.duration=4;
    move.context=BorgBattleContext::Grounded;move.static_pose=true;
    move.releases.push_back({1,0,1,0});
    p->moves.push_back(move);
    check(borg_gameplay_profile_valid(*p),"authored placement witness profile");
    return p;
}

BattleMvpPlacementLaunch live(const pc::BorgBattlePackageFiles& body,const pc::BorgBattlePackageFiles& opponent,
                              const BorgBattlePlacementLaunch& launch,const char* art,bool controls){
    auto p=authored(body,launch);
    const auto source=body.visuals();
    std::string error;
    if(controls)for(bool bad_point:{true,false}){
        NativeBattleMvpBorg refused;
        auto bad=launch;
        (bad_point?bad.point_bone:bad.direction_bone)=31; // valid row, not an identity in this rig
        check(!refused.load_package(authored(body,bad),source.model,source.prefix,source.pose,source.motions,&error)&&
              error.find("unbound placement point or direction bone")!=std::string::npos,
              "admission refuses an unavailable bone in either role");
    }
    Files files;
    headless::Render back;RenderEngine render(back);
    NativeBattleMvpView view;
    BattleMvpConfig c;
    c.spawn={BattlePoint{0,0},BattlePoint{0,400}};
    c.packages={p,opponent.definition};
    const std::array visuals{source,opponent.visuals()};
    if(!render.initialize({},nullptr,&error)||!view.load_packages(files,art,render,std::span(c.packages).first(2),visuals,&error))
        check(false,error.c_str());
    struct Provider final:IBorgBattleOrigins {
        explicit Provider(const NativeBattleMvpView& v):view(v){}
        const NativeBattleMvpView& view;
        mutable BattleMvpPlacementLaunch sample;
        mutable unsigned issued=0,accepted=0;
        bool socket(unsigned,const BattleMvpActor&,u32,u8,u16,const BorgBattleSocket&,BattleMvpVec*)const override{return false;}
        bool placement_launch(const BattleMvpPlacementQuery& q,BattleMvpPlacementLaunch* out)const override{
            ++issued;
            if(!view.package_placement_launch(q,&sample))return false;
            ++accepted;*out=sample;return true;
        }
    } provider(view);
    NativeBattleMvp world,foreign;
    const auto press=BorgBattleInputs{BorgBattleInputs::b,BorgBattleInputs::b,0};
    const auto begin=[&]{
        return world.start(c,&view)&&view.update(world,&error)&&
            world.step({},false,&view,nullptr,nullptr,nullptr,{press,{}},&provider);
    };
    if(controls){
        for(bool wrong_round:{false,true}){
            check(begin(),"start fresh authored placement before the paid marker");
            if(wrong_round)
                check(foreign.start(c,&view)&&foreign.step({},false,&view)&&view.update(foreign,&error),
                      "a foreign view observation has the same tick and exact profile");
            const auto prior=provider.issued;
            check(world.step({},false,&view,nullptr,nullptr,nullptr,{},&provider)&&provider.issued==prior+1&&
                  !provider.accepted&&!world.shots_spawned()&&world.package_action(0).stocks[0].current==2&&
                  std::any_of(world.package_events().begin(),world.package_events().end(),[](const auto& e){
                      return e.kind==Event::PlacementPoseRefused;}),
                  "stale and same-tick foreign pose both refuse and return stock");
        }
    }
    check(begin()&&view.update(world,&error)&&world.step({},false,&view,nullptr,nullptr,nullptr,{},&provider),
          "current view participates in the actual paid action and carrier admission");
    const auto& shot=world.projectiles()[0];const auto published=world.placement_shape(shot.id);
    const auto& accepted=provider.sample;
    check(provider.accepted==1&&world.shots_spawned()==1&&published&&shot.previous==accepted.point&&
          near(shot.velocity,{5*accepted.direction[0],5*accepted.direction[1],5*accepted.direction[2]})&&
          world.package_action(0).stocks[0].current==1,"engine uses the whole accepted point and direction, not aim or a planar proxy");
    render.shutdown();
    return accepted;
}

void installed(const char* root,const char* art){
    const auto c=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles time,remote;
    std::string error;
    if(!pc::load_borg_battle_package(root,c,"gg4e08:0106","normal",&time,&error)||
       !pc::load_borg_battle_package(root,c,"gg4e08:0107","normal",&remote,&error))check(false,error.c_str());
    const BorgBattlePlacementLaunch right{8,1,{32.116f,25.874f,0},16384};
    const BorgBattlePlacementLaunch left{4,1,{-32.116f,25.874f,0},-16384};
    (void)live(time,remote,right,art,true);
    const auto a=live(remote,time,left,art,true);
    const auto b=live(remote,time,right,art,false);
    check(!near(a.point,b.point)&&near(a.direction,{-b.direction[0],-b.direction[1],-b.direction[2]}),
          "authored Remote probes use opposite signed directions with different point bones");
    std::puts("Bomber launch: three authored point/direction pairs, stale and foreign pose, and both missing-bone controls PASS");
}
}

int main(int argc,char** argv){
    math();
    if(argc==4&&std::string_view(argv[1])=="--installed"){installed(argv[2],argv[3]);return 0;}
    check(argc==1,"expected --installed BORGS_ROOT ART_ROOT");
}
