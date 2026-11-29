// Type-33 storage and pose readouts from a returning original size-effect world.
#pragma once
#include "retail_contact_effect_archive.hpp"
#include "retail_live_type60.hpp"

namespace retail_live_type33 {
using namespace retail_live_type60;
namespace archive=retail_contact_effect_archive;
enum class Run {Off, Dry, Funded};
inline constexpr unsigned last=74;
inline constexpr u32 cell=0x8107B800,pools=0x81063000,bucket=25;
inline constexpr u32 heads=0x803C706C,tails=0x803C6F6C;
inline constexpr u32 wrapper_pool=pools+3*28,view_owner=0x81064040;

inline bool allocated(Memory& ram,u32 block){
    auto cur=word(ram,archive::arena+8);
    for(unsigned i=0;i<0x100000/32&&cur;++i){
        if(cur<archive::block||cur>archive::arena+0x100000-32||(cur&31))
            fail("type-33 HSD allocation list escaped the declared arena");
        if(cur==block)return true;
        cur=word(ram,cur+4);
    }
    if(cur)fail("type-33 HSD allocation list walk bound");
    return false;
}

struct Observer {
    u32 parts=0,wrapper=0;
    std::array<u32,3> descriptors{};
    bool returned=false;
    void offer(Memory& ram){
        if(word(ram,contact::free_head+8)||word(ram,contact::free_tail+8)||half(ram,contact::free_count+4)||
           word(ram,heads+4*bucket)||word(ram,tails+4*bucket)||word(ram,archive::source_globals)!=view_owner)
            fail("live type-33 needs an empty class-2 lane and the loaded common view");
        *contact::at(ram,cell+2)=2;
        put32(contact::at(ram,contact::free_head+8),cell);put32(contact::at(ram,contact::free_tail+8),cell);
        put16(contact::at(ram,contact::free_count+4),1);
    }
    void sample(Memory& ram,unsigned arm,unsigned visit){
        const bool active=byte(ram,cell)!=0;
        const unsigned phase=active?byte(ram,cell+0x18):0;
        const auto free=half(ram,contact::free_count+4);
        if(word(ram,archive::source_globals)!=view_owner||free!=unsigned(!active)||
           word(ram,heads+4*bucket)!=(active?cell:0)||word(ram,tails+4*bucket)!=(active?cell:0)||
           word(ram,contact::free_head+8)!=(active?0:cell)||word(ram,contact::free_tail+8)!=(active?0:cell)||
           (active&&(returned||byte(ram,cell+1)!=bucket||word(ram,cell+4)||word(ram,cell+8)||
                     word(ram,cell+0x8C)!=victim||byte(ram,cell+0x10)!=33||byte(ram,cell+0x11)!=1||byte(ram,cell+0x13)!=3)))
            fail("live type-33 effect escaped its cell, recipient or original archive");
        if(active){
            for(unsigned i=0;i<descriptors.size();++i){
                const auto ptr=word(ram,cell+0xE0+4*i);
                if(ptr<0x81066000||ptr>=0x81066000+44*96||(ptr-0x81066000)%44||(descriptors[i]&&descriptors[i]!=ptr))
                    fail("live type-33 descriptor ownership changed");
                descriptors[i]=ptr;
            }
            if(descriptors[0]==descriptors[1]||descriptors[1]==descriptors[2]||descriptors[2]==descriptors[0])
                fail("live type-33 has duplicate descriptors");
        }
        if(active&&phase){
            const auto p=word(ram,cell+0x54),w=word(ram,cell+0xDC);
            if(w<0x81120000||w>=0x81120000+16*8||(w-0x81120000)%16||
               byte(ram,w+8)!=3||!byte(ram,w+9)||word(ram,w+12)!=p||p<archive::payload||
               p>archive::arena+0x100000-3*44||!allocated(ram,p-32)||(parts&&(p!=parts||w!=wrapper)))
                fail("type-33 part backing did not retain its original type-3 wrapper and heap allocation");
            parts=p;wrapper=w;
        }else if(!active&&parts&&!returned){
            if(word(ram,cell+0xDC)||allocated(ram,parts-32)||byte(ram,wrapper+9)||word(ram,wrapper+12))
                fail("type-33 phase three did not release its part allocation");
            unsigned found=0;
            auto ptr=word(ram,pools+12);
            for(unsigned i=0;i<half(ram,pools+18)&&ptr&&i<96;++i){
                if(ptr<0x81066000||ptr>=0x81066000+44*96||(ptr-0x81066000)%44)
                    fail("descriptor free list escaped its original pool");
                for(unsigned j=0;j<descriptors.size();++j)if(ptr==descriptors[j]){
                    if(word(ram,ptr+12)||(found&(1u<<j)))fail("returned type-33 descriptor kept a joint or was duplicated");
                    found|=1u<<j;
                }
                ptr=word(ram,ptr);
            }
            if(ptr||found!=7)fail("type-33 retirement did not return its three exact descriptors");
            returned=true;
        }
        std::printf("type33-visit: %u %u %u %u %u %u %u %u %u %u %u %u %u",arm,visit,unsigned(active),phase,
                    active?byte(ram,cell+0x82):0,active?half(ram,cell+0x1C):0,active?half(ram,cell+0x1E):0,
                    free,half(ram,pools+18),half(ram,wrapper_pool+18),unsigned(active&&parts),unsigned(returned),
                    active?byte(ram,cell+1):0);
        for(unsigned i=0;i<descriptors.size();++i){
            const auto descriptor=descriptors[i],p=parts+44*i;
            const bool bound=active&&parts&&word(ram,descriptor+12);
            std::printf(" %u %u %u",bound?word(ram,descriptor+20):0,bound?half(ram,p+32):0,bound?half(ram,p+34):0);
        }
        for(u32 off:{0x20u,0x24u,0x28u,0xB4u})std::printf(" %08X",active?word(ram,cell+off):0);
        std::putchar('\n');
    }
};

inline void anchor(const Module& mod,const Memory& before,const CPUState& seed,Memory& after,unsigned arm,unsigned visit){
    constexpr u32 joint=victim+0x8D4+48,local=0x80352A24;
    auto cut=retail_remote_landing::observe_call(mod,before,seed,joint,0x8020B7A8,0x801770F0);
    if(cut.seed.gpr[4]!=local||cut.seed.gpr[5]!=cell+0x20||word(cut.ram,cell+0x8C)!=victim)
        fail("type-33 initializer did not transform the live struck joint-1 socket");
    std::printf("type33-anchor: %u %u %08X %08X %08X",arm,visit,word(cut.ram,victim+0xB4),
                word(cut.ram,victim+0x7FC),word(after,cell+0xB4));
    for(unsigned i=0;i<12;++i)std::printf(" %08X",word(cut.ram,joint+4*i));
    for(unsigned i=0;i<3;++i)std::printf(" %08X",word(cut.ram,local+4*i));
    for(unsigned i=0;i<3;++i)std::printf(" %08X",word(after,cell+0x20+4*i));
    std::putchar('\n');
}
}
