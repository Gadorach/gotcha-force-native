#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include "tests/unit/battle_look_tail_fixture.hpp"
namespace {unsigned checks=0;void check(bool ok,const char* why){++checks;if(!ok){std::fprintf(stderr,"battle look tail: %s\n",why);std::abort();}}bool equal(const gf::CharacterWorldPose& a,const gf::CharacterWorldPose& b){if(a.joint_offsets!=b.joint_offsets||a.matrices.size()!=b.matrices.size())return false;for(unsigned i=0;i<a.matrices.size();++i)for(unsigned k=0;k<16;++k)if(gf::f32_to_bits(a.matrices[i].m[k])!=gf::f32_to_bits(b.matrices[i].m[k]))return false;return true;}}
namespace {
gf::u32 word(){
    std::string text;
    gf::u32 value=0;
    check(bool(std::cin>>std::setw(9)>>text)&&text.size()==8,"bounded source look word");
    const auto result=std::from_chars(text.data(),text.data()+text.size(),value,16);
    check(result.ec==std::errc{}&&result.ptr==text.data()+text.size(),"source look hex word");
    return value;
}
gf::s16 signed_word(){
    const auto value=word();
    check(value<=0xffffu,"source angle range");
    return std::bit_cast<gf::s16>(gf::u16(value));
}
gf::u8 byte(){
    const auto value=word();
    check(value<=255,"source byte range");
    return gf::u8(value);
}
std::array<gf::f32,3> point(){return {gf::bits_to_f32(word()),gf::bits_to_f32(word()),gf::bits_to_f32(word())};}
void source_look(unsigned count){
    using namespace gf;using namespace battle_look_tail_fixture;
    const auto r=rig();
    for(unsigned j=0;j<count;++j){
        auto i=input();
        i.phase18=byte();i.control1d98=byte();i.field741=byte();i.behavior5e0=word();
        i.target_present=byte()!=0;i.yaw72=signed_word();i.prior12={signed_word(),signed_word()};
        i.position20=point();i.destination50c=point();
        auto fields=setup();
        for(unsigned k=0;k<8;++k)store_be16(fields.actor_data.data()+0x15c+2*k,u16(signed_word()));
        auto w=world(r);
        for(unsigned bone:{3u,12u})for(unsigned k=0;k<12;++k)w.matrices[bone].m[k]=bits_to_f32(word());
        const auto before=w;
        BattleLookTailPlan next;std::string error;
        if(!battle_actor_look_tail_plan(profile(),fields,r,w,i,&next,&error))check(false,error.c_str());
        check(equal(w,before),"late look plan must never mutate the supplied world");
        std::printf("native-look-inlet: %u %u %u %u %04X %04X",j,unsigned(next.branch),unsigned(next.reset),
                    unsigned(next.aim_called),unsigned(u16(next.target_heading)),unsigned(u16(next.heading_delta)));
        for(const auto& pair:{next.next12_known?next.next12:i.prior12,next.forward_angles,next.destination_angles})
            for(const auto a:pair)std::printf(" %04X",unsigned(u16(a)));
        for(const auto& v:{next.local_forward,next.local_destination})
            for(const auto value:v)std::printf(" %08X",f32_to_bits(value));
        std::putchar('\n');
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of source look comparisons");
}
}
int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source-look"){source_look(63);return 0;}
    if(argc==3&&std::string_view(argv[1])=="--look-inputs"){
        const std::string_view text=argv[2];
        unsigned count=0;
        const auto r=std::from_chars(text.data(),text.data()+text.size(),count);
        check(r.ec==std::errc{}&&r.ptr==text.data()+text.size()&&count&&count<=128,"bounded look cut count");
        source_look(count);return 0;
    }
    check(argc==1,"expected no arguments or a qualified source look comparison");
    using namespace gf;using namespace battle_look_tail_fixture;const auto p=profile();auto r=rig();auto fields=setup();auto w=world(r);auto i=input();BattleLookTailPlan result;std::string error;
    check(battle_actor_look_tail_plan(p,fields,r,w,i,&result,&error)&&result.branch==BattleLookTailBranch::Aimed&&result.aim_called&&result.frame_used&&result.next12==std::array<s16,2>{0,819},"row0 bone12/reference3 mode2 aim math");
    check(result.writes==std::vector<BattleLookTailWrite>{{0x191c,0},{0x191e,819}},"writes target bone12 extra angles, not1D64 bone1 look");
    i.destination50c={0,10,10};check(battle_actor_look_tail_plan(p,fields,r,w,i,&result,&error)&&result.next12==std::array<s16,2>{-409,0},"negative pitch chooses negative source row/limit");i.destination50c={0,-10,10};check(battle_actor_look_tail_plan(p,fields,r,w,i,&result,&error)&&result.next12==std::array<s16,2>{204,0},"positive pitch chooses other source row/limit");
    i=input();i.prior12={-1001,1001};i.target_present=false;i.position20_declared=i.destination50c_declared=false;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.branch==BattleLookTailBranch::AimWithoutTarget&&!result.frame_used&&result.next12==std::array<s16,2>{-960,960},"no target uses.96 decay without frame/data/positions");
    i.clear_prior=true;
    check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.reset&&
          i.prior12==std::array<s16,2>{-1001,1001}&&result.next12==std::array<s16,2>{},
          "authored tail reset changes the next pair, not the supplied pose angles");
    i=input();i.prior12={1001,-1001};i.yaw72=-20480;i.destination50c={0,std::numeric_limits<f32>::quiet_NaN(),10};check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.branch==BattleLookTailBranch::Damped&&result.heading_delta==20480&&result.next12==std::array<s16,2>{960,-960},"+5000hex endpoint excluded; unused targetY not read");i.yaw72=20480;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.heading_delta==-20480&&!result.aim_called,"negative threshold endpoint also excluded");
    i=input();i.behavior5e0=1;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&!result.aim_called&&!result.frame_used,"low behavior bits block aim, not heading evaluation");i.destination50c[0]=std::numeric_limits<f32>::quiet_NaN();check(!battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.writes.empty(),"invalid reached XZ refuses even when behavior later blocks aim");
    i=input();i.phase18=0;i.prior12_declared=false;check(battle_actor_look_tail_plan(p,fields,r,w,i,&result,&error)&&result.reset&&result.next12==std::array<s16,2>{0,819}&&result.writes==std::vector<BattleLookTailWrite>{{0x191e,0},{0x191c,0},{0x191c,0},{0x191e,819}},"reset BEFORE aim; no unknown prior-angle read");i.phase18=1;i.behavior5e0=0x1000000;check(battle_actor_look_tail_plan(p,fields,r,w,i,&result,&error)&&result.reset,"behavior high bit also resets before aim");
    i=input();i.prior12_declared=false;check(!battle_actor_look_tail_plan(p,fields,r,w,i,&result,&error),"retained prior angles required when no reset");i=input();i.scene_maskd2=i.owner_mask3e5=0x80;i.yaw72_declared=i.target_flag_declared=i.prior12_declared=false;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.branch==BattleLookTailBranch::SceneSuppressed&&result.writes.empty(),"scene mask bypass reads no actor-look inputs");
    i.scene_maskd2=0;i.field741=1;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.branch==BattleLookTailBranch::ActorSkipped,"741 skip before yaw/target/prior");i.field741=0;i.field660=255;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.writes.empty(),"signed nonzero660 skip");i.field660=0;i.control1d98=0x1f;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.writes.empty(),"control high nibble10 skips all lower values");
    i=input();auto bad=w;bad.joint_offsets[3]^=4;check(!battle_actor_look_tail_plan(p,fields,r,bad,i,&result,&error)&&result.writes.empty(),"reached reference frame identity guard");bad=w;bad.matrices[3].at(0,0)=0;check(!battle_actor_look_tail_plan(p,fields,r,bad,i,&result,&error)&&result.writes.empty(),"singular source inverse not replaced with identity");
    auto zero=fields;store_be16(zero.actor_data.data()+0x160,0);check(!battle_actor_look_tail_plan(p,zero,r,w,i,&result,&error),"selected zero aim denominator refuses");
    auto shear=w;shear.matrices[3].at(0,0)=2;shear.matrices[3].at(0,1)=1;shear.matrices[3].at(1,1)=3;shear.matrices[3].at(2,2)=4;shear.matrices[12].at(0,3)=1;shear.matrices[12].at(1,3)=2;shear.matrices[12].at(2,3)=3;i.destination50c={4,8,11};check(battle_actor_look_tail_plan(p,fields,r,shear,i,&result,&error)&&result.local_forward==std::array<f32,3>{0,0,.25f}&&std::abs(result.local_destination[0]-.5f)<1e-5f&&std::abs(result.local_destination[1]-2)<1e-5f&&std::abs(result.local_destination[2]-2)<1e-5f,"full inverse uses shear/nonuniform scale and bone12 translation, no column normalization");
    i=input();i.prior12={0,32760};check(battle_actor_look_tail_plan(p,fields,r,w,i,&result,&error)&&result.next12[1]<0,"post-correction signed16 addition wraps, not saturates");
    i=input();i.target_present=false;i.yaw72=-32768;check(battle_actor_look_tail_plan(p,{}, {}, {},i,&result,&error)&&result.heading_delta==0,"absent target returns original yaw even at signed boundary");
    //The joined entry derives shared actor yaw/position/behavior/control/prior
    //from this SAME world evaluation, then changes only NEXT extra angles.
    CharacterLocalPose local;for(const auto& b:r.binding.bones){CharacterBonePose l;l.joint_offset=b.joint_offset;std::copy_n(b.translation,3,l.translation);local.bones.push_back(l);}CharacterPoseFrame mods;check(character_pose_initial_frame(r,{},&mods,&error),"owned modifiers");mods.extra_angles[12]={0,0,1234};mods.bone1_look_angles={5,6,7};BattleActorWorldInput actor;actor.declared=actor.retained1dbc_declared=true;BattleGroundContactInput ground;ground.declared=true;ground.scalar_b4=1;BattleActorGroundedWorld before;check(battle_actor_grounded_world(ground_profile(),ik_profile(),fields,r,local,mods,actor,ground,{},&before,&error),"grounded prefix with no foot descriptors");
    i=input();i.yaw72=20480;i.position20={999,999,999};i.behavior5e0=3;i.control1d98=0x10;i.prior12={1,2};BattleActorWorldAfterLook joined;check(battle_actor_world_after_look(ground_profile(),ik_profile(),p,fields,r,local,mods,actor,ground,i,{},&joined,&error)&&joined.evaluated&&!joined.geometry.look_tail_pending&&joined.geometry.actor_frame_owner_pending&&equal(joined.geometry.world,before.world),"look writes do NOT rebuild or retrofit current world; same actor fields override unrelated copies");
    check(joined.next_modifiers.extra_angles[12][2]==1234&&joined.next_modifiers.bone1_look_angles==mods.bone1_look_angles&&joined.next_modifiers.extra_angles[12][1]!=mods.extra_angles[12][1],"only bone12 XY change for NEXT frame; Z and bone1 retained");
    BattleActorGroundedWorld following;check(battle_actor_grounded_world(ground_profile(),ik_profile(),fields,r,local,joined.next_modifiers,actor,ground,{},&following,&error)&&!equal(following.world,before.world),"next evaluation consumes new look angles");
    i=input();i.destination50c[0]=std::numeric_limits<f32>::quiet_NaN();check(!battle_actor_world_after_look(ground_profile(),ik_profile(),p,fields,r,local,mods,actor,ground,i,{},&joined,&error)&&!joined.evaluated&&joined.geometry.world.matrices.empty(),"late look failure clears the whole candidate output");actor.mode4a0=1;i=input();check(!battle_actor_world_after_look(ground_profile(),ik_profile(),p,fields,r,local,mods,actor,ground,i,{},&joined,&error),"paired4A0=1 branch remains refused, not fake copied");
    std::array<u8,32> raw{};store_be32(raw.data(),0x47464c54);store_be32(raw.data()+4,1);store_be32(raw.data()+8,32);for(unsigned k=0;k<3;++k)store_be32(raw.data()+16+4*k,p.words[k]);BattleLookTailProfile loaded;check(battle_look_tail_profile_load({raw.data(),raw.size()},&loaded,&error),"source profile");for(unsigned k=0;k<8;++k){auto changed=raw;changed[4*k]^=1;check(!battle_look_tail_profile_load({changed.data(),changed.size()},&loaded,&error)&&!loaded.loaded,"source profile/header/reserved refusal");}
    std::printf("battle actor look tail: %u owned checks PASS\n",checks);
}
