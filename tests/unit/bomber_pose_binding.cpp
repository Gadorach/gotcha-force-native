#include <cstdio>
#include <cstdlib>
#include "platform/pc/borg_gameplay_load.hpp"

namespace {
using namespace gf;

void check(bool pass,const char* reason){
    if(!pass){std::fprintf(stderr,"Bomber pose binding: %s\n",reason);std::abort();}
}

constexpr std::array<std::string_view,2> ids{"gg4e08:0106","gg4e08:0107"};
constexpr std::array<unsigned,3> focal{1,4,8};

void installed(const char* root){
    const auto catalog=pc::scan_borg_packages(root);
    std::array<pc::BorgBattlePackageFiles,2> packages;
    std::string error;
    for(unsigned i=0;i<ids.size();++i){
        const auto* entry=catalog.find(ids[i]);
        check(entry&&entry->manifest.model=="visual/body.hsd","exact converted model role required");
        if(!pc::load_borg_battle_package(root,catalog,ids[i],"normal",&packages[i],&error))
            check(false,error.c_str());
        const auto& p=*packages[i].definition;
        check(p.rig_prefix=="visual/body.prefix"&&p.pose_profile=="visual/body.pose"&&p.part_slots.size()==2&&
              p.body_mounts.empty()&&p.body_immutable_highlight==(i==1),
              "exact normal converted body and pose roles required");
    }
    for(unsigned i=0;i<ids.size();++i){
        const auto& package=packages[i];
        const auto art=package.visuals();
        const auto& definition=*package.definition;
        const auto material=definition.body_immutable_highlight?HsdStaticMaterialPolicy::ImmutableHighlight:
                                                                 HsdStaticMaterialPolicy::Legacy;
        CharacterModelScene scene;
        const bool loaded=definition.record_zero_body?scene.load_record_zero(art.model,art.prefix,art.pose,&error,material):
                                                       scene.load(art.model,art.prefix,art.pose,&error,material);
        if(!loaded)check(false,error.c_str());
        const auto& rig=scene.rig();
        CharacterPoseRig refused;
        check(!character_pose_rig_load(packages[1-i].visuals().pose,rig.binding,&refused,&error)&&!refused.loaded,
              "the other model's pose profile cannot bind by a matching slot count alone");
        auto wrong_order=package.body[1];
        const auto order=art.prefix.be32(8);
        check(art.prefix.contains(order,rig.binding.preorder_slots.size())&&rig.binding.preorder_slots.size()==20,
              "normal ordered joint extent");
        std::swap(wrong_order[order+4],wrong_order[order+8]);
        HsdModelBones bad;
        check(!hsd_bones_load({reinterpret_cast<const u8*>(wrong_order.data()),wrong_order.size()},art.model,&bad,&error),
              "swapped render traversal cannot stand in for the exact logical slots");

        CharacterLocalPose local;
        CharacterPoseFrame frame;
        CharacterWorldPose world;
        if(!character_pose_initial_local(rig,&local,&error)||
           !character_pose_initial_frame(rig,Mat4{},&frame,&error)||
           !character_pose_direct_world(rig,local,frame,&world,&error)||
           !scene.set_world_pose(world,{},&error))check(false,error.c_str());
        // The authored native socket can address these slots; the
        // sample below does not compare its pose to the original visit.
        NativeBattleMvpBorg native;
        BattleMvpActor pose;
        pose.model=0;
        if(!native.load_package(package.definition,art.model,art.prefix,art.pose,art.motions,&error)||
           !native.update(pose,0,&error))check(false,error.c_str());
        const auto name=unsigned(i?0x0107:0x0106);
        std::printf("package-pose-map: %04X %08X %zu\n",name,rig.binding.root_offset,rig.binding.bones.size());
        for(const unsigned slot:focal){
            const auto& b=rig.binding.bones.at(slot);
            const auto& order_slots=rig.binding.preorder_slots;
            const auto ordinal=std::find(order_slots.begin(),order_slots.end(),slot)-order_slots.begin();
            BattleMvpVec point{};
            check(world.joint_offsets.at(slot)==b.joint_offset&&
                  native.bone_point(slot,{0,0,0},&point)&&!native.bone_point(20,{0,0,0},&point),
                  "both native world and package pose access use the validated slot extent");
            std::printf("package-pose-joint: %04X %u %u %08X %u %u %u\n",name,slot,unsigned(ordinal),
                        b.joint_offset,unsigned(b.child),unsigned(b.next),unsigned(b.parent));
        }
    }
}
}

int main(int argc,char** argv){
    if(argc==3&&std::string_view(argv[1])=="--installed"){installed(argv[2]);return 0;}
    check(argc==1,"expected --installed BORGS_ROOT");
}
