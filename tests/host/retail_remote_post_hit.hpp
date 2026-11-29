// Continuous actor state from the unedited three-body key-20 replay.
#pragma once
#include "retail_remote_idle_pose.hpp"
#include "retail_remote_area_pair.hpp"
#include "retail_remote_landing.hpp"
#include "retail_remote_look_lifetime.hpp"
#include "retail_remote_body_heading.hpp"

namespace retail_remote_post_hit {
using namespace retail_remote_area_pair;

inline void stamp(Memory& ram,unsigned visit,unsigned seat,unsigned stage){
    const u32 actor=actor0+seat*0x1E00;
    std::printf("remote-post-hit: %u %u %u %u %u",visit,seat,stage,
                half(ram,actor+0x1C6),half(ram,actor+0x20C));
    for(unsigned k=0x20;k<=0x54;k+=4)std::printf(" %08X",word(ram,actor+k));
    for(unsigned k:{0x70u,0x72u,0x74u,0x282u,0x284u,0x5AAu,0x5AEu})
        std::printf(" %04X",half(ram,actor+k));
    for(unsigned k:{0x1DAu,0x1DBu,0x2AEu,0x2AFu,0x5DAu,0x5DBu,0x71Au,0x71Cu,0x1D98u,0x544u,0x6FDu,0x6FEu,0x702u})
        std::printf(" %02X",*at(ram,actor+k));
    for(unsigned k:{0x5E0u,0x5F4u,0x1AD4u,0x1B14u,0x1CDCu,0x1D58u,0x1D60u,0x1DC8u,0x1DCCu,
                    0x5F8u,0x1D9Cu,0x12E4u,0x680u})
        std::printf(" %08X",word(ram,actor+k));
    std::printf(" %016llX\n",static_cast<unsigned long long>(retail_remote_idle_pose::local_digest(ram,actor)));
}
inline void after_visit(Memory& ram,unsigned visit){
    for(unsigned seat=0;seat<3;++seat)stamp(ram,visit,seat,2);
}
inline void neutral_tail(const Module& mod,Memory& ram,const CPUState& seed,u32 scene,bool inspect_landing=false,
                          bool inspect_program=false,bool inspect_look_lifetime=false,bool inspect_body_heading=false){
    // Separate returning continuation after the area resources have retired.
    const auto hp=[&](){
        return std::array{half(ram,actor0+0x1C6),half(ram,actor0+0x1E00+0x1C6),half(ram,actor0+0x3C00+0x1C6)};
    };
    const auto admitted=hp();
    for(unsigned visit=57;visit<=100;++visit){
        auto cpu=seed;
        const bool probe=inspect_landing&&retail_remote_landing::watched(visit);
        const bool heading=inspect_body_heading&&retail_remote_body_heading::watched(visit);
        const auto previous=(probe||inspect_look_lifetime||heading)?ram:Memory{};
        const std::array prior{word(ram,scene+168),word(ram,scene+172),word(ram,scene+176)};
        CallObservation writes{contact::hp_write};
        const auto cut=mod.run_to_or_return(cpu,ram,schedule::dispatch,{0x80264290},&writes,1u<<20);
        if(cut||
           word(ram,scene+168)!=prior[0]+1||word(ram,scene+172)!=prior[1]+1||word(ram,scene+176)!=prior[2]+1||
           writes.count||hp()!=admitted||half(ram,attack_count)||half(ram,contact::receiver_count)>20){
            std::fprintf(stderr,"post-hit tail visit=%u cut=%08X writes=%u attack=%u receivers=%u\n",
                         visit,cut,writes.count,half(ram,attack_count),half(ram,contact::receiver_count));
            fail("post-hit tail left the returning neutral layout or produced new contact");
        }
        after_visit(ram,visit);
        if(probe)retail_remote_landing::observe(mod,previous,ram,seed,visit,inspect_program);
        if(inspect_look_lifetime)retail_remote_look_lifetime::observe(mod,previous,ram,seed,visit);
        if(heading)retail_remote_body_heading::observe(mod,previous,ram,seed,visit);
    }
}
inline void launch_joins(const Module& mod,Memory& retained,const CPUState& seed,unsigned visit,unsigned seat){
    constexpr u32 seed_velocity=0x8005ED38,move=0x80067310;
    const u32 actor=actor0+seat*0x1E00;
    const auto kind=*at(retained,actor+0x6FE);
    if(kind!=5)fail("post-hit launch joined only for the ordinary subtype 5");
    const auto row=word(retained,0x802D35A4+4*kind);
    const auto power=std::abs(int(std::bit_cast<s8>(*at(retained,actor+0x702))));
    const auto index=std::min(15,power+((*at(retained,actor+0x6FD)&0x80)?2:0));
    const u32 magnitude=word(retained,0x802D3664+4*index);
    auto fork=retained;auto cpu=seed;
    for(unsigned k=0x44;k<=0x50;k+=4)put32(at(fork,actor+k),0);
    cpu.gpr[3]=actor;
    mod.run(cpu,fork,seed_velocity,65536);
    for(unsigned k=0x44;k<=0x50;k+=4)if(word(fork,actor+k)!=word(retained,actor+k))
        fail("post-hit scalar launch leaf did not reproduce the consumed seed");
    // Read the table-driven trig results independently of world integration.
    const auto trig=[&](u32 entry,s16 angle){
        auto call=seed;call.gpr[3]=u32(s32(angle));mod.run(call,fork,entry,65536);
        return std::bit_cast<u32>(float(call.fpr[1]));
    };
    const auto yaw=std::bit_cast<s16>(u16(half(retained,actor+0x5AE)));
    const auto pitch=std::bit_cast<s16>(u16(0-half(retained,actor+0x282)));
    const std::array axes{trig(0x80045204,yaw),trig(0x80045238,yaw),
                          trig(0x80045238,pitch),trig(0x80045204,pitch)};
    std::printf("post-hit-launch-join: %u %u %08X %d %08X",visit,seat,row,index,magnitude);
    for(auto a:axes)std::printf(" %08X",a);
    std::putchar('\n');
    for(unsigned arm=0;arm<3;++arm){
        fork=retained;
        const auto field=actor+(arm==1?0x72:0x5AE);
        if(arm)put16(at(fork,field),u16(half(retained,field)+16384u));
        cpu=seed;cpu.gpr[3]=actor;cpu.gpr[4]=u32(s32(std::bit_cast<s16>(u16(half(fork,actor+0x5AE)))));cpu.fpr[1]=1;
        mod.run(cpu,fork,move,65536);
        if(half(fork,actor+0x1C6)!=half(retained,actor+0x1C6)||
           retail_remote_idle_pose::local_digest(fork,actor)!=retail_remote_idle_pose::local_digest(retained,actor))
            fail("post-hit root-only fork changed HP or local pose");
        std::printf("post-hit-move-control: %u %u %u",visit,seat,arm);
        print(point(fork,actor+0x20));std::putchar('\n');
    }
}
struct Route {
    u32 actor;
    unsigned count=0;
    static void visit(const CPUState& cpu,void* context){
        auto& route=*static_cast<Route*>(context);
        if(cpu.gpr[3]!=route.actor)return;
        const auto* body=cpu.ram+route.actor-GC_RAM_BASE;
        if(body[0x544]||body[0x5DB]!=0x3E||cpu.lr!=0x8005C708)
            fail("post-hit reaction handler entered outside the new lower-state inlet");
        ++route.count;
    }
};
inline void pair(const Module& mod,const Memory& previous,Memory& before,const CPUState& inlet,
                 Memory& retained,unsigned visit,unsigned seat){
    const auto actor=actor0+seat*0x1E00;
    stamp(before,visit,seat,0);
    auto fork=before;auto cpu=inlet;
    CallObservation hits{contact::hp_write};
    mod.run_observed(cpu,fork,contact::pair_pass,hits,65536);
    if(hits.count!=1||hits.first_arguments[0]!=actor||hits.caller!=0x8002F1D8||
       half(fork,actor+0x20C)!=3||half(retained,actor+0x1C6)!=half(fork,actor+0x1C6))
        fail("post-hit phase probe crossed the single ordinary HP writer");
    stamp(fork,visit,seat,1);
    launch_joins(mod,retained,inlet,visit,seat);
    {
        auto replay=previous;
        cpu=inlet;
        Route observed{actor};
        CallObservation route{0x8005CC00};route.visit=Route::visit;route.context=&observed;
        if(mod.run_to_or_return(cpu,replay,schedule::dispatch,{0x80264290},&route,1u<<20)||
           observed.count!=1||point(replay,actor+0x20)!=point(retained,actor+0x20)||
           word(replay,actor+0x44)!=word(retained,actor+0x44)||word(replay,actor+0x48)!=word(retained,actor+0x48))
            fail("post-hit coordinator did not dispatch the joined lower reaction handler");
        std::printf("post-hit-route: %u %u %u\n",visit,seat,observed.count);
    }
}
} // namespace retail_remote_post_hit
