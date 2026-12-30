#pragma once

#include <algorithm>
#include "engine/core/types.hpp"

namespace gf {

// Nominal active battle cadence. Match setup counts 60 per second and the
// ordinary coordinator decrements once before its actor pass (80029164).
inline constexpr u32 kBattleTicksPerSecond=60;

// Native host policy. Keep fractional ticks, even when the render interval
// isn't an integer number of nanoseconds per visit. Bound work after stalls.
class BattleClock {
public:
    explicit BattleClock(u64 now,u32 rate=kBattleTicksPerSecond)
        : previous_(now),rate_(rate?rate:kBattleTicksPerSecond){}

    unsigned advance(u64 now){
        if(now<=previous_)return 0;
        const auto elapsed=now-previous_;
        previous_=now;
        // Split before multiplying so even a long suspension is safe.
        const auto scaled=phase_+(elapsed%second)*rate_;
        phase_=scaled%second;
        const auto due=(elapsed/second)*rate_+scaled/second;
        const auto steps=std::min<u64>(due,8);
        dropped_+=due-steps;
        return unsigned(steps);
    }
    void reset(u64 now){previous_=now;phase_=0;}
    u64 wait_ns()const{return (second-phase_+rate_-1)/rate_;}
    u64 dropped()const{return dropped_;}

private:
    static constexpr u64 second=1000000000;
    u64 previous_,phase_=0,dropped_=0;
    u32 rate_;
};

} // namespace gf
