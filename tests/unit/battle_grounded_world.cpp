#include <cstdio>
#include <cstdlib>
#include <charconv>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/battle_actor_grounded_world.hpp"
#include "engine/gameplay/borg_ground_pose.hpp"
#include "tests/unit/battle_ground_pose_operands.hpp"
#include "tests/unit/stage_ground_fixture.hpp"
namespace {
using namespace battle_ground_pose_operands;
unsigned checks=0;void check(bool ok,const char* why){++checks;if(!ok){std::fprintf(stderr,"grounded world: %s\n",why);std::abort();}}
bool near(float a,float b){return std::abs(a-b)<1e-4f;}
gf::CharacterPoseRig rig(){
    using namespace gf;CharacterPoseRig r;r.loaded=r.binding.loaded=true;r.lane_mask=1;r.cuts={0,8,8,8,8};r.binding.root_offset=32;r.binding.preorder_slots={0,1,2,3,4,5,6,7};r.order=r.mirror=r.binding.preorder_slots;r.binding.bones.resize(8);
    for(unsigned i=0;i<8;++i)r.binding.bones[i].joint_offset=32+64*i;
    r.binding.bones[0].child=1;r.binding.bones[1].parent=0;r.binding.bones[1].child=2;r.binding.bones[2].parent=1;r.binding.bones[2].child=3;r.binding.bones[2].next=5;r.binding.bones[3].parent=2;r.binding.bones[3].child=4;r.binding.bones[4].parent=3;r.binding.bones[5].parent=1;r.binding.bones[5].child=6;r.binding.bones[6].parent=5;r.binding.bones[6].child=7;r.binding.bones[7].parent=6;
    r.binding.bones[2].translation[0]=-2;r.binding.bones[5].translation[0]=2;for(unsigned i:{3u,6u})r.binding.bones[i].translation[1]=-3;for(unsigned i:{4u,7u})r.binding.bones[i].translation[1]=-4;return r;
}
gf::StartupActorSetupProfile setup(){using namespace gf;StartupActorSetupProfile p;p.loaded=true;p.model_id=0x615;p.one=p.size_divisor=1;p.actor_data[0xa1]=31;for(auto& r:p.ranks)r={1,1,1};store_be16(p.actor_data.data()+4,100);for(unsigned at:{0x44u,0x48u,0x4cu,0x50u,0x54u})store_be_f32(p.class_config.data()+at,1);store_be_f32(p.class_config.data()+0x54,8);const u8 left[]{4,254,3,1,2,3,0,0},right[]{7,254,3,1,2,3,0,0};std::copy_n(left,8,p.class_config.begin()+0x22);std::copy_n(right,8,p.class_config.begin()+0x2a);p.class_config[0x32]=255;return p;}
gf::ChallengeStageInputs stage(const std::vector<gf::StihTriangle>& triangles){
    using namespace gf;auto floor=stage_ground_fixture::bytes(triangles),empty=stage_ground_fixture::bytes({});std::vector<u8> model(32);store_be32(model.data(),32);ChallengeStageInputRow row;row.model_bytes=32;row.ground=stage_ground_fixture::parameters();ChallengeStageInputs s;std::string error;const std::array<ByteView,4> slots{{{model.data(),model.size()},{floor.data(),floor.size()},{empty.data(),empty.size()},{empty.data(),empty.size()}}};if(!s.load_declared(row,slots,&error))std::abort();return s;
}
void remote_leg_pose(){
    using namespace gf;
    const auto word=[](){
        std::string token;
        check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded matrix word");
        u32 bits=0;
        const auto r=std::from_chars(token.data(),token.data()+token.size(),bits,16);
        check(r.ec==std::errc{}&&r.ptr==token.data()+token.size(),"hex matrix word");
        return bits_to_f32(bits);
    };
    const auto point=[&](){return std::array{word(),word(),word()};};
    const auto matrix=[&](){
        Mat4 matrix;
        for(unsigned i=0;i<12;++i)matrix.m[i]=word();
        return matrix;
    };
    const auto axis=[](){
        int v=0;
        check(bool(std::cin>>v)&&v>=-3&&v<=3&&v,"bounded signed leg axis");
        return s8(v);
    };
    const auto p=world_profile();
    const auto ik=ik_profile();
    for(auto visit:{1u,6u})for(auto hip:{14u,17u}){
        BattleTwoBoneInput in;
        in.declared=true;in.primary_axis=axis();in.hint_axis=axis();in.bend_axis=axis();
        const auto foot_primary=axis(),foot_hint=axis();
        in.target=point();const auto normal=point();
        in.root_local=point();in.knee_local=point();const auto foot_local=point();
        in.parent=matrix();in.hip=matrix();in.knee=matrix();in.foot=matrix();
        BattleTwoBoneOutput chain;
        std::string error;
        if(!battle_ground_two_bone(p,ik,in,&chain,&error))check(false,error.c_str());
        Mat4 foot;
        check(battle_ground_ik_detail::align_foot(battle_ground_ik_detail::leg_math(p,ik),in.foot,
                                                 battle_ground_ik_detail::point(chain.knee,foot_local),
                                                 normal,foot_primary,foot_hint,&foot),"terminal foot normal and current knee");
        const auto emit=[](f32 value){std::printf(" %08X",std::bit_cast<u32>(value));};
        std::printf("native-leg-chain: %u %u",visit,hip);
        for(auto v:{chain.first_length,chain.second_length,chain.target_distance,chain.rotation_distance,
                    chain.cosines[0],chain.cosines[1],chain.sines[0],chain.sines[1]})emit(v);
        std::putchar('\n');
        unsigned slot=hip;
        for(const auto& m:{chain.hip,chain.knee,foot}){
            std::printf("native-leg-matrix: %u %u",visit,slot++);
            for(unsigned i=0;i<12;++i)emit(m.m[i]);
            std::putchar('\n');
        }
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"leg pose probe has no trailing input");
}
void flat_pose_controls(){
    using namespace gf;
    struct Floor : IBattleMvpTerrain {
        int mode=0;
        mutable int reads=0;
        bool height(f32,f32,f32,f32*)const override{return false;} // height-only is not the selected floor
        bool static_surface(f32 x,f32,f32,NativeBorgStaticSurface* surface)const override{
            ++reads;
            if(mode==2&&x>0)return false;
            *surface={mode==3&&x>0?7.f:6.f,mode==1?std::array<f32,3>{.1f,1,0}:std::array<f32,3>{0,1,0}};
            return true;
        }
    } floor;
    const auto r=rig();CharacterLocalPose local;
    std::string error;
    check(character_pose_initial_local(r,&local,&error),"native flat rig local rest");
    const std::array<BorgGroundPoseLeg,2> legs{{{2,3,4,-2,3,1,2,3},{5,6,7,-2,3,1,2,3}}};
    CharacterPoseFrame frame;
    const std::array<f32,3> origin{0,6,0};
    check(character_pose_initial_frame(r,mat4_translation(origin.data()),&frame,&error),"flat rig root");
    const BorgGroundPose spec{1,10,3};
    CharacterWorldPose fallback,posed;
    check(character_pose_direct_world(r,local,frame,&fallback,&error),"plain matrix control");
    f32 velocity=0;
    check(borg_flat_ground_pose(spec,legs,r,local,frame,true,floor,0,&posed,&velocity,&error)&&
          velocity==2&&posed.matrices[0].at(1,3)==6&&posed.matrices[1].at(1,3)==8,
          "two-foot spring changes shared pose, not the actor root");
    check(near(posed.matrices[4].at(1,3),7)&&near(posed.matrices[7].at(1,3),7),
          "solved feet use the supplied coplanar targets");
    const auto plain=[&](){
        for(unsigned b=0;b<posed.matrices.size();++b)
            if(!std::equal(posed.matrices[b].m,posed.matrices[b].m+16,fallback.matrices[b].m))return false;
        return true;
    };
    const auto reads=floor.reads;
    check(borg_flat_ground_pose(spec,legs,r,local,frame,false,floor,2,&posed,&velocity,&error)&&
          velocity==0&&floor.reads==reads&&plain(),"air reset does not query or supply a floor");
    for(int mode:{1,2,3}){
        floor.mode=mode;
        check(borg_flat_ground_pose(spec,legs,r,local,frame,true,floor,2,&posed,&velocity,&error)&&
              velocity==0&&plain(),"non-flat, absent and different-plane foot selections deactivate the whole solve");
    }
    auto bad=legs;
    std::swap(bad[1].knee,bad[1].foot);
    check(borg_ground_pose_valid(spec,bad)&&!borg_ground_legs_bind(bad,r),"logical ids alone cannot bind a leg");
}
}
int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--remote-leg-pose"){remote_leg_pose();return 0;}
    check(argc==1,"expected no arguments or the declared leg pose probe");
    flat_pose_controls();
    using namespace gf;const auto p=world_profile();const auto ik=ik_profile();std::string error;
    BattleTwoBoneInput in;in.declared=true;in.knee.at(1,3)=-3;in.foot.at(1,3)=-7;in.knee_local={0,-3,0};in.target={0,-5,0};in.primary_axis=-2;in.hint_axis=3;in.bend_axis=1;BattleTwoBoneOutput chain;
    check(battle_ground_two_bone(p,ik,in,&chain,&error)&&chain.evaluated&&near(chain.first_length,3)&&near(chain.second_length,4)&&near(chain.cosines[0],.6f)&&near(chain.cosines[1],0),"source length/cosine model for3-4-5 chain");
    check(near(chain.knee.at(1,3),-1.8f)&&near(chain.knee.at(2,3),2.4f),"positive bend retains source sine signs");
    auto end=battle_ground_ik_detail::point(chain.knee,{0,-4,0});check(near(end[1],-5)&&near(end[2],0),"owned reachable chain endpoint without forced endpoint store");
    in.bend_axis=-1;check(battle_ground_two_bone(p,ik,in,&chain,&error)&&near(chain.knee.at(2,3),-2.4f),"negative bend reverses both sine signs");
    in.bend_axis=1;in.target={0,-10,0};check(battle_ground_two_bone(p,ik,in,&chain,&error)&&near(chain.rotation_distance,7*p.value(9)),"source.999 reach cap");end=battle_ground_ik_detail::point(chain.knee,{0,-4,0});check(near(end[1],-chain.rotation_distance)&&!near(end[1],-10),"out-of-reach target is not fabricated as reached");
    in.target={0,-.5f,0};check(battle_ground_two_bone(p,ik,in,&chain,&error)&&chain.cosines[0]==-1&&chain.cosines[1]==-1,"source cosine clamps, not an invented minimum-distance clamp");end=battle_ground_ik_detail::point(chain.knee,{0,-4,0});check(near(end[1],-1),"too-close target remains unreached");
    in.target={};check(!battle_ground_two_bone(p,ik,in,&chain,&error)&&!chain.evaluated,"zero-distance cosine denominator refuses without pose");in.target={0,-5,0};in.knee=in.hip;check(!battle_ground_two_bone(p,ik,in,&chain,&error),"zero-length chain refuses");in.knee.at(1,3)=-3;in.bend_axis=4;check(!battle_ground_two_bone(p,ik,in,&chain,&error),"bend lookup bounds");in.bend_axis=1;in.primary_axis=0;check(!battle_ground_two_bone(p,ik,in,&chain,&error),"primary axis0 is not guessed");in.primary_axis=-2;
    Mat4 input;input.at(0,0)=2;input.at(1,1)=3;input.at(2,2)=4;input.at(0,3)=17;Mat4 aligned;SourceBasisTrace trace;
    check(source_basis_align(input,{0,0,1},2,3,ik.axis_pairs,bits_to_f32(ik.cross_threshold_bits),&aligned,&trace)&&trace.fallback&&!trace.retained_basis&&aligned.at(0,3)==17,"one alternate source column, translation retained");
    check(source_basis_align(input,{},2,3,ik.axis_pairs,bits_to_f32(ik.cross_threshold_bits),&aligned,&trace)&&trace.fallback&&trace.retained_basis&&aligned.at(0,0)==4&&aligned.at(1,1)==9&&aligned.at(2,2)==16,"both-degenerate source path post-scales RETAINED basis, not identity");
    for(s8 primary:{s8(-3),s8(-2),s8(-1),s8(1),s8(2),s8(3)})for(s8 hint:{s8(-3),s8(-2),s8(-1),s8(1),s8(2),s8(3)}){
        check(source_basis_align(input,{1,2,3},primary,hint,ik.axis_pairs,bits_to_f32(ik.cross_threshold_bits),&aligned,&trace)&&near(source_basis_detail::length(source_basis_detail::column(aligned,0)),2)&&near(source_basis_detail::length(source_basis_detail::column(aligned,1)),3)&&near(source_basis_detail::length(source_basis_detail::column(aligned,2)),4),"signed axis-pair recipes retain each column length");
    }
    auto ground=stage({stage_ground_fixture::triangle(0)});StageGroundActor owner{true,0,6,6,0,0};StageGroundNormal normal;
    check(stage_ground_surface_normal({ground.grid(0),ground.grid(1),ground.grid(2)},ground.parameters(),owner,{-200,1,-200},1,&normal,&error)&&normal.inside&&normal.selected&&normal.normal==std::array<f32,3>{0,1,0},"3DE80 static floor normal");
    check(stage_ground_surface_normal({},ground.parameters(),owner,{7500,1,0},1,&normal,&error)&&!normal.inside&&!normal.selected&&normal.normal==std::array<f32,3>{0,1,0},"outsidebounds source defaultUP, no grid read");owner.attached1db=1;check(!stage_ground_surface_normal({},ground.parameters(),owner,{7500,1,0},1,&normal,&error),"attached normal branch not silently replaced with UP");owner.attached1db=0;
    auto first=stage_ground_fixture::triangle(0),second=first;second.plane[1]=2;auto tied=stage({first,second});check(stage_ground_surface_normal({tied.grid(0),tied.grid(1),tied.grid(2)},tied.parameters(),owner,{-200,1,-200},1,&normal,&error)&&normal.normal==std::array<f32,3>{0,2,0},"equal-height normal tie selects LAST raw plane without normalization");
    auto empty=stage({});check(stage_ground_surface_normal({empty.grid(0),empty.grid(1),empty.grid(2)},empty.parameters(),owner,{-200,1,-200},1,&normal,&error)&&normal.inside&&!normal.selected&&normal.normal==std::array<f32,3>{0,1,0},"inside with no qualifying plane keeps sourceUP");
    auto skeleton=rig();CharacterLocalPose local;for(const auto& b:skeleton.binding.bones){CharacterBonePose l;l.joint_offset=b.joint_offset;std::copy_n(b.translation,3,l.translation);local.bones.push_back(l);}CharacterPoseFrame mods;check(character_pose_initial_frame(skeleton,{},&mods,&error),"owned valid rig");auto fields=setup();BattleActorWorldInput actor;actor.declared=actor.retained1dbc_declared=true;actor.position20={-200,6,-200};BattleGroundContactInput state;state.declared=true;state.scalar_b4=1;state.ground=owner;BattleActorGroundedWorld world;
    check(battle_actor_grounded_world(p,ik,fields,skeleton,local,mods,actor,state,ground,&world,&error)&&world.evaluated&&world.chains.size()==2&&world.constraints.size()==2&&!world.grounded_second_pass_pending&&world.look_tail_pending&&world.actor_frame_owner_pending,"full numeric grounded traversal, still no finished actor-frame authority");
    std::vector<u8> order;for(const auto& s:world.steps)order.push_back(s.bone);check(order==std::vector<u8>{1,2,5,7,4},"source NEXT-before-CHILD traversal and IK middle skipping");
    check(near(world.world.matrices[4].at(1,3),1)&&near(world.world.matrices[7].at(1,3),1)&&near(world.world.matrices[2].at(1,3),6.5f)&&world.world.matrices[0].at(1,3)==6,"new hip parents include spring; actor/bone0 base is unchanged");
    state.control1d99=0x30;check(battle_actor_grounded_world(p,ik,fields,skeleton,local,mods,actor,state,ground,&world,&error)&&world.chains.size()==2&&world.constraints.empty(),"independent constraint-disable bits preserve IK");state.control1d99=0xc0;check(battle_actor_grounded_world(p,ik,fields,skeleton,local,mods,actor,state,{},&world,&error)&&world.chains.empty()&&world.constraints.empty(),"disabled contacts permit ordinary second pass without stage reads");state.control1d99=0;state.control1d98=1;check(battle_actor_grounded_world(p,ik,fields,skeleton,local,mods,actor,state,{},&world,&error)&&world.chains.empty(),"damped-only branch no fake surface or IK");state.control1d98=2;check(!battle_actor_grounded_world(p,ik,fields,skeleton,local,mods,actor,state,ground,&world,&error)&&!world.evaluated&&world.world.matrices.empty(),"unsupportedmode2 clears whole output");state.control1d98=0;
    auto bad=fields;bad.class_config[0x22+3]=0;check(!battle_actor_grounded_world(p,ik,bad,skeleton,local,mods,actor,state,ground,&world,&error)&&world.world.matrices.empty(),"reached unknown bend axis rolls back all world output");
    auto late=fields;late.class_config[0x2a+3]=0;check(!battle_actor_grounded_world(p,ik,late,skeleton,local,mods,actor,state,ground,&world,&error)&&world.chains.empty()&&world.steps.empty(),"second chain late failure publishes no partial traversal");
    std::array<u8,64> raw{};store_be32(raw.data(),0x4746494b);store_be32(raw.data()+4,1);store_be32(raw.data()+8,64);store_be32(raw.data()+16,ik.cross_threshold_bits);std::copy(ik.axis_pairs.begin(),ik.axis_pairs.end(),raw.begin()+20);std::copy(ik.angle_axes.begin(),ik.angle_axes.end(),raw.begin()+29);for(unsigned i=0;i<6;++i)store_be32(raw.data()+32+4*i,ik.basis_keys[i]);BattleGroundIkProfile loaded;check(battle_ground_ik_profile_load({raw.data(),raw.size()},&loaded,&error),"source profile header/table");for(unsigned at:{0u,4u,8u,12u,16u,20u,29u,32u,56u,60u}){auto changed=raw;changed[at]^=1;check(!battle_ground_ik_profile_load({changed.data(),changed.size()},&loaded,&error)&&!loaded.loaded,"profile refuses unknown source state/table");}
    std::printf("battle grounded world: %u owned checks PASS\n",checks);
}
