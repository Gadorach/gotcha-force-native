#include <array>
#include <cstdio>
#include <cstdlib>
#include "platform/pc/battle_playback.hpp"
#include "engine/gameplay/battle_roster_series.hpp"
#include "engine/gameplay/borg_movement_audio.hpp"

namespace {
using namespace gf;
using pc::BattlePlayback;
using Mode=BattlePlayback::Mode;
constexpr u64 second=1000000000;
static_assert(NativeBattleMvp::tick_rate==60&&kBattleRosterTicksPerSecond==60);
static_assert(kBorgMovementAudioFrames*NativeBattleMvp::tick_rate==kBorgMovementSampleRate);

void check(bool ok,const char* what){
    if(!ok){std::fprintf(stderr,"battle clock: %s\n",what);std::exit(1);}
}

// Feed the same input timeline to the real movement and action state at
// different presentation intervals. Compare all steps, including catch-up.
struct Sample {
    BattleMvpVec position;
    u32 tick,shots;
    unsigned dash,attack;
    bool operator==(const Sample&)const=default;
};
using Trace=std::array<Sample,300>;

Trace play(Mode mode,unsigned fps){
    BattlePlayback playback(0,mode);
    NativeBattleMvp world;
    check(world.start(BattleMvpConfig{}),"start");
    Trace trace{};
    unsigned count=0;
    u64 now=0;
    for(u64 frame=1;now<5*second;++frame){
        constexpr u64 gaps[]={1,47000000,9000000,100000000,13000000,3100000,408113};
        now=fps?frame*second/fps:std::min(5*second,now+gaps[frame%std::size(gaps)]);
        do{
            const auto steps=playback.poll(now);
            for(unsigned i=0;i<steps;++i){
                check(count<trace.size(),"no extra input");
                GamePadState pad;
                pad.stick_x=count<80?90:count<180?-90:0;
                pad.b=count==30;pad.l=count==140;pad.a=count%55==10;
                check(world.step({pad,{}},false),"advance");
                const auto& actor=world.actors()[0];
                trace[count++]={actor.position,world.tick(),world.shots_spawned(),actor.dash_ticks,actor.attack_ticks};
            }
        }while(playback.catching_up());
        check(count==now*60/second,"elapsed time owns the visit count");
    }
    check(!playback.dropped()&&count==300&&world.shots_spawned()&&trace[60].position!=trace[0].position,
          "five seconds of movement and attacks");
    return trace;
}
}

int main(){
    const auto baseline=play(Mode::Live,60);
    for(auto mode:{Mode::Live,Mode::Scripted})
        for(unsigned fps:{0,10,30,59,60,120,144,240,1000})
            check(play(mode,fps)==baseline,"identical gameplay at all rates");
    BattleClock clock(0);
    check(clock.advance(16666666)==0&&clock.wait_ns()==1&&clock.advance(16666667)==1,"fractional boundary");
    check(clock.advance(0)==0&&clock.advance(16666667)==0,"no repeated interval after clock rollback");
    check(clock.advance(2*second)==8&&clock.dropped()==111&&clock.advance(2*second)==0,"bounded stall");
    check(clock.advance(2*second+16666666)==0&&clock.advance(2*second+16666667)==1,"resume without backlog");
    BattleClock diagnostic(0,30);
    check(diagnostic.advance(100000000)==3,"diagnostic rate");
    BattlePlayback live(0,Mode::Live);
    check(!live.poll(16000000),"pre-pause fraction");
    live.pause(10*second);
    check(!live.poll(10*second+1000000)&&live.poll(10*second+17000000)==1,"restart discards fraction");
    BattlePlayback script(0,Mode::Scripted);
    check(script.waiting(script.poll(0))&&script.poll(second/10)==1&&script.catching_up(),"wait then batch");
    script.pause(second/10);
    check(script.poll(second/10)==1&&script.catching_up(),"paused script can unpause");
    script.suspend(10*second);
    check(!script.catching_up()&&script.poll(10*second)==0,"suspension drops pending samples");
    BattlePlayback timed(0,Mode::Scripted,1);
    for(u64 i=1;i<=9;++i){
        for(unsigned j=0;j<6;++j)
            check(timed.poll(i*second/10)==1&&!timed.finished(),"run six visits per tenth");
    }
    check(timed.poll(950000000)==1&&timed.catching_up(),"queued before deadline");
    for(unsigned i=0;i<5;++i)
        check(timed.poll(1100000000)==1&&timed.finished()==(i==4),"drain exactly to deadline");
    check(timed.dropped()==0,"ignore display time after deadline");
    BattlePlayback offline(0,Mode::Offline);
    check(offline.poll(0)==1&&offline.poll(0)==1&&offline.poll(10*second)==1,"unpaced offline replay");
    std::puts("Battle clock: fixed, irregular, pause, reset, stall and offline playback passed");
}
