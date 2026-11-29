#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/character_pose.hpp"
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"Tau idle probe: %s\n",why);std::abort();}
}
void print(std::span<const f32> values){
    for(const auto v:values)std::printf(" %08X",f32_to_bits(v));
}
void inspect(const char* root){
    const auto catalog=pc::scan_borg_packages(root);
    pc::BorgBattlePackageFiles file;
    std::string error;
    if(!pc::load_borg_battle_package(root,catalog,"gg4e08:0807","normal",&file,&error))check(false,error.c_str());
    const auto& p=*file.definition;
    const auto assets=file.visuals();
    CharacterModelScene scene;
    CharacterMotionBank bank;
    CharacterMotionSelection selected;
    HsdBoneMotionClip clip;
    if(!scene.load_record_zero(assets.model,assets.prefix,assets.pose,&error)||
       !character_motion_bank_load(assets.motions,&bank,&error)||
       !character_motion_select(bank,p.locomotion[0].group,p.locomotion[0].choice,&selected,&error)||selected.fallback||
       !hsd_bone_motion_load(selected.archive,scene.rig().binding,&clip,&error,HsdBoneMotionLoadMode::InspectAuthoredLoop))
        check(false,error.c_str());
    const auto& bone=scene.rig().binding.bones[1];
    check(scene.rig().binding.bones.size()==20&&clip.bones.size()==20&&clip.end_frame<=300&&clip.end_frame>0,
          "qualified whole rig and idle extent");
    std::printf("tau-native-idle: %u %u %u %u %u %u %u",unsigned(p.locomotion[0].group),unsigned(p.locomotion[0].choice),
                unsigned(clip.end_frame),p.animated_translation_percent,clip.public_bone_count,
                unsigned(clip.bones[1].source_loop),unsigned(clip.bones[1].tracks.size()));
    print(bone.translation);std::putchar('\n');
    for(const auto& track:clip.bones[1].tracks)
        std::printf("tau-native-track: %u %u %u %08X %zu\n",unsigned(track.channel),unsigned(track.frac_value),
                    unsigned(track.frac_slope),f32_to_bits(track.startframe),track.data.size());
    for(unsigned frame=0;frame<=clip.end_frame;++frame){
        HsdBoneMotionSample motion;CharacterLocalPose local;
        if(!hsd_bone_motion_sample(clip,frame,&motion,&error)||
           !character_pose_scale_translations(motion,p.animated_translation_percent))check(false,error.c_str());
        std::array<CharacterPoseLane,4> lanes;
        for(auto& lane:lanes)lane.current=&motion;
        if(!character_pose_sample(scene.rig(),lanes,&local,&error))check(false,error.c_str());
        std::printf("tau-native-frame: %u %04X",frame,motion.bones[1].present);
        print(local.bones[1].translation);std::putchar('\n');
    }
}
}

int main(int argc,char** argv){
    if(argc==1)return 0; // Needs a separately supplied installed normal package.
    check(argc==2,"expected the installed packages directory");
    inspect(argv[1]);
}
