// Source observations upstream of look; not an authority over gameplay.
#pragma once
#include "retail_remote_pose_stages.hpp"

namespace retail_remote_look_inlets {
using namespace retail_remote_pose_stages;
inline constexpr u32 target_pass=0x8006AE60,clear_setup=0x8005C15C,common_setup=0x8005C080;

inline unsigned actor_seat(u32 actor){
    if(!actor)return 3;
    for(unsigned seat=0;seat<3;++seat)if(actor==actor0+seat*0x1E00)return seat;
    fail("look target escaped the three loaded bodies");
}
inline Memory targets(const Module& mod,const Memory& previous,const CPUState& seed){
    auto fork=previous;
    auto cpu=seed;
    if(mod.run_to_or_return(cpu,fork,schedule::dispatch,{target_pass,0x80264290},nullptr,1u<<20)!=target_pass||
       cpu.lr!=0x80029460)fail("look target preparation left the coordinator prefix");
    mod.run(cpu,fork,target_pass,65536);
    return fork;
}
inline void target(const Memory& previous,Memory& produced,Memory& published,u32 actor,unsigned visit,unsigned seat){
    const auto body=word(produced,actor+0x508),shape=word(produced,actor+0x504);
    const unsigned selected=actor_seat(body),mode=*at(produced,actor+0x502);
    if(!body||!shape||mode>3||body!=word(published,actor+0x508)||shape!=word(published,actor+0x504)||
       point(produced,actor+0x50C)!=point(published,actor+0x50C)||
       (word(produced,shape+0x20)!=body&&word(produced,shape+0x24)!=body))
        fail("ordinary look lost the target tuple from the coordinator prefix");
    const auto bank=word(produced,body+0x3FC),descriptor=word(produced,shape+0x28);
    if(descriptor<bank+32||descriptor>=bank+32+33*80||(descriptor-bank-32)%80)
        fail("look target selector left its body descriptor");
    const auto* old=previous.data()+shape-GC_RAM_BASE;
    if(be32(old+0x28)!=descriptor||std::memcmp(old+0x64,at(produced,shape+0x64),12)||
       point(produced,actor+0x50C)!=point(produced,shape+0x64))
        fail("ordinary look target was not copied from the prior completed shape centre");
    std::printf("remote-look-inlet-target: %u %u %u %u %u",visit,seat,mode,selected,(descriptor-bank-32)/80);
    for(const auto p:{point(produced,actor+0x50C),point(produced,shape+0x64),point(produced,body+0x20)})
        print(p);
    std::putchar('\n');
}
inline void matrices(Memory& current,u32 actor,unsigned visit,unsigned seat,unsigned arm){
    std::printf("remote-look-inlet-world: %u %u %u",visit,seat,arm);
    for(unsigned bone:{3u,12u})for(auto word:matrix(current,pose_address(actor,bone)))std::printf(" %08X",word);
    std::putchar('\n');
}
inline void clear(const Module& mod,const CPUState& seed,Memory& initial,u32 actor,unsigned visit,unsigned seat){
    const auto config=word(initial,actor+0x4B0);
    constexpr std::array<u8,8> known{12,2,7,11,255,255,255,255};
    for(unsigned j=0;j<known.size();++j)if(*at(initial,config+0xB0+j)!=known[j])
        fail("look cache reset class-list changed");
    const auto root=point(initial,actor+0x20),destination=point(initial,actor+0x50C);
    const auto identity=word(initial,actor+0x508);
    const auto hp=half(initial,actor+0x1C6),token=half(initial,actor+0x20C);
    const auto locals=local_digest(initial,actor);
    for(unsigned arm=0;arm<4;++arm){
        auto fork=initial;
        if(arm==2)*at(fork,actor+0x661)=10;
        if(arm==3)*at(fork,config+0xB0)=255;
        constexpr u16 seeded=0x4100;
        for(unsigned j=0;j<60;++j)put16(at(fork,actor+0x18D4+2*j),u16(seeded+j));
        for(unsigned j=0;j<3;++j)put16(at(fork,actor+0x1D64+2*j),u16(seeded+j));
        auto cpu=seed;cpu.gpr[3]=actor;
        mod.run(cpu,fork,arm?clear_setup:common_setup,65536);
        unsigned cleared=0;
        for(unsigned bone=0;bone<20;++bone){
            const bool clear=(arm==1&&(bone==12||bone==2||bone==7||bone==11))||
                ((arm==1||arm==3)&&bone==1);
            if(clear)cleared|=1u<<bone;
            for(unsigned k=0;k<3;++k)if(half(fork,actor+0x18D4+6*bone+2*k)!=(clear?0:seeded+3*bone+k))
                fail("look reset changed an unexpected joint or kept one that should clear");
        }
        for(unsigned k=0;k<3;++k)if(half(fork,actor+0x1D64+2*k)!=((arm==1||arm==3)?0:seeded+k))
            fail("look reset fixed extra angles escaped their bypass");
        if(root!=point(fork,actor+0x20)||destination!=point(fork,actor+0x50C)||identity!=word(fork,actor+0x508)||
           hp!=half(fork,actor+0x1C6)||token!=half(fork,actor+0x20C)||local_digest(fork,actor)!=locals)
            fail("look setup crossed the actor root, target, HP or animation boundary");
        std::printf("remote-look-inlet-clear: %u %u %u %05X %u\n",visit,seat,arm,cleared,unsigned(arm==1||arm==3));
    }
}
} // namespace retail_remote_look_inlets
