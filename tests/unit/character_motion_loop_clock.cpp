#include <cstdio>
#include <cstdlib>
#include "tests/unit/character_motion_driver_fixture.hpp"
#include "engine/gameplay/borg_ground_walk.hpp"
namespace {unsigned checks=0;void check(bool ok,const char* why){++checks;if(!ok){std::fprintf(stderr,"loop clock: %s\n",why);std::abort();}}}
static void walk_clock(gf::u8 loop,gf::u16 duration,gf::u8 selector,gf::u8 idle_end){
    using namespace gf;
    using namespace character_motion_driver_fixture;
    Fixture f;std::string error;
    check(f.load(&error),"walk fixture");
    auto& a=f.profile;
    a.programs={{5,0,{1,5,0,2,10,0,0,0,0,0,255,255,1,5,1,0,0,0,0,0,0,1,255,255}}};
    a.programs.push_back({5,31,{1,5,1,2,10,0,0,0,0,0,255,255,1,5,0,0,0,0,0,0,0,1,255,255}});
    a.descriptors[0].bytes[0]=selector;
    for(unsigned offset:{6,14}){
        a.descriptors[0].bytes[offset]=5;
        a.descriptors[0].bytes[offset+1]=loop;
        a.descriptors[1].bytes[offset]=5;
        a.descriptors[1].bytes[offset+1]=0;
    }
    f.clips[0].clip.end_frame=25;
    for(auto& bone:f.clips[0].clip.bones)bone.tracks={linear(0,25,25)};
    f.clips[1].clip.end_frame=idle_end;
    // The fixture writes one-byte waits. Split a long idle across two keys.
    const auto wait=idle_end>127?idle_end/2:idle_end;
    for(auto& bone:f.clips[1].clip.bones)bone.tracks={linear(100,100+wait,wait)};
    CharacterLocalPose rest;
    CharacterMotionDriver driver;CharacterProgramVm vm;std::vector<CharacterProgramOperation> ops;
    check(character_pose_initial_local(f.rig,&rest,&error)&&
          driver.load_transitions({f.model.data(),f.model.size()},f.rig,a,f.clips,rest,&error)&&
          vm.load_fresh_actor_transitions(a,&error)&&
          vm.request_with_transition(5,0,2,0,1,{s16(duration),-1},driver,&ops,&error),"lower walk request");
    const auto upper=s16(driver.snapshot(vm.state().lanes[1].motion)->blend_duration()-1);
    check(vm.request_with_transition(5,0,1,0,1,{upper,-1},driver,&ops,&error),"upper walk request");
    BorgGroundWalkState state;state.duration=duration;
    for(;state.visits<160;++state.visits){
        for(const auto& lane:vm.state().lanes){
            const auto* sample=driver.snapshot(lane.motion);
            check(!lane.done&&sample&&lane.motion.frame==f32(state.frame({loop,25})),"walk frame and re-request");
            check((sample->blending()?sample->previous_weight():0.f)==state.previous_weight(),"walk blend weight");
        }
        check(vm.update(3,1,driver,&ops,&error),"walk update");
    }
    for(unsigned mask:{2,1})
        check(vm.request_with_transition(5,31,u8(mask),0,1,{-1,-1},driver,&ops,&error),"stop uses authored blend");
    BorgGroundBlend stop{10,0};
    for(;stop.visits<160;++stop.visits){
        for(const auto& lane:vm.state().lanes){
            const auto* sample=driver.snapshot(lane.motion);
            check(!lane.done&&sample&&lane.motion.frame==f32(stop.frame({0,idle_end})),"stop advances into idle");
            check(sample->blending()==(stop.visits<10)&&
                  (!sample->blending()||sample->previous_weight()==stop.previous_weight()),"stop blend completion");
        }
        check(vm.update(3,1,driver,&ops,&error),"stop update");
    }
}
static void timed_walk(gf::u16 duration,gf::u8 selector,gf::u16 part_end=0){
    using namespace gf;
    using namespace character_motion_driver_fixture;
    Fixture f;std::string error;
    check(f.load(&error),"timed walk fixture");
    auto& a=f.profile;
    a.control_flow=true;
    // Synthetic group 5: wait for frame 99, instant reselect, branch to wait.
    a.programs={{5,1,{1,5,1,2,10,0,0,0, 2,255,0,0,0,1,0,0, 3,0,0,0,0,0,0,16, 0,2,0,99,
                      1,5,1,0,0,0,0,0, 2,255,0,0,0,1,0,0, 3,0,0,0,0,0,0,16, 6,0,0,30}}};
    a.programs.push_back({5,31,{1,5,1,2,10,0,0,100, 2,255,0,0,0,1,0,0, 3,0,0,0,0,0,0,16, 0,1,255,255}});
    if(part_end)a.programs.back().bytes={1,5,1,2,10,0,0,0, 2,255,0,0,0,1,0,0, 3,0,0,0,0,0,0,16,
                                        0,0,255,255, 1,5,0,2,10,0,0,0, 0,1,0,60};
    a.programs.push_back({5,0,{1,5,0,2,10,0,0,0, 2,255,0,0,0,1,0,0, 3,0,0,0,0,0,0,0, 0,0,255,255,
                              1,5,1,0,0,0,0,0, 0,1,255,255}});
    auto& rest_desc=a.descriptors[0].bytes;
    rest_desc[0]=selector;rest_desc[6]=rest_desc[14]=5;rest_desc[16]=255;rest_desc[17]=3;rest_desc[18]=5;
    f.clips[0].clip.end_frame=65;
    for(auto& bone:f.clips[0].clip.bones)bone.tracks={linear(0,65,65)};
    auto& d=a.descriptors[1].bytes;
    d[0]=selector;d[16]=255;d[17]=3;d[18]=5;
    f.clips[1].clip.end_frame=part_end?part_end:140;
    for(auto& bone:f.clips[1].clip.bones)bone.tracks={linear(0,70,part_end?part_end:70)};
    CharacterLocalPose rest;
    CharacterMotionDriver driver;CharacterProgramVm vm;std::vector<CharacterProgramOperation> ops;
    check(character_pose_initial_local(f.rig,&rest,&error)&&
          driver.load_frozen_target_transitions({f.model.data(),f.model.size()},f.rig,a,f.clips,rest,&error)&&
          vm.load_fresh_actor_control_flow(a,&error),"timed walk flow");
    for(unsigned mask:{2,1})
        check(vm.request_with_transition(5,1,u8(mask),0,1,{s16(duration),-1},driver,&ops,&error),"timed walk request");
    BorgGroundBlend blend{duration,0};
    for(;!part_end&&blend.visits<410;++blend.visits){
        const auto frame=blend.frame({0,140,99});
        for(const auto& lane:vm.state().lanes){
            const auto* sample=driver.snapshot(lane.motion);
            check(sample&&!sample->looping()&&!lane.done&&lane.motion.frame==f32(frame),"timed walk VM frame");
            check(lane.program_branch==bool(blend.visits&&!frame),"only reselect after sample 99");
            check((sample->blending()?sample->previous_weight():0.f)==blend.previous_weight(),"only initial walk blends");
        }
        check(vm.update(3,1,driver,&ops,&error),"timed walk update");
    }
    for(unsigned mask:{2,1})
        check(vm.request_with_transition(5,31,u8(mask),-1,1,{-1,-1},driver,&ops,&error),"brake clip tail request");
    BorgBattleWalkBrake brake{100,10,.96f};
    if(part_end)brake={0,10,.96f,BorgBattleWalkBrake::Separate{{0,1},part_end,60}};
    const BorgBattleWalkCycle cycle{0,140,99};
    const BorgBattleWalkStop idle{10,65};
    BorgGroundBrakeState state;
    state.duration=10;state.speed=12;
    const unsigned complete=part_end?part_end+2u+61u:42u;
    for(unsigned n=0;n<=complete;++n){
        if(n){
            check(vm.update(3,1,driver,&ops,&error),"brake update");
            state.advance(brake,cycle,idle);
        }
        for(const auto& lane:vm.state().lanes){
            const auto* sample=driver.snapshot(lane.motion);
            check(sample&&lane.motion.frame==f32(state.sample(brake,cycle))&&
                  lane.descriptor_choice==(state.idle_wait?0:1)&&lane.done==state.done&&
                  lane.done==(n==complete),"terminal wait tests preceding frame or elapsed time");
            check((sample->blending()?sample->previous_weight():0.f)==state.previous_weight(),"brake blend weight");
        }
    }
    check(!(vm.state().actor.behaviour&1),"unblocked idle gate");
    for(unsigned mask:{2,1})
        check(vm.request_with_transition(5,0,u8(mask),-1,1,{-1,-1},driver,&ops,&error),"idle after terminal wait");
    for(BorgGroundBlend rest_clock{10,0};rest_clock.visits<133;++rest_clock.visits){
        for(const auto& lane:vm.state().lanes){
            const auto* sample=driver.snapshot(lane.motion);
            check(sample&&!lane.done&&lane.motion.frame==f32(rest_clock.frame({0,65}))&&
                  (sample->blending()?sample->previous_weight():0.f)==rest_clock.previous_weight(),"idle clock after brake");
        }
        check(vm.update(3,1,driver,&ops,&error),"post-brake idle update");
    }
}
int main(){
    timed_walk(11,255);timed_walk(19,1);timed_walk(99,255);
    timed_walk(11,255,12);timed_walk(11,255,15);timed_walk(11,1,25);
    walk_clock(0,11,255,120);walk_clock(12,19,1,1);walk_clock(12,90,2,140);
    using namespace gf;using namespace character_motion_driver_fixture;Fixture f;std::string error;check(f.load(&error),"fixture");auto a=f.profile;a.programs={{5,0,{1,5,0,0,0,0,0,0,0,0,255,255,1,5,1,0,0,0,0,0,0,1,255,255}}};a.descriptors[0].bytes[6]=a.descriptors[0].bytes[14]=5;
    CharacterLocalPose rest;for(const auto& b:f.rig.binding.bones){CharacterBonePose p;p.joint_offset=b.joint_offset;std::copy_n(b.translation,3,p.translation);rest.bones.push_back(p);}CharacterMotionDriver driver;CharacterProgramVm vm;std::vector<CharacterProgramOperation> ops;
    check(driver.load_transitions({f.model.data(),f.model.size()},f.rig,a,f.clips,rest,&error)&&vm.load_fresh_actor_transitions(a,&error)&&vm.request_with_transition(5,0,3,0,1,{0,0},driver,&ops,&error),"explicit looping VM");
    for(unsigned i=1;i<=10000;++i){check(vm.update(3,1,driver,&ops,&error),"long-lived loop callback");for(const auto& lane:vm.state().lanes)check(lane.motion.elapsed==float(i)&&lane.motion.frame==float(i%4)&&lane.clock==float(i)&&lane.offset==float(i-i%4)&&!lane.done&&!lane.motion.finished,"accumulated clock not clipped/moduloed with sample frame");}
    check(vm.request_with_transition(5,0,3,0,1,{0,0},driver,&ops,&error)&&vm.state().lanes[0].motion.elapsed==0,"re-request after long playback");
    CharacterProgramMotion m;m.selected=true;m.elapsed=10000;m.frame=3;m.end_frame=4;check(!character_program_vm_detail::motion(m)&&character_program_vm_detail::motion(m,true),"old elapsed8192 guard retained");m.frame=8193;check(!character_program_vm_detail::motion(m,true),"extended mode retains sample-frame budget");m.frame=0;m.elapsed=INFINITY;check(!character_program_vm_detail::motion(m,true),"nonfinite accumulated clock refuses");m.elapsed=-1;check(!character_program_vm_detail::motion(m,true),"negative accumulated clock refuses");
    CharacterMotionDriver legacy;check(f.driver(legacy,&error),"legacy fixture");CharacterProgramMotion x,y;check(legacy.select(0,f.profile.descriptors[0],false,{},0,1,&x),"legacy select");for(unsigned i=0;i<512;++i){check(legacy.advance(0,x,16,&y),"legacy within elapsed budget");x=y;}check(x.elapsed==8192&&!legacy.advance(0,x,1,&y),"legacy still refuses beyond8192");
    std::printf("loop lifetime clock: %u checks PASS (10000 numeric updates, not games)\n",checks);
}
