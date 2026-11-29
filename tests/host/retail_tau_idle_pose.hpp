// Trace Tau's source idle locals before any world composition.
#pragma once
#include "retail_remote_pose_stages.hpp"

namespace retail_tau_idle_pose {
using namespace retail_remote_pose_stages;
inline constexpr u32 tau=actor0+0x3C00,remote=actor0+0x1E00;

inline void local_sample(Memory& ram){print(point(ram,tau+0x12E0));}
inline void series(const Module& mod,Memory ram,const CPUState& seed,u32 scene){
    constexpr unsigned visits=124;
    const auto next=[&](){
        const std::array before{word(ram,scene+168),word(ram,scene+172),word(ram,scene+176)};
        CPUState cpu=seed;CallObservation writes{contact::hp_write};
        if(mod.run_to_or_return(cpu,ram,schedule::dispatch,{0x80264290},&writes,1u<<20)||
           writes.count||word(ram,scene+168)!=before[0]+1||word(ram,scene+172)!=before[1]+1||
           word(ram,scene+176)!=before[2]+1)
            fail("Tau neutral idle copy did not return without HP writes");
    };
    const auto root=point(ram,tau+0x20);
    for(unsigned n=0;n<=visits;++n){
        if(n)next();
        if(point(ram,tau+0x20)!=root||half(ram,tau+0x1C6)!=60||half(ram,tau+0x20C)||
           half(ram,remote+0x774)!=6||half(ram,attack_count)!=2||!word(ram,tau+0x1AD4)||
           *at(ram,tau+0x5DA)!=1||*at(ram,tau+0x5DB)!=1){
            std::fprintf(stderr,"Tau neutral visit %u attack=%u stock=%u lane=%08X states=%u/%u\n",n,
                         half(ram,attack_count),half(ram,remote+0x774),word(ram,tau+0x1AD4),
                         *at(ram,tau+0x5DA),*at(ram,tau+0x5DB));
            fail("Tau neutral idle copy left the two paid carriers or ordinary pose inlet");
        }
        std::printf("tau-idle-visit: %u %08X %08X %08X %016llX",n,word(ram,tau+0x1AD4),
                    word(ram,tau+0x1CDC),word(ram,tau+0x1AE0),
                    static_cast<unsigned long long>(local_digest(ram,tau)));
        local_sample(ram);std::putchar('\n');
    }
}

inline void observe(const Module& mod,const Memory& previous,Memory& pair,const CPUState& seed,unsigned visit){
    auto walk=previous;
    const auto capture=[&](Memory& ram){
        auto cpu=seed;
        Inlets stages;
        CallObservation pick{publisher};pick.visit=Inlets::capture;pick.context=&stages;
        if(mod.run_to_or_return(cpu,ram,schedule::dispatch,{world_pairs,0x80264290},&pick,1u<<20)!=world_pairs||
           cpu.lr!=0x8002C4D0||stages.cuts[2].calls!=1||stages.cuts[2].seed.lr!=0x80054164)
            fail("Tau idle comparison did not capture the ordinary publisher before the pair pass");
        return std::move(stages.cuts[2].ram);
    };
    auto native_source=capture(walk);
    if(local_digest(native_source,tau)!=local_digest(pair,tau)||local_digest(walk,tau)!=local_digest(pair,tau))
        fail("Tau idle sample was not retained from publisher inlet to pair");
    const auto config=word(native_source,tau+0x4B0);
    std::printf("tau-idle-scale-bank: %u %08X",visit,config);
    for(unsigned k=0x58;k<=0x68;k+=4)std::printf(" %08X",word(native_source,config+k));
    for(unsigned k=0x1DD4;k<=0x1DE0;k+=4)std::printf(" %08X",word(native_source,tau+k));
    std::putchar('\n');
    for(unsigned lane=0;lane<2;++lane){
        const auto p=tau+0x1AD4+64*lane;
        const unsigned index=*at(native_source,p+50);
        if(index!=1||!word(native_source,p)||*at(native_source,p+53))
            fail("Tau idle publisher does not use the admitted scale slot and local buffer");
        std::printf("tau-idle-selection: %u %u %u %08X %08X\n",visit,lane,index,word(native_source,p+8),word(native_source,p+12));
    }
    // The translated lane callbacks can fuse the sampled joint call.
    // Change only the selected scalar before the actual coordinator visit
    // in a discarded copy; stop after publishing and before hit admission.
    auto unity=previous;
    put_float(at(unity,tau+0x1DD8),1.f);
    auto raw_source=capture(unity);
    if(word(raw_source,tau+0x1DD8)!=0x3F800000||point(raw_source,tau+0x20)!=point(native_source,tau+0x20)||
       half(raw_source,tau+0x1C6)!=half(native_source,tau+0x1C6)||
       local_digest(raw_source,tau)!=local_digest(unity,tau)||
       word(raw_source,tau+0x1AE0)!=word(native_source,tau+0x1AE0))
        fail("Tau unity control changed the publisher root, health or sample time");
    for(unsigned bone=0;bone<20;++bone){
        for(unsigned q=0;q<4;++q)if(word(native_source,tau+0xED4+16*bone+4*q)!=word(raw_source,tau+0xED4+16*bone+4*q))
            fail("translation scale changed a local quaternion");
        for(unsigned k:{0x12D4u,0x15D4u})if((bone!=1||k!=0x12D4)&&point(native_source,tau+k+12*bone)!=point(raw_source,tau+k+12*bone))
            fail("translation scale control escaped joint one translation");
    }
    std::printf("tau-idle-unity: %u",visit);local_sample(native_source);local_sample(raw_source);std::putchar('\n');
}
} // namespace retail_tau_idle_pose
