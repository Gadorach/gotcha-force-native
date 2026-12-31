#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/battle_actor_first_world.hpp"
#include "engine/gameplay/borg_beam_emission.hpp"
#include "engine/gameplay/borgs/normal_pop_honey_voice.hpp"
#include "platform/pc/borg_gameplay_load.hpp"
#include "tests/unit/battle_ground_pose_operands.hpp"

namespace {
using namespace gf;
using Point=std::array<f32,3>;
constexpr BorgBeamSocket cannon{2,2,{0,0,585.5f},60,15,2222.080078125f,16351.759765625f};
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"beam emission: %s\n",why);std::abort();}
}
bool close(f32 a,f32 b){return std::abs(a-b)<.003f;}
void contact_replay(){
    // Same declared actor matrix and gates as the original type-71 fixture.
    CharacterWorldPose pose;
    pose.matrices.resize(3);
    const Point origin{100,200,300};
    pose.matrices[2]=mat4_translation(origin.data());
    for(u8 gate:{1,2}){
        BorgBeamEmission beam;
        BorgBeamEndpoints out;
        auto bad=cannon;bad.length=0;
        check(!beam.begin(bad)&&beam.begin(cannon)&&!beam.begin(cannon),"bounded carrier");
        check(beam.visit(0,1,pose,&out)&&!out.request&&out.scale==1.f/60,"warmup");
        check(beam.visit(1,1,pose,&out)&&!out.request&&out.scale==0,"transition resets scale");
        check(!beam.visit(3,1,pose,&out)&&!beam.visit(1,1,{},&out)&&!out.request,"invalid visit rolls back");
        check(beam.visit(1,1,pose,&out)&&out.request&&!out.closing&&out.group==2&&
              close(2000*out.shape_scale,133.33334f)&&close(out.near_point[2],1033.63867f)&&
              out.near_point[0]==100&&out.near_point[1]==200,"first near point and radius");
        const auto first_far=out.far_point;
        check(beam.visit(gate,1,pose,&out)&&out.request&&out.closing==(gate==2)&&
              close(out.far_point[2],3362.01221f)&&first_far!=out.far_point,
              "segment consumes the refreshed far point on both open and closing visits");
        if(gate==2)check(!beam.visit(1,1,pose,&out),"no requests after closing handoff");
    }
}
void installed(const char* root){
    const auto catalog=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles files;
    std::string error;
    if(!pc::load_borg_battle_package(root,catalog,"gg4e08:0c04","normal",&files,&error))check(false,error.c_str());
    const auto assets=files.visuals();
    CharacterModelScene scene;
    CharacterMotionBank bank;
    CharacterMotionSelection selected;
    HsdBoneMotionClip clip;
    HsdBoneMotionSample sample;
    CharacterLocalPose local;
    CharacterPoseFrame mods;
    if(!scene.load_record_zero(assets.model,assets.prefix,assets.pose,&error)||
       !character_motion_bank_load(assets.motions,&bank,&error)||
       !character_motion_select(bank,4,0,&selected,&error)||selected.fallback||
       !hsd_bone_motion_load(selected.archive,scene.rig().binding,&clip,&error)||
       !hsd_bone_motion_sample(clip,0,&sample,&error)||
       !character_pose_scale_translations(sample,files.definition->animated_translation_percent))check(false,error.c_str());
    std::array<CharacterPoseLane,4> lanes;
    for(auto& lane:lanes)lane.current=&sample;
    if(!character_pose_sample(scene.rig(),lanes,&local,&error)||
       !character_pose_initial_frame(scene.rig(),Mat4{},&mods,&error))check(false,error.c_str());

    // Hold one real local pose constant to isolate the recipient's root.
    // The timer, gate sequence and first-pass scheduling are fixture inputs.
    BattleActorWorldInput actor;
    actor.declared=actor.retained1dbc_declared=true;
    auto pose=[&](s16 timer){
        actor.spin6b8=timer;
        BattleActorFirstWorld world;
        if(!battle_actor_first_world(battle_ground_pose_operands::world_profile(),scene.rig(),local,mods,
                                     actor,&world,&error))check(false,error.c_str());
        check(actor.angles70[1]==0,"logical spin preserved stored heading");
        return world.world;
    };
    BorgBeamEmission beam;
    BorgBeamEndpoints out;
    const auto straight=pose(0);
    check(beam.begin(cannon)&&beam.visit(1,1,straight,&out),"open");
    for(unsigned i=1;i<=15;++i)
        check(beam.visit(1,1,straight,&out)&&out.scale==f32(i)/15,"growth");
    const auto full=out;
    check(beam.visit(1,1,straight,&out)&&full.far_point==out.far_point&&full.near_point==out.near_point,
          "fixed socket holds both endpoints");
    check(std::hypot(full.far_point[0],full.far_point[2])>1000,"nontrivial horizontal ray");
    PopHoneyStatusSnapshot status{0,65,true};
    for(int i=64;i>=0;--i){
        check(pop_honey_status_bookkeeping(status,0,0,&status)&&status.timer6b8==i,"status clock");
        check(beam.visit(i?1:2,1,pose(status.timer6b8),&out)&&out.request&&out.scale==1,"current socket");
        if(i%16==0){
            auto rotated=[&](Point p){
                for(int j=0;j<i/16;++j)p={p[2],p[1],-p[0]};
                return p;
            };
            const auto near=rotated(full.near_point),far=rotated(full.far_point);
            for(unsigned k=0;k<3;++k)
                check(close(near[k],out.near_point[k])&&close(far[k],out.far_point[k]),"pose rotation carries ray");
        }
    }
    check(out.closing&&out.far_point==full.far_point,"expiration restores original pose on final request");
    std::puts("Ultimate Cannon 4:0, joint 2: steady pose, recipient spin and expiry PASS");
}
}
int main(int argc,char** argv){
    contact_replay();
    if(argc==3&&std::string_view(argv[1])=="--installed")installed(argv[2]);
    else if(argc!=1)return 2;
    std::puts("Beam emission: open and closing type-71 replay geometry PASS");
}
