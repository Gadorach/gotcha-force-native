#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/battle_actor_first_world.hpp"
#include "platform/pc/borg_gameplay_load.hpp"
#include "tests/unit/battle_ground_pose_operands.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"terminal receiver pose: %s\n",why);std::abort();}
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"expected a bounded source word");
    u32 value=0;
    const auto r=std::from_chars(token.data(),token.data()+token.size(),value,16);
    check(r.ec==std::errc{}&&r.ptr==token.data()+token.size(),"invalid source word");
    return value;
}
f32 scalar(){return bits_to_f32(word());}
std::array<f32,3> vector(){return {scalar(),scalar(),scalar()};}
void print_matrix(const char* tag,unsigned visit,unsigned seat,unsigned arm,unsigned bone,const Mat4& matrix){
    std::printf("%s: %u %u %u %u",tag,visit,seat,arm,bone);
    for(unsigned i=0;i<12;++i)std::printf(" %08X",std::bit_cast<u32>(matrix.m[i]));
    std::putchar('\n');
}
struct Installed {
    CharacterModelScene scene;
    HsdBoneMotionClip idle;
    unsigned translation_percent=100;
    void load(const pc::BorgBattlePackageFiles& package){
        const auto assets=package.visuals();
        const auto& p=*package.definition;
        const auto material=p.body_immutable_highlight?HsdStaticMaterialPolicy::ImmutableHighlight:HsdStaticMaterialPolicy::Legacy;
        std::string error;
        CharacterMotionBank bank;
        CharacterMotionSelection selected;
        if(!scene.load_record_zero(assets.model,assets.prefix,assets.pose,&error,material)||
           !character_motion_bank_load(assets.motions,&bank,&error)||
           !character_motion_select(bank,p.locomotion[0].group,p.locomotion[0].choice,&selected,&error)||selected.fallback||
           !hsd_bone_motion_load(selected.archive,scene.rig().binding,&idle,&error,
                p.idle_authored_loop?HsdBoneMotionLoadMode::NativeLocomotionLoop:HsdBoneMotionLoadMode::Strict))
            check(false,error.c_str());
        check(scene.rig().binding.bones.size()==20,"qualified rig extent");
        translation_percent=p.animated_translation_percent;
    }
    CharacterLocalPose sample(unsigned frame)const{
        check(frame<=idle.end_frame&&idle.end_frame<=600,"resolved sample outside installed idle");
        HsdBoneMotionSample motion;CharacterLocalPose local;std::string error;
        if(!hsd_bone_motion_sample(idle,frame,&motion,&error)||
           !character_pose_scale_translations(motion,translation_percent))check(false,error.c_str());
        std::array<CharacterPoseLane,4> lanes;
        for(auto& lane:lanes)lane.current=&motion;
        if(!character_pose_sample(scene.rig(),lanes,&local,&error))check(false,error.c_str());
        return local;
    }
};
void compare(const char* directory){
    const auto catalog=pc::scan_borg_packages(directory);
    constexpr std::array ids{"gg4e08:000a","gg4e08:0107","gg4e08:0807"};
    std::array<Installed,3> installed;
    std::string error;
    for(unsigned i=0;i<ids.size();++i){
        pc::BorgBattlePackageFiles file;
        if(!pc::load_borg_battle_package(directory,catalog,ids[i],"normal",&file,&error))check(false,error.c_str());
        installed[i].load(file);
    }
    for(unsigned visit:{2u,3u,8u,19u})for(unsigned seat=0;seat<ids.size();++seat){
        const auto& body=installed[seat];
        const auto& rig=body.scene.rig();
        unsigned frame=999,previous=999;
        check(bool(std::cin>>frame>>previous)&&frame<=600&&previous<=600,"bounded active or retained installed idle samples");
        BattleActorWorldInput actor;
        actor.declared=actor.retained1dbc_declared=true;
        actor.position20=vector();actor.scale58=vector();
        for(auto& angle:actor.angles70){
            const auto value=word();check(value<=0xffff,"signed binary angle domain");
            angle=std::bit_cast<s16>(u16(value));
        }
        actor.offset6d0=scalar();
        const auto applied_y=scalar();
        auto chosen=body.sample(frame);
        const auto prior_sample=body.sample(previous);
        auto source=chosen;
        CharacterPoseFrame modifiers;
        check(character_pose_initial_frame(rig,{},&modifiers,&error),"initial pose frame");
        for(unsigned bone=1;bone<20;++bone){
            auto& c=source.bones[bone];
            for(auto& v:c.quaternion)v=scalar();
            const auto t=vector();std::copy(t.begin(),t.end(),c.translation);
            modifiers.scales[bone]=vector();
        }
        const auto local_error=[&](const CharacterLocalPose& sample,unsigned index){
            f32 max_q=0,max_t=0;
            unsigned t_bone=0,t_axis=0;
            for(unsigned bone=1;bone<20;++bone){
                const auto& c=source.bones[bone];const auto& n=sample.bones[bone];
                f32 same=0,opposite=0;
                for(unsigned k=0;k<4;++k){
                    same=std::max(same,std::abs(c.quaternion[k]-n.quaternion[k]));
                    opposite=std::max(opposite,std::abs(c.quaternion[k]+n.quaternion[k]));
                }
                max_q=std::max(max_q,std::min(same,opposite));
                for(unsigned k=0;k<3;++k)if(const auto delta=std::abs(c.translation[k]-n.translation[k]);delta>max_t){
                    max_t=delta;t_bone=bone;t_axis=k;
                }
            }
            std::printf("terminal-native-local: %u %u %u %08X %08X %u %u\n",visit,seat,index,
                        std::bit_cast<u32>(max_q),std::bit_cast<u32>(max_t),t_bone,t_axis);
        };
        local_error(chosen,frame);local_error(prior_sample,previous);
        const f32 correction=f32(applied_y-source.bones[1].translation[1]);
        for(unsigned arm=0;arm<3;++arm){
            // Keep the correction supplied by the corresponding original
            // pose separate from the installed clip and from actor motion.
            actor.retained1dbc[1]=arm?correction:0;
            BattleActorFirstWorld world;
            if(!battle_actor_first_world(battle_ground_pose_operands::world_profile(),rig,
                                         arm==2?source:chosen,modifiers,actor,&world,&error))check(false,error.c_str());
            if(!arm)print_matrix("terminal-native-root",visit,seat,0,128,world.collider1aa4);
            for(unsigned bone=0;bone<20;++bone)
                print_matrix("terminal-native-matrix",visit,seat,arm,bone,world.world.matrices[bone]);
        }
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"unexpected trailing source rows");
}
} // namespace

int main(int argc,char** argv){
    if(argc==1)return 0; // This comparison needs separately supplied normal packages.
    check(argc==2,"expected the installed packages directory");
    compare(argv[1]);
}
