// Contact-angle inlet for the three naturally admitted key-20 body hits.
#pragma once
#include "retail_remote_area_pair.hpp"

namespace retail_remote_area_reaction {
using namespace retail_remote_area_pair;
inline constexpr u32 entry=0x800300BC,atan_angle=0x800452A0,row=0x802C49E8;

struct Angles {
    std::array<u32,4> inputs{};
    unsigned count=0;
    static void observe(const CPUState& cpu,void* context){
        auto& result=*static_cast<Angles*>(context);
        if(result.count>=2||cpu.lr!=(result.count?0x800302AC:0x8003029C))
            fail("area reaction did not use the two expected angle calls");
        for(unsigned i=0;i<2;++i)result.inputs[2*result.count+i]=std::bit_cast<u32>(float(cpu.fpr[1+i]));
        ++result.count;
    }
};

inline void probe(const Module& mod,Memory& pair,const CPUState& inlet,Memory& retained,
                  unsigned visit,unsigned seat,u32 attack){
    auto at_angle=pair;
    auto cpu=inlet;
    const auto receiver=actor0+seat*0x1E00,owner=actor0+0x1E00;
    // The direction call stays inside one translated chunk. Observe both
    // cross-chunk angle calls and stop before the later amount calculation.
    Angles accepted;
    CallObservation observed{atan_angle};observed.visit=Angles::observe;observed.context=&accepted;
    const auto cut=mod.run_to_or_return(cpu,at_angle,contact::pair_pass,{contact::amount_entry},&observed,65536);
    if(cut!=contact::amount_entry||cpu.lr!=0x8002F10C||cpu.gpr[20]!=attack||cpu.gpr[3]!=row||
       cpu.gpr[5]!=receiver||accepted.count!=2||*at(at_angle,row+0x0E)!=1)
        fail("area reaction missed the real accepted mode-1 inlet");
    const auto source=word(at_angle,attack+0x20),target=cpu.gpr[21];
    unsigned ordinal=0;
    const auto count=half(at_angle,contact::receiver_count);
    if(count>receiver_slots+1)fail("area reaction receiver budget");
    while(ordinal<count&&word(at_angle,contact::receiver_registry+4*ordinal)!=target)++ordinal;
    if(ordinal>=count||word(at_angle,target+0x20)!=receiver||
       word(at_angle,attack+0x24)!=owner||word(at_angle,source+0x90)!=owner||source==owner||
       half(at_angle,source+0x26C)!=3||half(at_angle,receiver+0x1C6)!=half(pair,receiver+0x1C6)||
       word(at_angle,attack+0x2C)+24u*(*at(at_angle,attack+0x11))!=row||
       *at(at_angle,row+0x14)!=0||*at(at_angle,row+0x15)!=32||(*at(at_angle,receiver+0x1DA)&2))
        fail("area angle inlet escaped the selected ordinary body or area row");
    const auto pristine_cpu=cpu;
    std::printf("remote-reaction-inlet: %u %u %u %u %u",visit,seat,ordinal,
                half(at_angle,receiver+0x1C6),half(at_angle,receiver+0x20C));
    for(u32 address:{source+0x20,receiver+0x20,attack+0x64,target+0x64,owner+0x20})
        print(point(at_angle,address));
    std::putchar('\n');

    // Run only the angle leaf from this point. No pair rerun, damage
    // selection, HP writer, movement, or look publisher runs on these copies.
    for(unsigned arm=0;arm<8;++arm){
        if(arm==7&&receiver==owner)continue; // the self receiver is the owner
        auto fork=at_angle;
        cpu=pristine_cpu;cpu.gpr[3]=attack;cpu.gpr[4]=target;cpu.gpr[5]=1;
        if(arm==1)put_float(at(fork,target+0x68),256); // only the shape centre
        if(arm==2)put16(at(fork,receiver+0x72),u16(half(fork,receiver+0x72)+16384));
        if(arm==3)put_float(at(fork,receiver+0x24),64);
        if(arm==4){
            *at(fork,row+0x14)=0xFF;
            *at(fork,row+0x15)=0xE0;
        }
        if(arm==5)std::memcpy(at(fork,receiver+0x20),at(fork,source+0x20),12);
        if(arm==6)cpu.gpr[5]=3;
        if(arm==7)put_float(at(fork,owner+0x24),256);
        const auto root=point(fork,receiver+0x20),old_pose=point(fork,receiver+0x44);
        const auto hp=half(fork,receiver+0x1C6),token=half(fork,receiver+0x20C);
        Angles angles;
        CallObservation calls{atan_angle};calls.visit=Angles::observe;calls.context=&angles;
        mod.run_observed(cpu,fork,entry,calls,65536);
        const auto yaw=half(fork,receiver+0x284),pitch=half(fork,receiver+0x282);
        if(angles.count!=2||hp!=half(fork,receiver+0x1C6)||token!=half(fork,receiver+0x20C)||
           root!=point(fork,receiver+0x20)||old_pose!=point(fork,receiver+0x44)||
           (!arm&&(angles.inputs!=accepted.inputs||yaw!=half(at_angle,receiver+0x284)||
                   pitch!=half(at_angle,receiver+0x282)||yaw!=half(retained,receiver+0x284)||pitch!=half(retained,receiver+0x282))))
            fail("area angle leaf crossed its isolated writer boundary");
        std::printf("remote-reaction-arm: %u %u",visit,arm);
        for(auto word:angles.inputs)std::printf(" %08X",word);
        std::printf(" %04X %04X\n",yaw,pitch);
    }
}
} // namespace retail_remote_area_reaction
