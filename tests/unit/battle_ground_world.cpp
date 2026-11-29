#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/battle_ground_contacts.hpp"
#include "engine/gameplay/character_model_scene.hpp"
#include "tests/unit/character_model_fixture.hpp"
#include "tests/unit/stage_ground_fixture.hpp"
namespace {
unsigned checks=0;void check(bool ok,const char* why){++checks;if(!ok){std::fprintf(stderr,"battle ground world: %s\n",why);std::abort();}}
gf::ByteView view(const std::vector<gf::u8>& b){return {b.data(),b.size()};}
gf::BattleGroundWorldProfile profile(){return {{0,0x3f800000,0x38c90fdb,0x41a00000,0x3f4ccccd,0x40000000,0x3e000000,0x40400000,0x3e800000,0x3f7fbe77,0x3f800000,0xbf800000},true};}
gf::StartupActorSetupProfile setup(){using namespace gf;StartupActorSetupProfile p;p.loaded=true;p.model_id=0x615;p.one=p.size_divisor=1;p.actor_data[0xa1]=31;for(auto& r:p.ranks)r={1,1,1};store_be16(p.actor_data.data()+4,100);for(unsigned at:{0x44u,0x48u,0x4cu,0x50u,0x54u})store_be_f32(p.class_config.data()+at,2);const u8 feet[]{1,0xfe,3,1,2,3,0,0};std::copy_n(feet,8,p.class_config.begin()+0x22);p.class_config[0x2a]=0xff;return p;}
gf::ChallengeStageInputs stage(float y=0){using namespace gf;auto floor=stage_ground_fixture::bytes({stage_ground_fixture::triangle(y)}),second=stage_ground_fixture::bytes({}),third=second;std::vector<u8> model(32);store_be32(model.data(),32);ChallengeStageInputRow row;row.model_bytes=32;row.ground=stage_ground_fixture::parameters();ChallengeStageInputs s;std::string error;const std::array<ByteView,4> slots{{view(model),view(floor),view(second),view(third)}};if(!s.load_declared(row,slots,&error))std::abort();return s;}
void observed_remote_spring(){
    using namespace gf;
    struct Observation {
        u32 first_y,prior,foot16,foot19;
        std::array<u32,5> adjusted,velocity;
    };
    // Both feet, only 19, only 16, neither, both with prior velocity cleared.
    constexpr Observation visits[]{
        {0x42C8A080,0xBC37DE14,0x417DDB70,0x417D3A14,
         {0x42C89B6A,0x42C8A075,0x42C89B6A,0x42C89C31,0x42C89FB9},
         {0xBC22C78F,0xB8B5C780,0xBC22C78F,0xBC09E68F,0xBAC70800}},
        {0x42C9CA00,0xBC334A30,0x417E1290,0x417D9CC0,
         {0x42C9C34C,0x42C9C6FB,0x42C9C34C,0x42C9C5CC,0x42C9C780},
         {0xBC5678A4,0xBBC15148,0xBC5678A4,0xBC0677A4,0xBBA00200}},
    };
    const auto p=profile();
    const auto clearance=bits_to_f32(0x417DC28F);
    for(const auto& visit:visits)for(unsigned arm=0;arm<5;++arm){
        BattleGroundSpringContacts feet;
        if(arm!=1&&arm!=3)feet.accept(f32(clearance-bits_to_f32(visit.foot16)));
        if(arm!=2&&arm!=3)feet.accept(f32(clearance-bits_to_f32(visit.foot19)));
        BattleGroundSpringStep step;
        check(battle_ground_spring_step(feet,arm==4?0:bits_to_f32(visit.prior),bits_to_f32(visit.first_y),
                                        1,40,p.value(6),p.value(7),p.value(8),&step)&&
              std::bit_cast<u32>(step.adjusted_y)==visit.adjusted[arm]&&
              std::bit_cast<u32>(step.velocity)==visit.velocity[arm],"joined mode-zero scalar spring words");
    }
    BattleGroundSpringStep step{1,2,3};
    check(!battle_ground_spring_step({},0,0,0,40,.125f,3,.25f,&step)&&step.adjusted_y==3,
          "invalid spring operands cannot publish a different adjustment");
}
gf::u32 damp_word(){
    std::string text;
    gf::u32 word=0;
    check(bool(std::cin>>std::setw(9)>>text)&&text.size()==8,"bounded source spring word");
    const auto result=std::from_chars(text.data(),text.data()+text.size(),word,16);
    check(result.ec==std::errc{}&&result.ptr==text.data()+text.size(),"source spring hex word");
    return word;
}
void source_damped(){
    using namespace gf;
    for(unsigned i=0;i<148;++i){
        const auto prior=bits_to_f32(damp_word()),current=bits_to_f32(damp_word());
        const auto velocity=damp_word(),adjusted=damp_word();
        BattleGroundSpringStep step;
        check(battle_ground_spring_damped(prior,current,bits_to_f32(0x3F4CCCCDu),&step)&&
              f32_to_bits(step.velocity)==velocity&&f32_to_bits(step.adjusted_y)==adjusted,
              "native spring uses the source velocity and current sample independently");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of source spring rows");
    std::puts("Reacting spring: 148 exact source samples PASS");
}
void collider_root(){
    using namespace gf;
    // Tilt the local Y axis away from world Y, then translate the actor.
    const std::array<f32,3> origin{10,20,30},point{0,7,0};
    const auto actor=mat4_multiply(mat4_translation(origin.data()),mat4_rotation_z(1.57079632679f));
    Mat4 shifted{};
    check(character_pose_collider_root(actor,-16,&shifted),"signed collider-frame world shift");
    std::array<f32,3> a{},b{};
    mat4_transform_point(actor,point.data(),a.data());
    mat4_transform_point(shifted,point.data(),b.data());
    check(a[0]==b[0]&&a[2]==b[2]&&a[1]-b[1]==16&&actor.at(1,3)==20,
          "rotate local receiver point normally; offset only world Y without editing the actor basis");
    check(!character_pose_collider_root(actor,std::numeric_limits<f32>::quiet_NaN(),&shifted)&&shifted.at(1,3)==4,
          "invalid root shift leaves no new matrix");
}
}
int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source-damped"){source_damped();return 0;}
    check(argc==1,"expected no arguments or the qualified source spring comparison");
    gf::BattleGroundSpringStep refused{2,3,4};
    check(!gf::battle_ground_spring_damped(1,2,1.1f,&refused)&&refused.lift==2&&
          refused.velocity==3&&refused.adjusted_y==4,"invalid reaction factor cannot publish or clear previous values");
    observed_remote_spring();
    collider_root();
    using namespace gf;const auto p=profile();auto bytes=character_model_fixture::archive(),prefix=character_model_fixture::prefix(),pose=character_model_fixture::profile();CharacterModelScene model;std::string error;check(model.load(view(bytes),view(prefix),view(pose),&error),"owned same body rig");const auto& rig=model.rig();HsdBoneMotionSample rest;rest.bones.resize(rig.binding.bones.size());for(unsigned i=0;i<rest.bones.size();++i)rest.bones[i].joint_offset=rig.binding.bones[i].joint_offset;std::array<CharacterPoseLane,4> lanes;for(auto& l:lanes)l.current=&rest;CharacterLocalPose local;CharacterPoseFrame mods;check(character_pose_sample(rig,lanes,&local,&error)&&character_pose_initial_frame(rig,{},&mods,&error),"old local/world helpers");
    BattleActorWorldInput actor;actor.declared=actor.retained1dbc_declared=true;actor.position20={-200,0,-200};actor.retained1dbc={2,3,4};actor.offset6d0=15;BattleActorFirstWorld first;check(battle_actor_first_world(p,rig,local,mods,actor,&first,&error)&&first.field1d54==std::array<f32,3>{3,3,4}&&first.world.matrices[1].at(0,3)==-197&&first.world.matrices[1].at(1,3)==3,"46754 ADD plus localT once, not subtract/double add");check(first.actor114.at(1,3)==0&&first.collider1aa4.at(1,3)==15&&first.world.matrices[0].at(1,3)==0&&first.grounded_second_pass_pending&&first.look_tail_pending&&!model.ready(),"1AA4 adds6D0 but bone0 does not; first pass not published actor world");
    actor.angles70[1]=32767;actor.spin6b8=1;check(battle_actor_first_world(p,rig,local,mods,actor,&first,&error)&&first.effective_yaw72==-31745,"spin yaw signed16 wrap");actor.field4a1=1;check(battle_actor_first_world(p,rig,local,mods,actor,&first,&error)&&first.effective_yaw72==32767,"4A1 skips spin addition");actor.mode4a0=2;check(!battle_actor_first_world(p,rig,local,mods,actor,&first,&error)&&!first.evaluated,"retained world mode cannot fabricate a new frame");actor.mode4a0=0;actor.flags48a=2;check(!battle_actor_first_world(p,rig,local,mods,actor,&first,&error),"retained48A XZ branch remains unsupported");actor.flags48a=0;auto free_anchor=mods;free_anchor.actor_base.at(0,3)=3;check(!battle_actor_first_world(p,rig,local,free_anchor,actor,&first,&error),"caller cannot substitute free matrix anchor");
    actor.angles70={};actor.spin6b8=0;actor.field4a1=0;actor.retained1dbc={};actor.offset6d0=0;check(battle_actor_first_world(p,rig,local,mods,actor,&first,&error),"fresh ordinary first pass");auto fields=setup();auto ground=stage();BattleGroundContactInput in;in.declared=true;in.scalar_b4=1;in.ground={true,0,0,0,0,0};BattleGroundContactPlan result;check(battle_ground_contact_plan(p,fields,rig,first,in,ground,&result,&error)&&result.contacts.size()==1&&result.constraints.size()==1&&result.ground_calls==1&&result.contacts[0].point==std::array<f32,3>{-199,2,-200}&&result.velocity1d60==.5f&&result.adjust1d54[1]==.5f&&result.ik_solver_pending&&result.second_world_pass_pending,"source ground contact and3-to1 spring; no finished IK world");
    auto two=fields;std::copy_n(two.class_config.data()+0x22,8,two.class_config.data()+0x2a);two.class_config[0x2a]=0;two.class_config[0x32]=255;auto unequal=first;unequal.world.matrices[1].at(1,3)=-1;
    check(battle_ground_contact_plan(p,two,rig,unequal,in,ground,&result,&error)&&result.contacts.size()==2&&result.chosen_lift==2&&result.velocity1d60==.5f,"unequal feet retain MINIMUM accepted lift (4702C/47030)");
    unequal.world.matrices[1].at(1,3)=4;check(battle_ground_contact_plan(p,fields,rig,unequal,in,{},&result,&error)&&result.ground_calls==0&&result.contacts.empty(),"above-threshold foot does not read a stage");unequal.world.matrices[1].at(1,3)=2;check(battle_ground_contact_plan(p,fields,rig,unequal,in,ground,&result,&error)&&result.contacts.size()==1&&result.chosen_lift==0,"threshold equality remains eligible");
    in.control1d99=0x10;check(battle_ground_contact_plan(p,fields,rig,first,in,ground,&result,&error)&&result.contacts.size()==1&&result.constraints.empty(),"constraint bit independent from foot-disable bit");in.control1d99=0x40;in.prior_velocity1d60=4;in.ground.fields_declared=false;check(battle_ground_contact_plan(p,fields,rig,first,in,{},&result,&error)&&result.contacts.empty()&&!result.ground_calls&&result.velocity1d60==3,"masked foot needs no stage/ground state; spring still advances");
    auto four=fields;for(unsigned i=1;i<4;++i)std::copy_n(four.class_config.data()+0x22,8,four.class_config.data()+0x22+8*i);in.control1d99=0x80;in.prior_velocity1d60=0;in.ground={true,0,0,0,0,0};check(battle_ground_contact_plan(p,four,rig,first,in,ground,&result,&error)&&result.examined==4&&result.contacts.size()==1,"signed1D99 sign-extension disables slots2/3, not unsigned mask");
    in.control1d99=0;in.control1d98=1;in.prior_velocity1d60=5;in.ground.fields_declared=false;check(battle_ground_contact_plan(p,fields,rig,first,in,{},&result,&error)&&result.damped_only&&result.velocity1d60==4&&result.adjust1d54[1]==0,"mode1 velocity damping only");in.control1d98=3;check(battle_ground_contact_plan(p,fields,rig,first,in,{},&result,&error)&&result.adjust1d54[1]==4,"mode3 also adds damped velocity to adjustment");in.flags5e0=0x20000000;check(battle_ground_contact_plan(p,fields,rig,first,in,{},&result,&error)&&result.adjust1d54[1]==0,"behavior override chooses mode1, not mode3");in.flags5e0=0;in.control1d98=2;check(!battle_ground_contact_plan(p,fields,rig,first,in,ground,&result,&error)&&result.contacts.empty(),"mode2 requires separate source handler");
    in.control1d98=0;in.prior_velocity1d60=0;in.ground={true,1,0,0,0,0};check(!battle_ground_contact_plan(p,fields,rig,first,in,ground,&result,&error),"reached moving-platform branch not replaced with static ground");in.ground={true,0,1,1,0,0};check(!battle_ground_contact_plan(p,fields,rig,first,in,ground,&result,&error),"ground actor fields must match the first frame");in.ground={true,0,0,0,0,0};auto low=stage(-1000);check(battle_ground_contact_plan(p,fields,rig,first,in,low,&result,&error)&&result.ground_calls==1&&result.contacts.empty(),"too-low ground contact rejected without forced foot placement");auto wrong=first;wrong.world.joint_offsets[1]^=4;check(!battle_ground_contact_plan(p,fields,rig,wrong,in,ground,&result,&error),"foreign bone identity refuses");
    std::array<u8,64> profile_bytes{};store_be32(profile_bytes.data(),0x47464257);store_be32(profile_bytes.data()+4,1);store_be32(profile_bytes.data()+8,64);for(unsigned i=0;i<12;++i)store_be32(profile_bytes.data()+16+4*i,p.words[i]);BattleGroundWorldProfile parsed;check(battle_ground_world_profile_load({profile_bytes.data(),profile_bytes.size()},&parsed,&error),"owned profile source operands");for(unsigned i=0;i<16;++i){auto b=profile_bytes;b[4*i]^=1;check(!battle_ground_world_profile_load({b.data(),b.size()},&parsed,&error)&&!parsed.loaded,"source/header/reserved identity");}
    std::printf("battle first world/ground contacts: %u owned checks PASS\n",checks);
}
