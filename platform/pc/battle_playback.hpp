#pragma once

#include "engine/gameplay/battle_clock.hpp"

namespace gf::pc {

// A scripted input sample can itself pause or restart the world. Deliver
// catch-up samples individually so none of those edges are repeated or lost.
// A live pad instead supplies one held sample for all due simulation steps.
class BattlePlayback {
public:
    enum class Mode { Live, Scripted, Offline };
    BattlePlayback(u64 start,Mode mode,u32 seconds=0,u32 rate=kBattleTicksPerSecond)
        :clock_(start,rate),mode_(mode),deadline_(seconds?start+u64(seconds)*1000000000:0){}

    unsigned poll(u64 now){
        if(!pending_){
            // Include the final interval up to --seconds. If an earlier
            // batch is still draining, sample the deadline on the next poll.
            expired_=deadline_&&now>=deadline_;
            if(mode_==Mode::Offline)return 1;
            const auto steps=clock_.advance(expired_?deadline_:now);
            if(mode_==Mode::Live)return steps;
            pending_=steps;
        }
        if(!pending_)return 0;
        --pending_;
        return 1;
    }
    bool waiting(unsigned steps)const{return mode_==Mode::Scripted&&!steps;}
    bool catching_up()const{return pending_!=0;}
    bool finished()const{return expired_&&!pending_;}
    u64 wait_ns()const{return clock_.wait_ns();}
    u64 dropped()const{return clock_.dropped();}

    // Pausing the world leaves the input script running (it owns resume).
    void pause(u64 now){if(mode_==Mode::Live)clock_.reset(now);}
    void suspend(u64 now){pending_=0;clock_.reset(now);}

private:
    BattleClock clock_;
    Mode mode_;
    u64 deadline_;
    bool expired_=false;
    unsigned pending_=0;
};

} // namespace gf::pc
