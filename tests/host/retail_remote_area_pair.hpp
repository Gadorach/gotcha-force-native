// Original key-20 narrow collision on loaded, published shapes.
#pragma once
#include "retail_world_moving_receiver.hpp"
#include <algorithm>

namespace retail_remote_area_pair {
using namespace retail_world_moving_receiver;
inline constexpr u32 attack_scratch=0x803B04D0,receiver_scratch=0x803B0368;
inline constexpr u32 relation=0x8002FD7C,broad=0x80039F6C;
inline constexpr unsigned scratch_bytes=360,receiver_slots=20;
using Registry=std::array<u32,receiver_slots>;

struct KernelInputs {
    u32 mask=0;
    std::array<std::array<u8,2*scratch_bytes>,receiver_slots> operands{};
};
struct Trace {
    u32 first,second,kernel;
    const Registry& receivers;
    KernelInputs positive,second_area;
    static void observe(const CPUState& cpu,void* context){
        auto& trace=*static_cast<Trace*>(context);
        const auto source=cpu.gpr[27],target=cpu.gpr[26];
        if(source!=trace.second&&(!trace.first||source!=trace.first))
            fail("Remote narrow pass reached an unqualified attack");
        const auto found=std::find(trace.receivers.begin(),trace.receivers.end(),target);
        if(found==trace.receivers.end()||cpu.lr!=0x800304F0||
           cpu.gpr[3]!=attack_scratch||cpu.gpr[4]!=receiver_scratch)
            fail("Remote narrow arguments escaped the ordinary pair and shape registry");
        const auto read=[&](u32 address){return be32(cpu.ram+address-GC_RAM_BASE);};
        if(read(attack_scratch)||read(receiver_scratch)!=unsigned(trace.kernel==sphere_capsule)*2)
            fail("Remote narrow category changed");
        for(unsigned axis=0;axis<3;++axis)
            if(read(attack_scratch+12+4*axis)!=read(source+0x64+4*axis)||
               read(receiver_scratch+12+4*axis)!=read(target+0x64+4*axis))
                fail("Remote narrow pass did not consume the current published centres");
        const auto i=unsigned(found-trace.receivers.begin());
        const u32 bit=1u<<i;
        auto& lane=source==trace.second?trace.second_area:trace.positive;
        if(lane.mask&bit)fail("Remote narrow pair repeated the same receiving descriptor");
        lane.mask|=bit;
        auto& args=lane.operands[i];
        std::memcpy(args.data(),cpu.ram+attack_scratch-GC_RAM_BASE,scratch_bytes);
        std::memcpy(args.data()+scratch_bytes,cpu.ram+receiver_scratch-GC_RAM_BASE,scratch_bytes);
    }
};

inline u32 accepted(const Module& mod,Memory& scratch,const CPUState& inlet,u32 kernel,const KernelInputs& inputs){
    u32 mask=0;
    for(unsigned i=0;i<receiver_slots;++i)if(inputs.mask&(1u<<i)){
        const auto& args=inputs.operands[i];
        std::memcpy(at(scratch,attack_scratch),args.data(),scratch_bytes);
        std::memcpy(at(scratch,receiver_scratch),args.data()+scratch_bytes,scratch_bytes);
        auto cpu=inlet;cpu.gpr[3]=attack_scratch;cpu.gpr[4]=receiver_scratch;
        mod.run(cpu,scratch,kernel,4096);
        if(cpu.gpr[3])mask|=1u<<i;
    }
    return mask;
}

inline void shifted_control(const Module& mod,Memory fork,const CPUState& inlet,const Registry& receivers,u32 second){
    const auto first=receivers.front(),source=word(fork,second+0x20),hp=half(fork,actor0+0x1C6);
    if(word(fork,first+0x20)!=actor0||word(fork,first+0x58)!=2||hp!=163||
       half(fork,source+0x26C)!=4||half(fork,actor0+0x20C)!=3)
        fail("Remote shifted control needs the same token-4 area and previously hit Sasuke");
    // In the discarded pair-only copy, move only the published sphere's
    // current/previous centres onto a Sasuke capsule endpoint. Do not move
    // an actor, change the radius, clear a token, or publish another shape.
    const auto old=point(fork,second+0x64),centre=point(fork,first+0x8C);
    if(old==centre)fail("Remote shifted control did not move the sphere");
    for(u32 offset:{0x64u,0x70u})for(unsigned i=0;i<3;++i)
        put32(at(fork,second+offset+4*i),centre[i]);
    auto writer=fork;auto cpu=inlet;
    CallObservation amount{contact::amount_entry},hits{contact::hp_write};
    mod.run_observed(cpu,fork,world_pairs,amount,65536);
    cpu=inlet;mod.run_observed(cpu,writer,world_pairs,hits,65536);
    if(amount.count!=1||amount.caller!=0x8002F108||amount.arguments[0]!=0x802C49E8||
       amount.arguments[1]!=source||amount.arguments[2]!=actor0||
       hits.count!=1||hits.caller!=0x8002F1D8||hits.arguments[0]!=actor0||hits.arguments[1]!=17||
       half(writer,actor0+0x1C6)!=146||half(writer,actor0+0x20E)!=4||
       half(writer,actor1+0x1C6)!=216||half(writer,actor1+0x1E00+0x1C6)!=56)
        fail("Remote geometry-only control did not join token 4 to the original amount and HP writer");
    std::printf("remote-narrow-shift:");print(old);print(centre);std::printf(" 4 0 163 17 146\n");
}

inline void probe(const Module& mod,Memory pair,const CPUState& inlet,u32 first,u32 second,
                  unsigned arm,unsigned visit){
    const bool both=visit<18;
    if(inlet.lr!=0x8002C4D0||half(pair,attack_count)!=1u+both||word(pair,attacks)!=second||
       (both&&word(pair,attacks+4)!=first)||half(pair,contact::receiver_count)!=receiver_slots||
       half(pair,word(pair,second+0x20)+0x26C)!=4)
        fail("Remote narrow proof needs the natural published area order and exact body registry");
    Registry receivers{};
    u32 both_helpers=0;
    for(unsigned i=0;i<receivers.size();++i){
        const auto target=word(pair,contact::receiver_registry+4*i);
        slot(target);
        const auto body=word(pair,target+0x20);
        if(body!=(i<9?actor0:i<18?actor1:actor1+0x1E00)||
           std::find(receivers.begin(),receivers.begin()+i,target)!=receivers.begin()+i)
            fail("Remote narrow proof received a foreign or duplicate body shape");
        receivers[i]=target;
        auto cpu=inlet;cpu.gpr[3]=second;cpu.gpr[4]=target;cpu.gpr[5]=2;
        mod.run(cpu,pair,relation,4096);
        if(!cpu.gpr[3])continue;
        cpu=inlet;cpu.gpr[3]=second+0x58;cpu.gpr[4]=target+0x58;
        mod.run(cpu,pair,broad,4096);
        if(cpu.gpr[3])both_helpers|=1u<<i;
    }
    struct Result {u32 attempts,success,first_attempts,first_success;};
    const auto replay=[&](u32 kernel){
        auto fork=pair;auto cpu=inlet;
        Trace trace{both?first:0,second,kernel,receivers,{},{}};
        CallObservation observation{kernel};observation.visit=Trace::observe;observation.context=&trace;
        mod.run_observed(cpu,fork,world_pairs,observation,65536);
        if(half(fork,actor0+0x1C6)!=(visit==7?180u:163u)||
           half(fork,actor1+0x1C6)!=216||half(fork,actor1+0x1E00+0x1C6)!=56)
            fail("Remote narrow observation changed the normal pair's HP result");
        fork=pair;
        return Result{trace.second_area.mask,accepted(mod,fork,inlet,kernel,trace.second_area),
                      trace.positive.mask,visit==8?accepted(mod,fork,inlet,kernel,trace.positive):0};
    };
    const auto spheres=replay(sphere_sphere),capsules=replay(sphere_capsule);
    if((spheres.attempts|capsules.attempts)!=both_helpers||(spheres.attempts&capsules.attempts)||
       spheres.success||capsules.success)
        fail("Remote second-area no-hit was not explained by the observed narrow geometry");
    std::printf("remote-narrow-visit: %u %u %08X %05X %05X %05X %05X\n",arm,visit,word(pair,second+0x7C),
                both_helpers,spheres.attempts,capsules.attempts,spheres.success|capsules.success);
    if(visit==8)
        std::printf("remote-narrow-first: %u 8 %05X %05X %05X\n",arm,spheres.first_attempts,
                    capsules.first_attempts,spheres.first_success|capsules.first_success);
    if(visit==19&&arm==0)shifted_control(mod,pair,inlet,receivers,second);
}
} // namespace retail_remote_area_pair
