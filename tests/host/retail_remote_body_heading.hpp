// Observe source body-turn, travel and pose programs as separate consumers.
#pragma once
#include "retail_remote_landing.hpp"
#include "retail_remote_look_lifetime.hpp"

namespace retail_remote_body_heading {
using namespace retail_remote_look_lifetime;
inline constexpr u32 handler=0x8005CC00,begin_turn=0x80066EC0,step_turn=0x80066F1C,program=0x8004CD24;
inline constexpr u32 program_return=0x8005CD9C;

using Turn=std::array<u16,5>;
inline Turn turn(Memory& ram,u32 actor){
    return {u16(half(ram,actor+0x72)),u16(half(ram,actor+0x5AA)),u16(half(ram,actor+0x7E)),
            u16(half(ram,actor+0x5AC)),u16(half(ram,actor+0x5AE))};
}
inline void print_turn(const Turn& v){for(auto x:v)std::printf(" %04X",x);}

inline bool watched(unsigned visit){
    return (visit>=hits[1]&&visit<=lands[0])||visit==lands[1]+9||visit==lands[2]+9||visit==lands[0]+9;
}
inline void inspect_handler(const Module& mod,Inlets::Cut& cut,Memory& settled,unsigned visit,unsigned seat){
    const auto actor=actor0+seat*0x1E00;
    const bool first=visit==hits[seat];
    const auto before=turn(cut.ram,actor);
    if(*at(cut.ram,actor+0x544)!=unsigned(!first)||*at(cut.ram,actor+0x6FE)!=5||
       cut.seed.lr!=0x8005C708)
        fail("body-heading trace left the actual subtype-5 reaction dispatch");

    auto scratch=cut.ram;
    const auto observe=[&](u32 entry,u32 caller,retail_remote_landing::Inlet& result){
        result.target=actor;result.caller=caller;
        CallObservation seen{entry};seen.visit=retail_remote_landing::Inlet::capture;seen.context=&result;
        auto cpu=cut.seed;
        mod.run_observed(cpu,scratch,handler,seen,65536);
        if(seen.count!=1||result.ram.empty()||turn(scratch,actor)!=turn(settled,actor)||
           point(scratch,actor+0x20)!=point(settled,actor+0x20)||
           half(scratch,actor+0x1C6)!=half(settled,actor+0x1C6)||
           local_digest(scratch,actor)!=local_digest(settled,actor))
            fail("detached body-heading handler did not reproduce the retained visit");
    };
    std::printf("body-heading-inlet: %u %u",visit,seat);
    print_turn(before);print_turn(turn(settled,actor));std::putchar('\n');
    if(first){
        retail_remote_landing::Inlet split{};
        observe(begin_turn,0x8005CD70,split);
        if(split.seed.gpr[4]!=half(split.ram,actor+0x1B38))
            fail("source turn budget divisor did not come from the bound pose program");
        std::printf("body-heading-seed: %u %u %04X %02X %02X %02X %u",visit,seat,half(cut.ram,actor+0x284),
                    *at(cut.ram,actor+0x6FD),*at(cut.ram,actor+0x591),*at(split.ram,actor+0x1CF0),split.seed.gpr[4]);
        print_turn(turn(split.ram,actor));
        auto cpu=split.seed;mod.run(cpu,split.ram,begin_turn,65536);
        print_turn(turn(split.ram,actor));std::putchar('\n');
        scratch=cut.ram;
    }
    retail_remote_landing::Inlet step{};
    observe(step_turn,first?0x8005CD78:0x8005CD80,step);
    const auto step_in=turn(step.ram,actor);
    const auto rate=word(step.ram,actor+0x1DC8);
    if(visit==hits[seat]+1)for(unsigned arm=0;arm<3;++arm){
        auto control=step.ram;
        put_float(at(control,actor+0x1DC8),float(arm));
        auto cpu=step.seed;mod.run(cpu,control,step_turn,65536);
        if(point(control,actor+0x20)!=point(step.ram,actor+0x20)||
           half(control,actor+0x1C6)!=half(step.ram,actor+0x1C6)||
           local_digest(control,actor)!=local_digest(step.ram,actor))
            fail("body turn rate control edited the root, HP or sampled local pose");
        std::printf("body-heading-rate: %u %u %u %u",visit,seat,arm,cpu.gpr[3]);
        print_turn(turn(control,actor));std::putchar('\n');
    }
    auto cpu=step.seed;mod.run(cpu,step.ram,step_turn,65536);
    const auto step_out=turn(step.ram,actor);
    if(cpu.gpr[3]>1)fail("unexpected source turn-step status");
    std::printf("body-heading-turn: %u %u %08X %u",visit,seat,rate,cpu.gpr[3]);
    print_turn(step_in);print_turn(step_out);std::putchar('\n');
    if(first){
        if(step_out!=turn(settled,actor))fail("entry already had a later body-heading writer");
        return;
    }

    scratch=cut.ram;
    retail_remote_landing::Inlet pose{};
    observe(program,program_return,pose);
    if(turn(pose.ram,actor)!=step_out||pose.seed.gpr[4]!=15)
        fail("travel edited the body turn before the ordinary pose program");
    std::printf("body-heading-program: %u %u %02X %08X",visit,seat,*at(pose.ram,actor+0x579),
                word(pose.ram,actor+0x1CDC));
    print_turn(turn(pose.ram,actor));
    auto masked=(visit==hits[seat]+2)?pose.ram:Memory{};
    cpu=pose.seed;mod.run(cpu,pose.ram,program,65536);
    print_turn(turn(pose.ram,actor));std::putchar('\n');
    if(turn(pose.ram,actor)!=turn(settled,actor))
        fail("pose program was not the last body-heading writer of the subtype-5 visit");
    if(!masked.empty()){
        *at(masked,actor+0x579)&=~2u;
        cpu=pose.seed;mod.run(cpu,masked,program,65536);
        if(point(masked,actor+0x20)!=point(pose.ram,actor+0x20)||
           half(masked,actor+0x1C6)!=half(pose.ram,actor+0x1C6))
            fail("pose lane control changed travel or HP");
        std::printf("body-heading-mask: %u %u",visit,seat);print_turn(turn(masked,actor));std::putchar('\n');
    }
}

inline void observe(const Module& mod,const Memory& previous,Memory& end,const CPUState& seed,unsigned visit){
    if(!watched(visit))return;
    for(unsigned seat=0;seat<3;++seat)if(visit==lands[seat]+9){
        const auto actor=actor0+seat*0x1E00;
        auto recovery=retail_remote_landing::observe_call(mod,previous,seed,actor,0x8005D494,0x8005C708);
        if(*at(recovery.ram,actor+0x544)||*at(recovery.ram,actor+0x6FE)!=11)
            fail("body heading recovery copy left entry to subtype 11");
        const auto before=turn(recovery.ram,actor);
        auto cpu=recovery.seed;
        mod.run(cpu,recovery.ram,0x8005D494,65536);
        const auto after=turn(recovery.ram,actor);
        if(after!=turn(end,actor)||after[0]!=before[0]||after[4]!=after[0])
            fail("body heading did not feed travel yaw at recovery entry");
        std::printf("body-heading-recovery: %u %u",visit,seat);
        print_turn(before);print_turn(after);std::putchar('\n');
    }
    if(visit>lands[0])return;
    auto replay=previous;auto cpu=seed;
    Inlets cuts;
    CallObservation hook{handler};hook.visit=Inlets::capture;hook.context=&cuts;
    if(mod.run_to_or_return(cpu,replay,schedule::dispatch,{0x80264290},&hook,1u<<20))
        fail("body-heading coordinator replay did not return");
    for(unsigned seat=0;seat<3;++seat){
        auto& cut=cuts.cuts[seat];
        const auto actor=actor0+seat*0x1E00;
        if(cut.calls!=unsigned(hits[seat]<=visit&&visit<=lands[seat])||turn(replay,actor)!=turn(end,actor))
            fail("source reaction heading visit extent changed");
        if(cut.calls)inspect_handler(mod,cut,end,visit,seat);
    }
}
} // namespace retail_remote_body_heading
