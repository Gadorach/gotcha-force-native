// Cross-check the unit-step adapter against the shared motion VM. These
// two-bone test clips and simplified programs are synthetic, not retail rigs.
#include "engine/gameplay/borg_gameplay.hpp"
#include "engine/gameplay/character_program_directional_control.hpp"
#include "tests/unit/character_motion_directional_fixture.hpp"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace gf;
void check(bool ok,const std::string& why){
    if(!ok){std::fprintf(stderr,"volley VM: %s\n",why.c_str());std::abort();}
}
void compare(bool repeat){
    character_motion_directional_fixture::Fixture fixture;
    std::string error;
    check(fixture.load(&error),error);
    auto& asset=fixture.profile;
    asset.control_flow=true;
    for(auto& descriptor:asset.descriptors)descriptor.group=1;
    for(auto& binding:fixture.clips){
        const unsigned end=binding.index?5:11;
        binding.clip.end_frame=f32(end);
        for(auto& bone:binding.clip.bones)bone.tracks={character_motion_driver_fixture::linear(0,f32(end),end)};
    }
    // Directional wind-up, intermediate frame wait, then end-of-clip.
    CharacterProgram open{1,0,{13,1,0,0,0,5,0,0, 0,2,0,3, 0,0,255,255}};
    // Direct shot selection, upper cue, finish and terminal timer.
    CharacterProgram shot{1,1,{13,1,1,1,1,0,0,0, 2,255,1,0,0,0,0,0, 0,0,255,255, 0,9,0,20}};
    open.bytes.insert(open.bytes.end(),shot.bytes.begin(),shot.bytes.end());
    asset.programs={open,shot};
    CharacterMotionDriver driver;
    CharacterProgramVm vm;
    CharacterProgramDirectionalControl control;
    CharacterPoseHeightProfile height;
    height.loaded=true;height.half=.5f;height.negative_factor=-.05f;height.gain=.7f;height.step=5;
    CharacterPoseHeightFields fields;fields.scale_b4=1;
    check(driver.load_directional_transitions({fixture.model.data(),fixture.model.size()},fixture.rig,
          asset,fixture.clips,fixture.initial,{-1,-1},&error),error);
    check(vm.load_fresh_actor_directional_controls(asset,{0,1,0},&error)&&
          control.bind(vm,driver,height,fields,{},CharacterProgramDirectionalControlMode::DeclaredHeightFields,&error),error);
    std::vector<CharacterProgramOperation> ops;
    BorgGameplayProfile profile;
    profile.stocks.resize(1);profile.stocks[0].capacity=5;profile.stocks[0].refill_ticks=300;
    profile.projectiles.resize(1);profile.moves.resize(1);
    auto& move=profile.moves.front();
    move.turning_volley=BorgTurningVolley{1200,3072,30,8,20,{3,0},5,11,5,20,4};
    const auto& spec=*move.turning_volley;
    move.duration=41;move.releases.resize(1);
    auto& release=move.releases.front();release.frame=16;release.cost=1;release.stock=0;
    BorgBattleActionState action;action.reset(profile);
    BorgVolleyVisit target{1600,0,0};
    unsigned payments=0;
    for(unsigned n=0;n<=60;++n){
        if(!n)check(vm.request_with_actor_controls(1,0,1,-1,1,driver,control,&ops,&error),error);
        else check(vm.update_with_actor_controls(1,repeat&&n==26?0.f:1.f,driver,control,&ops,&error),error);
        if(repeat&&n==25)check(vm.request_with_actor_controls(1,1,1,-1,1,driver,control,&ops,&error,{4,1}),error);
        const u8 edge=u8(!n||(repeat&&n==17));
        action.visit(profile,{edge,edge,0},true,false,
            [&](const auto&,u8,u8){return ++payments;},[](auto...){},{},0,nullptr,{},&target);
        const auto& lane=vm.state().lanes[0];
        const auto visit=" at visit "+std::to_string(n);
        check(lane.done==(action.move==BorgBattleActionState::none),"completion"+visit);
        if(lane.done){
            check(payments==(repeat?2u:1u),"payment count");return;
        }
        check(vm.state().actor.control0[0]==action.volley.upper_event,"cue"+visit);
        const unsigned cursor=action.frame<spec.cue()?spec.windup_frame(action.frame):
            action.volley.blend_left?0:std::min<unsigned>(spec.shot_end,action.frame-spec.cue()+1);
        check(lane.motion.frame==f32(cursor),"centre cursor"+visit);
    }
    check(false,"did not complete");
}
}
int main(){compare(false);compare(true);}
