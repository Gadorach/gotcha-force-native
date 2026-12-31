// Adapted from Capsule bd0c600, tests in active_swing.rs and strike_waits.rs.
// Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
#include <cstdio>
#include <cstdlib>
#include "engine/gameplay/borg_swing_timing.hpp"

namespace {
using namespace gf;
void check(bool condition,const char* message){
    if(!condition){std::fprintf(stderr,"swing timing: %s\n",message);std::abort();}
}
using Kind=BorgSwingClock::Kind;
using Phase=BorgSwingTimes::Phase;
std::string played(BorgSwingSpan span,Kind kind,std::initializer_list<unsigned> clocks){
    BorgSwingTimes times;
    std::string result;
    for(auto clock:clocks){
        times.follow(0,span,{kind,clock});
        result+=times.phases[0]==Phase::Starting?'+':times.active(0)?'-':'.';
    }
    return result;
}
std::vector<unsigned> renewals(std::initializer_list<BorgSwingSpan> spans){
    BorgSwingTimes times;
    std::vector<unsigned> result;
    for(unsigned tick=0;tick<12;++tick){
        unsigned index=0;
        for(const auto& span:spans)times.follow(index++,span,{Kind::Frames,tick});
        if(times.pass(spans))result.push_back(tick);
    }
    return result;
}
}

int main(){
    check(played({2,4},Kind::Frames,{0,1,2,3,4,5,6})=="..+--..","clip spans include the end frame");
    check(played({2,4},Kind::Frames,{2,2,2,5,3})=="+--..","a held clip stays live; rewinding cannot rearm it");
    check(played({2,3},Kind::Ticks,{0,1,2,3,4,5,6})=="..+--..","tick spans store duration");
    check(played({0,{}},Kind::Ticks,{0,1,2})=="+--","untimed child survives");
    BorgSwingTimes times;
    const std::array spans{BorgSwingSpan{0,9},BorgSwingSpan{0,{}},BorgSwingSpan{0,{},true}};
    for(unsigned i=0;i<spans.size();++i){
        times.follow(i,spans[i],{Kind::Frames,0});
        times.leave_sequence(i,spans[i]);
    }
    check(!times.active(0)&&times.active(1)&&!times.active(2),"only persistent volumes survive a sequence change");
    using Ticks=std::vector<unsigned>;
    check(renewals({{1,11}})==Ticks{1},"one ordinary strike");
    check(renewals({{1,11,false,4}})==Ticks{1,5,9},"repeat from appearance");
    check(renewals({{1,3},{6,9}})==Ticks{1,6},"independent volume starts");
    check(renewals({{1,11,false,5},{1,11,false,5}})==Ticks{1,2,6,7,11},"simultaneous repeats stagger");
    check(renewals({{1,11},{1,11}})==Ticks{1},"no repeat across ordinary simultaneous volumes");

    // Sonic group 6: three volumes from frame 10, end -2, reaction 5
    // with repeat 6. A clip restart inside the same sequence keeps time.
    const std::array step{BorgSwingSpan{10,{},true,6},BorgSwingSpan{10,{},true,6},BorgSwingSpan{10,{},true,6}};
    times={};Ticks restarted;
    for(unsigned tick=0;tick<26;++tick){
        for(unsigned i=0;i<step.size();++i){
            if(tick==22)times.leave_sequence(i,step[i]);
            times.follow(i,step[i],{Kind::Frames,10+(tick%10)});
        }
        if(times.pass(step))restarted.push_back(tick);
    }
    check(restarted==Ticks{0,1,6,7,12,13,18,19},"a loop preserves the repeat clock; exit closes all three");
}
