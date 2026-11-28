#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <string>
#include "engine/gameplay/battle_landing_recovery.hpp"

namespace {
using namespace gf;
using State=BattleLandingRecoveryState;
using Phase=BattleLandingPhase;
using Pose=BattleLandingPoseMode;
using Result=BattleLandingRecoveryResult;
using Plane=BattleFlatLandingPlane;

void check(bool ok,const char* message){
    if(!ok){std::fprintf(stderr,"landing recovery: %s\n",message);std::abort();}
}
f32 read_word(){
    std::string text;
    u32 word=0;
    check(bool(std::cin>>std::setw(9)>>text)&&text.size()==8,"bounded source word");
    const auto parsed=std::from_chars(text.data(),text.data()+text.size(),word,16);
    check(parsed.ec==std::errc{}&&parsed.ptr==text.data()+text.size(),"hex source word");
    return bits_to_f32(word);
}
unsigned read_small(unsigned maximum){
    unsigned word=0;
    check(bool(std::cin>>word)&&word<=maximum,"bounded source tag");
    return word;
}
State read_state(){
    State s;
    s.phase=Phase(read_small(unsigned(Phase::Complete)));
    s.pose=Pose(read_small(unsigned(Pose::GroundedPose)));
    s.idle_lane_live=read_small(1)!=0;
    s.root={read_word(),read_word(),read_word()};
    s.planar_speed=read_word();s.vertical_speed=read_word();s.planar_delta=read_word();s.vertical_delta=read_word();
    s.collider_offset=read_word();s.pose_rate=read_word();
    return s;
}
bool exact(const State& a,const State& b){
    const auto numeric=[](const State& s){
        return std::array{f32_to_bits(s.root[0]),f32_to_bits(s.root[1]),f32_to_bits(s.root[2]),
                          f32_to_bits(s.planar_speed),f32_to_bits(s.vertical_speed),f32_to_bits(s.planar_delta),
                          f32_to_bits(s.vertical_delta),f32_to_bits(s.collider_offset),f32_to_bits(s.pose_rate)};
    };
    return a.phase==b.phase&&a.pose==b.pose&&a.idle_lane_live==b.idle_lane_live&&numeric(a)==numeric(b);
}
void owned(){
    const Plane flat{true,3,{0,1,0}};
    const BattlePoint forward{0,1};
    State sample;
    sample.root={1,1,2};sample.planar_speed=20;sample.vertical_speed=-4;sample.vertical_delta=-.1f;
    sample.collider_offset=2;sample.idle_lane_live=true;
    auto next=sample;
    auto propose=[&](BattleLandingProgramEvents event={}){return battle_landing_recovery_propose(next,flat,forward,event,&next);};
    check(propose()==Result::Proposal&&next.root==std::array{1.f,3.f,12.f}&&next.phase==Phase::Drag&&
          next.pose==Pose::Landing&&next.planar_speed==10&&next.vertical_speed==0&&next.vertical_delta==0&&
          next.collider_offset==0&&next.pose_rate==1.5f&&!next.idle_lane_live,"entry halves speed before travel and uses an explicit floor");
    for(unsigned i=0;i<2;++i){
        const auto before=next;
        check(propose()==Result::Proposal&&next.phase==Phase::Drag&&next.planar_speed==before.planar_speed*.95f&&
              next.root[2]>before.root[2],"unfinished slide program may run for another visit");
    }
    check(propose({.ended=true})==Result::Proposal&&next.phase==Phase::Stop&&next.planar_speed>0,
          "end event schedules stop without swallowing the last drag step");
    const auto stop_root=next.root;
    check(propose()==Result::Proposal&&next.phase==Phase::LandingWait&&next.planar_speed==0&&next.pose_rate==1&&
          next.root==stop_root,"stop clears travel without opening idle or setting a countdown");
    for(unsigned n=0;n<32;++n)
        check(propose()==Result::Proposal&&next.phase==Phase::LandingWait,"elapsed visits cannot select recovery");
    check(propose({.landing_exit_requested=true})==Result::Proposal&&next.phase==Phase::RecoveryEntry&&
          propose()==Result::Proposal&&next.phase==Phase::RecoveryWait&&next.pose_rate==2,
          "explicit exit selects the stationary recovery program and its distinct rate");
    const auto before=next;
    check(propose({.ground_pose_selected=true})==Result::Unsupported&&exact(next,before),
          "unsupported pose-mode change without a live lane stays transactional");
    check(propose({.idle_lane_opened=true})==Result::Proposal&&next.phase==Phase::RecoveryWait&&
          next.pose==Pose::Landing&&next.idle_lane_live&&next.pose_rate==1,
          "idle lane and unit rate can return while the landing pose mode and lower reaction remain");
    check(propose({.ground_pose_selected=true})==Result::Proposal&&next.phase==Phase::RecoveryWait&&
          next.pose==Pose::GroundedPose&&next.idle_lane_live,"ground pose can switch without ending recovery");
    check(propose({.ended=true})==Result::Proposal&&next.phase==Phase::Complete&&
          propose()==Result::AlreadyComplete&&next.root==stop_root,"only recovery program end returns the lower state");
    next=sample;
    check(battle_landing_recovery_propose(sample,{},forward,{},&next)==Result::Unsupported&&exact(next,sample)&&
          battle_landing_recovery_propose(sample,flat,{0,0},{},&next)==Result::Invalid&&exact(next,sample)&&
          propose({.ended=true})==Result::Unsupported&&exact(next,sample),"unsupported floor, axis and stale events leave a canary intact");
}
void observed(){
    unsigned ordinary=0,controls=0;
    for(unsigned i=0;i<66;++i){
        const auto visit=read_small(1),flags=read_small(15);
        const Plane floor{true,read_word(),{0,1,0}};
        const BattlePoint axis{read_word(),read_word()};
        const auto start=read_state(),wanted=read_state();
        State next;
        const BattleLandingProgramEvents events{bool(flags&1),bool(flags&2),bool(flags&4),bool(flags&8)};
        const auto result=battle_landing_recovery_propose(start,floor,axis,events,&next);
        if(result!=Result::Proposal||!exact(next,wanted)){
            std::fprintf(stderr,"source recovery row %u: status %u, phase %u -> %u, expected %u\n",
                         i,unsigned(result),unsigned(start.phase),unsigned(next.phase),unsigned(wanted.phase));
            check(false,"exact selected source handler result");
        }
        visit?++controls:++ordinary;
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad()&&ordinary==45&&controls==21,"exact source packet extent and comparison totals");
    std::puts("Landing recovery: 45 exact regular visits and 21 exact discarded controls PASS");
}
} // namespace

int main(int argc,char** argv){
    owned();
    if(argc==2&&std::string_view(argv[1])=="--source-recovery")observed();
    else check(argc==1,"expected no arguments or --source-recovery with qualified words");
}
