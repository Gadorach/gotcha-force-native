#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/battle_landing_program.hpp"

namespace {
using namespace gf;
using Phase=BattleLandingPhase;
using Slot=BorgLandingProgramSlot;
using Sample=BattleLandingProgramSample;

void check(bool ok,const char* message){
    if(!ok){std::fprintf(stderr,"landing program: %s\n",message);std::abort();}
}
void run(u16 drag_last,u16 settle_last,u16 recovery_last,u16 idle,u16 ground){
    const BorgAreaReactionRecovery program{{{{{0,0},5,drag_last},{{0,0},10,settle_last},{{0,0},20,recovery_last}}},idle,ground};
    check(borg_area_reaction_recovery_valid(program),"bounded clip windows");
    const BattleFlatLandingPlane plane{true,0,{0,1,0}};
    BattleLandingRecoveryState state;state.planar_speed=20;
    Sample cursor{Slot::Drag,10};
    auto step=[&](Sample expected,bool end=false,bool idle_open=false,bool ground_pose=false){
        BattleLandingProgramVisit next;
        check(battle_landing_program_propose(program,state,cursor,&next)&&next.sample==expected&&
              next.events.ended==end&&next.events.idle_lane_opened==idle_open&&next.events.ground_pose_selected==ground_pose&&
              !next.events.landing_exit_requested,"program visits exact cursor and publishes crossing events only");
        check(battle_landing_recovery_propose(state,plane,{0,1},next.events,&state)==BattleLandingRecoveryResult::Proposal,
              "portable slide and recovery accepts authored program events");
        cursor=next.sample;
    };
    step(cursor);
    check(state.phase==Phase::Drag&&state.planar_speed==10&&state.root[2]==10,"entry uses its first sample, halves speed and slides");
    for(unsigned at=10;at<2u*drag_last;){
        at=std::min(at+3,2u*drag_last);
        step({Slot::Drag,u16(at)},at==2u*drag_last);
    }
    check(state.phase==Phase::Stop&&state.planar_speed>0,"last drag visit moves before scheduling stop");
    const auto stopped=state.root;
    step({Slot::Settle,20});
    check(state.phase==Phase::LandingWait&&state.planar_speed==0&&state.root==stopped,"switch to settle window");
    for(unsigned at=11;at<=settle_last;++at)step({Slot::Settle,u16(2*at)},at==settle_last);
    check(state.phase==Phase::RecoveryEntry&&state.root==stopped,"settle end, not elapsed updates, owns recovery entry");
    step({Slot::Recovery,40});
    for(unsigned at=20;at<recovery_last;){
        const auto previous=at;
        at=std::min(at+(state.idle_lane_live?1u:2u),unsigned(recovery_last));
        step({Slot::Recovery,u16(2*at)},at==recovery_last,previous<idle&&at>=idle,previous<ground&&at>=ground);
        check(state.idle_lane_live==(at>=idle)&&(state.pose==BattleLandingPoseMode::GroundedPose)==(at>=ground)&&
              state.root==stopped,"idle lane and pose mode cannot exit the lower program");
    }
    BattleLandingProgramVisit stale{{Slot::Settle,100},{}};
    check(state.phase==Phase::Complete&&!battle_landing_program_propose(program,state,cursor,&stale)&&
          stale.sample==Sample{Slot::Settle,100},"completed cursor cannot replay its end");
    state.phase=Phase::RecoveryWait;state.pose_rate=1;
    check(!battle_landing_program_propose(program,state,{Slot::Recovery,40},&stale)&&stale.sample==Sample{Slot::Settle,100},
          "wrong inlet flags cannot skip or synthesize a marker");
}
} // namespace

int main(){
    run(9,15,30,23,25); // idle crossing at 24 with a separate ground event at 25
    run(13,12,36,22,22); // longer slide, shorter settle and simultaneous markers
    std::puts("Native landing program: scoped windows, rates, markers, completion and refusal PASS");
}
