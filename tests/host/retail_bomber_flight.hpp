// Scoped stop controls on a loaded paid type-41 carrier. All edits are to discarded RAM copies.
#pragma once
#include "retail_stationary_contact.hpp"

namespace retail_bomber_flight {
using namespace retail_fixture;
inline constexpr u32 update=0x800E0A30,floor_query=0x8003D964,rng=0x800055FC;
inline constexpr u32 rng_low=0x8043B5A0-21722,rng_high=rng_low+1;
using Memory=std::vector<u8>;
struct StopState {u32 y,anchor_y,min_y;u16 angle;};

inline u32 word(Memory& ram,u32 addr){return be32(retail_stationary_contact::at(ram,addr));}
inline StopState stop_state(Memory& ram,u32 carrier){
    return {word(ram,carrier+0x24),word(ram,carrier+0x148),word(ram,carrier+0x154),
            retail_stationary_contact::half(ram,carrier+0x150)};
}

// The first arm retains both original inputs. The other arms each vary
// one input before replaying this callback, not a world or scene visit.
inline StopState controls(const Module& mod,const Memory& before,const CPUState& seed,
                          unsigned model,u32 carrier,u32 stage){
    const auto ptr=[](Memory& ram,u32 addr){return retail_stationary_contact::at(ram,addr);};
    const auto hd=[](Memory& ram,u32 addr){return retail_stationary_contact::half(ram,addr);};
    auto fork=before;
    const u32 x=word(fork,carrier+0x20),y=word(fork,carrier+0x24),z=word(fork,carrier+0x28);
    const unsigned countdown=hd(fork,carrier+0x152);
    if(*ptr(fork,carrier+0x19)||word(fork,carrier+0x44)!=0x36290000||
       word(fork,stage+0x68)||*ptr(fork,rng_low)||*ptr(fork,rng_high))
        fail("Bomber stop control needs the last naturally moving inlet and empty-grid default");
    StopState original{};
    for(unsigned arm=0;arm<3;++arm){
        fork=before;
        if(arm==1)put_float(ptr(fork,stage+0x68),-100.f); // Declared empty-grid floor fallback.
        if(arm==2)*ptr(fork,rng_low)=1;                 // One isolated phase-draw control.
        auto probe=fork;auto cpu=seed;cpu.gpr[3]=carrier;
        CallObservation selection{rng};
        const auto cut=mod.run_to_or_return(cpu,probe,update,{floor_query},&selection,65536);
        if(cut!=floor_query||
           cpu.lr!=0x800E0C80||cpu.gpr[3]!=carrier||cpu.gpr[4]!=carrier+0x20||cpu.fpr[1]!=40.||
           selection.count!=1||selection.caller!=0x800E0C40||*ptr(probe,carrier+0x19)!=1||
           *ptr(probe,rng_low)!=(arm==2?1u:0u)||*ptr(probe,rng_high)){
            std::fprintf(stderr,"Bomber stop model=%04X arm=%u cut=%08X lr=%08X args=%08X/%08X/%g "
                         "rng=%u/%08X state=%u/%u sub=%u\n",model,arm,cut,cpu.lr,cpu.gpr[3],cpu.gpr[4],cpu.fpr[1],
                         selection.count,selection.caller,*ptr(probe,rng_low),*ptr(probe,rng_high),*ptr(probe,carrier+0x19));
            fail("Bomber stop did not call the original phase draw and height query in order");
        }
        const unsigned phase=hd(probe,carrier+0x150);
        if(phase!=(arm==2?0x1000u:0u))fail("Bomber stop did not select the original 16-bit phase");
        mod.run(cpu,probe,floor_query,65536); // Exact arguments at the original call inlet.
        const auto height=std::bit_cast<u32>(float(cpu.fpr[1]));
        if(height!=(arm==1?0xC2C80000u:0u))fail("Bomber stop floor return changed");
        std::printf("bomber-stop-input: %04X %u %08X %04X\n",model,arm,height,phase);

        for(unsigned n=0;n<=4;++n){
            auto one=seed;one.gpr[3]=carrier;
            mod.run(one,fork,update,65536);
            const auto state=stop_state(fork,carrier);
            if(!*ptr(fork,carrier)||*ptr(fork,carrier+0x18)!=1||*ptr(fork,carrier+0x19)!=1||word(fork,carrier+0x44)||
               word(fork,carrier+0x20)!=x||word(fork,carrier+0x28)!=z||(!n&&state.y!=y)||hd(fork,carrier+0x152)!=countdown-1-n)
                fail("Bomber stop or post-stop callback left its scoped carrier and clock");
            std::printf("bomber-stop-update: %04X %u %u %04X %08X %08X %08X\n",
                        model,arm,n,state.angle,state.y,state.anchor_y,state.min_y);
            if(!arm&&!n)original=state;
        }
    }
    return original;
}
} // namespace retail_bomber_flight
