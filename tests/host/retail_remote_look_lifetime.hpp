// Trace the recurring look-tail reset without promoting it to a gameplay clock.
#pragma once
#include "retail_remote_look_carry.hpp"

namespace retail_remote_look_lifetime {
using namespace retail_remote_look_carry;
inline constexpr u32 recurring=0x01000000,exit_recovery=0x8006A474;
inline constexpr std::array<unsigned,3> hits{8,2,3},lands{57,49,52},returns{72,64,67};

struct Ordinary {
    struct Inlet {unsigned count=0;u32 flags=0;u8 lower=0,subtype=0,pose=0;Joint cache{};};
    std::array<Inlet,3> actors{};
    static void observe(const CPUState& cpu,void* context){
        const auto owner=cpu.gpr[3];
        if(owner<actor0||owner>actor0+0x3C00||(owner-actor0)%0x1E00)
            fail("look lifetime publisher reached a foreign actor");
        if(cpu.lr==0x80046700)return; // the distinct post-pair wrapper
        auto& in=static_cast<Ordinary*>(context)->actors[(owner-actor0)/0x1E00];
        if(cpu.lr!=0x80054164||++in.count!=1)
            fail("look lifetime missed exact ordinary publisher");
        const auto* body=cpu.ram+owner-GC_RAM_BASE;
        if(body[0x4A0]||body[0x661]||body[0x660]||body[0x741]||
           (body[0x1D98]&0xF0)==0x10||body[0x18]!=1||
           (cpu.ram[schedule::scene+0xD2-GC_RAM_BASE]&body[0x3E5]))
            fail("look lifetime reached a suppressed or special publisher");
        in.flags=be32(body+0x5E0);in.lower=body[0x5DB];in.subtype=body[0x6FE];in.pose=body[0x1D98];
        for(unsigned i=0;i<3;++i)in.cache[i]=u16(body[0x191C+2*i]<<8|body[0x191D+2*i]);
    }
};

inline Inlets::Cut capture(const Module& mod,const Memory& previous,const CPUState& seed,u32 entry,unsigned seat,u32 caller){
    auto copy=previous;auto cpu=seed;
    Inlets cuts;
    CallObservation hook{entry};hook.visit=Inlets::capture;hook.context=&cuts;
    if(mod.run_to_or_return(cpu,copy,schedule::dispatch,{0x80264290},&hook,1u<<20))
        fail("look lifetime control did not return");
    auto& cut=cuts.cuts[seat];
    if(cut.calls!=1||cut.seed.lr!=caller)fail("look lifetime lost the scoped writer inlet");
    return std::move(cut);
}

inline void writers(const Module& mod,const Memory& previous,Memory& retained,const CPUState& seed,
                    unsigned visit,unsigned seat,const Ordinary::Inlet& regular){
    const auto actor=actor0+seat*0x1E00;
    const bool set=visit==hits[seat];
    auto written=capture(mod,previous,seed,set?hit_reset:exit_recovery,seat,set?0x8002C6C4:0x8005D9B4);
    const auto before=word(written.ram,actor+0x5E0);
    const auto lower=*at(written.ram,actor+0x5DB);
    const auto subtype=*at(written.ram,actor+0x6FE);
    const auto done=*at(written.ram,actor+0x1D0E);
    auto cpu=written.seed;
    mod.run(cpu,written.ram,set?hit_reset:exit_recovery,65536);
    const auto after=word(written.ram,actor+0x5E0);
    const auto next_lower=*at(written.ram,actor+0x5DB);
    if(half(written.ram,actor+0x1C6)!=half(retained,actor+0x1C6)||
       half(written.ram,actor+0x20C)!=half(retained,actor+0x20C))
        fail("look lifetime writer replay changed the admitted HP or token");
    if(set){
        auto late=capture(mod,previous,seed,0x800466DC,seat,0x8002C88C);
        if((before&recurring)||(regular.flags&recurring)||!(after&recurring)||
           word(late.ram,actor+0x5E0)!=after)fail("look lifetime setter did not reach the late pose");
    }else if(!(before&recurring)||after!=(before&0x00FF0003u)||after!=regular.flags||
              lower!=0x3E||subtype!=11||!done||next_lower!=1||regular.lower!=1)
        fail("look lifetime clear was not the subtype-11 recovery return");
    std::printf("look-lifetime-writer: %u %u %08X %08X %02X %02X %02X %02X\n",visit,seat,written.seed.lr,
                before,lower,subtype,done,next_lower);
    std::printf("look-lifetime-written: %u %u %08X\n",visit,seat,after);
}

inline void tail_controls(const Module& mod,const Memory& previous,const CPUState& seed,unsigned visit,unsigned seat,
                          const Ordinary::Inlet& regular){
    const auto owner=actor0+seat*0x1E00;
    auto stage=capture(mod,previous,seed,publisher,seat,0x80054164);
    stage_world(mod,stage.seed,stage.ram,owner);
    const auto orig=word(stage.ram,owner+0x5E0);
    if(orig!=regular.flags||*at(stage.ram,owner+0x18)!=1)
        fail("look lifetime moved the selected flag out of its pose publication");
    for(unsigned arm=0;arm<2;++arm){
        auto fork=stage.ram;
        // Equal nonzero XY inputs and a forced no-aim branch. Compare only
        // the effect of the recurring bit, not target selection.
        put32(at(fork,owner+0x5E0),(orig&~recurring)|(arm?recurring:0u)|1u);
        put16(at(fork,owner+0x191C),0x1000);put16(at(fork,owner+0x191E),0xE000);
        put16(at(fork,owner+0x1920),0x0123);
        auto cpu=stage.seed;mod.run(cpu,fork,look,65536);
        for(unsigned i=0;i<20;++i)
            if(matrix(fork,pose_address(owner,i))!=matrix(stage.ram,pose_address(owner,i)))
                fail("tail lifetime control retrofitted a current matrix");
        if(point(fork,owner+0x20)!=point(stage.ram,owner+0x20)||
           half(fork,owner+0x72)!=half(stage.ram,owner+0x72)||
           half(fork,owner+0x1C6)!=half(stage.ram,owner+0x1C6)||
           local_digest(fork,owner)!=local_digest(stage.ram,owner))
            fail("tail lifetime control changed root, heading, HP or local pose");
        std::printf("look-lifetime-tail: %u %u %u",visit,seat,arm);
        print_joint(joint(fork,owner));std::putchar('\n');
    }
}

inline void recovery_program_gate(const Module& mod,const Memory& previous,const CPUState& seed,unsigned visit,unsigned seat){
    constexpr u32 recovery=0x8005D494;
    const auto owner=actor0+seat*0x1E00;
    const bool early=visit<returns[seat];
    auto cut=capture(mod,previous,seed,recovery,seat,0x8005C708);
    if(*at(cut.ram,owner+0x1D0E)||!(*at(cut.ram,owner+0x579)&2)||
       !(word(cut.ram,owner+0x5E0)&recurring))
        fail("look lifetime control needs a running, unfinished recovery program");
    for(unsigned arm=0;arm<2;++arm){
        auto fork=cut.ram;
        if(arm){
            if(early)*at(fork,owner+0x1D0E)=1;
            else *at(fork,owner+0x579)&=~2u;
        }
        auto cpu=cut.seed;mod.run(cpu,fork,recovery,65536);
        const auto flags=word(fork,owner+0x5E0);
        const auto lower=*at(fork,owner+0x5DB);
        const bool waiting=early!=bool(arm);
        if(bool(flags&recurring)!=waiting||lower!=(waiting?0x3E:1)||
           half(fork,owner+0x1C6)!=half(cut.ram,owner+0x1C6)||
           half(fork,owner+0x20C)!=half(cut.ram,owner+0x20C))
            fail("recurring look bit did not follow the recovery program's return");
        std::printf("look-lifetime-program: %u %u %u %08X %02X\n",visit,seat,arm,flags,lower);
    }
}

inline void observe(const Module& mod,const Memory& previous,Memory& finished,const CPUState& seed,unsigned visit){
    auto fork=previous;auto cpu=seed;
    Ordinary views;
    CallObservation published{publisher};published.visit=Ordinary::observe;published.context=&views;
    if(mod.run_to_or_return(cpu,fork,schedule::dispatch,{0x80264290},&published,1u<<20))
        fail("look lifetime replay did not return");
    for(unsigned seat=0;seat<3;++seat){
        const auto owner=actor0+seat*0x1E00;
        const auto& in=views.actors[seat];
        const auto end=word(finished,owner+0x5E0);
        if(in.count!=1||end!=word(fork,owner+0x5E0)||joint(finished,owner)!=joint(fork,owner)||
           half(finished,owner+0x1C6)!=half(fork,owner+0x1C6)||
           point(finished,owner+0x20)!=point(fork,owner+0x20)||
           local_digest(finished,owner)!=local_digest(fork,owner))
            fail("look lifetime observation changed the retained visit");
        std::printf("look-lifetime-visit: %u %u %08X %08X %02X %02X %02X",visit,seat,in.flags,end,in.lower,in.subtype,in.pose);
        print_joint(in.cache);print_joint(joint(finished,owner));std::putchar('\n');
        if(visit==hits[seat]||visit==returns[seat])writers(mod,previous,finished,seed,visit,seat,in);
        if(visit==hits[seat]+1||visit==lands[seat]+1||visit==lands[seat]+10||visit==returns[seat])
            tail_controls(mod,previous,seed,visit,seat,in);
        if(visit==lands[seat]+11||visit==returns[seat])
            recovery_program_gate(mod,previous,seed,visit,seat);
    }
}
} // namespace retail_remote_look_lifetime
