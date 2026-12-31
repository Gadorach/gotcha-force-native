#pragma once
// Capsule bd0c600: unit/{swing_clock,swing_times,strike_waits}.rs.
// Copyright (c) 2026 Umihara Data Architects, MIT (third_party/capsule/LICENSE).
// A fixed-size port for one group of contact volumes. Clip time and
// elapsed battle ticks are separate clocks.
#include "engine/assets/borg_gameplay_profile.hpp"

namespace gf {
struct BorgSwingSpan {
    u16 starts_at=0;
    std::optional<u16> ends_at;
    bool leaves_with_sequence=false;
    u8 repeat_ticks=0;
};

struct BorgSwingClock {
    enum class Kind:u8 {Frames,Ticks};
    Kind kind;
    u32 now;
    bool starts(const BorgSwingSpan& span)const{return now>=span.starts_at;}
    bool ends(const BorgSwingSpan& span)const{
        if(!span.ends_at)return false;
        return kind==Kind::Frames?now>*span.ends_at:now>=u32(span.starts_at)+*span.ends_at;
    }
};

struct BorgSwingTimes {
    enum class Phase:u8 {Waiting,Starting,Striking,Over};
    std::array<Phase,kBorgSwingVolumes> phases{};
    std::array<std::optional<u8>,kBorgSwingVolumes> waits{};
    void follow(unsigned i,const BorgSwingSpan& span,BorgSwingClock clock){
        auto& phase=phases.at(i);
        if(phase==Phase::Waiting){
            if(clock.starts(span))phase=Phase::Starting;
        }else if(phase!=Phase::Over)phase=clock.ends(span)?Phase::Over:Phase::Striking;
    }
    void leave_sequence(unsigned i,const BorgSwingSpan& span){
        if(span.ends_at||span.leaves_with_sequence)phases.at(i)=Phase::Over;
    }
    bool active(unsigned i)const{
        return phases.at(i)==Phase::Starting||phases.at(i)==Phase::Striking;
    }
    // StrikeWaits::pass runs before hit search, including on misses. Only
    // the first volume starting together takes its full wait immediately.
    bool pass(std::span<const BorgSwingSpan> spans){
        bool appeared=false,renew=false;
        for(unsigned i=0;i<spans.size();++i){
            auto& wait=waits.at(i);
            if(!active(i)){wait.reset();continue;}
            const auto repeat=spans[i].repeat_ticks;
            if(!wait){
                wait=appeared?0:repeat;
                renew|=!appeared;
                appeared=true;
                continue;
            }
            if(*wait)--*wait;
            if(repeat&&!*wait){
                wait=repeat;
                renew=true;
            }
        }
        return renew;
    }
};
} // namespace gf
