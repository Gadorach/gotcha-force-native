// Read-only cuts in the live original key-0 launch and flight callback.
#pragma once
#include "retail_live_type60.hpp"

namespace retail_type60_flight {
using namespace retail_live_type60;
using retail_remote_landing::observe_call;
inline constexpr u32 joint=caster+0x8D4+7*48,table=0x8033D250;
inline constexpr u32 matrix_point=0x8020B7A8,scale_vec=0x8020BA9C,initial_aim=0x80083D60;
inline constexpr u32 steer=0x80083AD4,turn_to=0x8006C440,after_motion=0x800833EC;

inline void vec(Memory& m,u32 base){
    for(unsigned k=0;k<3;++k)std::printf(" %08X",word(m,base+4*k));
}
// Export a one-based descriptor handle (0 means there is no lock).
inline unsigned receiver_slot(Memory& m,u32 lock){
    if(!lock)return 0;
    const auto base=word(m,victim+0x3FC)+32,descriptor=word(m,lock+0x28);
    if(word(m,lock+0x20)!=victim||descriptor<base||descriptor>=base+16*80||(descriptor-base)%80)
        fail("live type-60 lock left the normal target's descriptor bank");
    return (descriptor-base)/80+1;
}
inline void launch(const Module& mod,const Memory& before,Memory& joined,const CPUState& seed,unsigned arm,unsigned visit,
                   bool trace_norm=false,unsigned key=0){
    const auto transform=observe_call(mod,before,seed,joint,matrix_point,0x80144750);
    auto aim=observe_call(mod,before,seed,carrier,initial_aim,0x80144760);
    auto scale=observe_call(mod,before,seed,carrier+0x38,scale_vec,0x80144784);
    const auto lock=word(aim.ram,carrier+0xC8);
    const auto local=table+44*key+8;
    if(key>=4||transform.seed.gpr[4]!=local||transform.seed.gpr[5]!=carrier+0x20||
       aim.seed.gpr[4]!=caster||aim.seed.gpr[5]!=1||scale.seed.gpr[4]!=carrier+0x38||
       half(joined,carrier+0x1C)!=480||bool(lock)!=bool(arm)||word(joined,carrier+0xCC)!=(arm?victim:0))
        fail("live type-60 launch did not own its original joint, target or birth clock");
    if(lock!=word(aim.ram,caster+0xC8)||(lock&&word(aim.ram,lock+0x20)!=victim))
        fail("live type-60 launch lost its selected receiver shape");
    std::printf("type60-launch: %u %u %u %u %u %08X %08X",arm,visit,half(joined,carrier+0x1C),
                byte(joined,carrier+0x1CB),receiver_slot(aim.ram,lock),std::bit_cast<u32>(float(scale.seed.fpr[1])),word(joined,carrier+0x48));
    for(unsigned k=0;k<12;++k)std::printf(" %08X",word(aim.ram,joint+4*k));
    for(const auto at:{local,carrier+0x20,caster+0x518})vec(aim.ram,at);
    if(lock)vec(aim.ram,lock+0x64);
    else std::printf(" 00000000 00000000 00000000");
    for(unsigned k=0;k<3;++k)std::printf(" %08X",word(aim.ram,caster+0x8D4+48+8+16*k));
    vec(scale.ram,carrier+0x38);
    vec(joined,carrier+0x38);vec(joined,carrier+0x20);
    std::putchar('\n');
    if(trace_norm){
        auto outer=observe_call(mod,before,seed,carrier+0x38,0x8020BAB8,0x80144774);
        if(outer.seed.gpr[4]!=carrier+0x38||word(outer.ram,carrier+0xC8)!=lock)
            fail("birth normalization escaped the original launch aim");
        std::printf("type60-birth-aim: %u %u",arm,visit);
        vec(outer.ram,carrier+0x38);
        std::putchar('\n');
    }
}
struct AimUse {
    unsigned count=0;
    u32 point=0,operand=0;
    std::array<u32,3> velocity{};
    static void track(const CPUState& cpu,void* context){
        if(cpu.gpr[3]!=carrier||cpu.lr!=0x80083B54)return;
        auto& result=*static_cast<AimUse*>(context);
        ++result.count;
        result.point=cpu.gpr[4];
        result.operand=std::bit_cast<u32>(float(cpu.fpr[1]));
        for(unsigned i=0;i<3;++i)result.velocity[i]=be32(cpu.ram+carrier-GC_RAM_BASE+0x38+4*i);
    }
};
inline void flight(const Module& mod,Memory& before,Memory& joined,const CPUState& seed,unsigned arm,unsigned visit){
    auto scaled=observe_call(mod,before,seed,carrier+0x38,scale_vec,0x801448BC);
    auto turning=observe_call(mod,before,seed,carrier,steer,0x801448DC);
    auto normalized_again=observe_call(mod,before,seed,carrier+0x38,scale_vec,0x80083B18);
    auto moved=observe_call(mod,before,seed,carrier,after_motion,0x801448E4);
    const auto lock=word(turning.ram,carrier+0xC8);
    if(scaled.seed.gpr[4]!=carrier+0x38||normalized_again.seed.gpr[4]!=carrier+0x38||
       float(scaled.seed.fpr[1])!=float(normalized_again.seed.fpr[1])||turning.seed.gpr[4]!=2||byte(before,carrier+0x18)!=1||
       half(joined,carrier+0x1C)+1!=half(before,carrier+0x1C)||(lock&&word(turning.ram,lock+0x20)!=victim))
        fail("live type-60 flight changed its selected shape or paid-carrier visit");
    auto fork=before;auto cpu=seed;
    AimUse use;
    CallObservation selected{turn_to};selected.visit=AimUse::track;selected.context=&use;
    if(mod.run_to_or_return(cpu,fork,retail_scene_entry::dispatch,{0x80264290},&selected,1u<<20)||
       use.count!=unsigned(lock&&byte(turning.ram,carrier+0x1CB)==1)||
       (use.count&&(use.point!=lock+0x64||use.operand!=std::bit_cast<u32>(3.f))))
        fail("live type-60 steering escaped the current shape and countdown gate");
    std::printf("type60-flight: %u %u %u %u %u %u %u %u %u",arm,visit,
                receiver_slot(before,word(before,carrier+0xC8)),receiver_slot(turning.ram,lock),
                byte(turning.ram,carrier+0x1CB),byte(moved.ram,carrier+0x1CB),
                half(joined,carrier+0x1C),byte(joined,carrier+0x18),use.count);
    const auto hex=[](u32 data){std::printf(" %08X",data);};
    hex(word(before,carrier+0x44));hex(std::bit_cast<u32>(float(scaled.seed.fpr[1])));
    hex(std::bit_cast<u32>(float(turning.seed.fpr[1])));hex(word(joined,carrier+0x44));
    vec(scaled.ram,carrier+0x38);vec(turning.ram,carrier+0x38);
    vec(normalized_again.ram,carrier+0x38);
    if(use.count)for(const auto w:use.velocity)hex(w);
    else vec(moved.ram,carrier+0x38);
    vec(turning.ram,carrier+0x20);vec(moved.ram,carrier+0x38);vec(moved.ram,carrier+0x20);
    vec(joined,carrier+0x20);
    if(lock)vec(turning.ram,lock+0x64);
    else std::printf(" 00000000 00000000 00000000");
    std::putchar('\n');
}
} // namespace retail_type60_flight
