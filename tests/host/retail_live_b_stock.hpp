// Read-only cuts at the actual stock and type-0 request sites in a loaded duel.
#pragma once
#include "retail_live_type60.hpp"

namespace retail_live_b_stock {
using namespace retail_live_type60;
inline constexpr u32 debit=0x8006DBE0,refill=0x8006DCC0,factory=0x80082824,channel=caster+0x774;
inline constexpr unsigned visits=900;
inline constexpr unsigned carrier_visits=340;
struct Pilot {
    u16 model,member,hp,spec_bytes;
    u32 motion_bytes,view_bytes,debit_site,factory_site;
    unsigned key,mode,capacity;
    unsigned cue=0;
    u32 second_factory_site=0;
    unsigned second_key=0;
};
inline constexpr std::array pilots{
    Pilot{0x0800,620,180,432,189280,205456,0x80076BFC,0x80076C10,12,1,5},
    Pilot{0x0801,621,180,432,198656,183636,0x800A4028,0x800A403C,125,1,5,23},
    Pilot{0x0802,622,200,864,308864,158128,0x8013D74C,0x8013D77C,45,0,10,21},
};
inline constexpr std::array witches{
    Pilot{0x0900,634,150,432,204096,214208,0x80079C8C,0x80079CC8,24,0,10,19},
    Pilot{0x0908,641,180,432,204096,215596,0x80079C8C,0x80079CD8,99,0,10,19},
    Pilot{0x090D,646,180,432,204096,215912,0x80079C8C,0x80079CE8,100,0,10,19},
};
inline constexpr u32 rifle_factory=0x800C3BE0;
inline constexpr unsigned rifle_visits=220,rifle_close_visits=40;
inline constexpr std::array rifles{
    Pilot{0x0600,575,500,432,350016,180648,0x800C9F78,0x800C9F98,21,0,5,28},
    Pilot{0x0608,580,500,432,351456,189016,0x800C9F78,0x800C9FB0,51,0,5,28,0x800C9FBC,52},
    Pilot{0x0616,588,500,432,350016,172436,0x800C9F78,0x800C9FD4,62,0,5,28},
    Pilot{0x061C,594,500,432,351456,179480,0x800C9F78,0x800C9FEC,63,0,5,28,0x800C9FF8,64},
};

struct State {unsigned count=0,previous=0;u32 clock=0;};
inline State stock(const CPUState& cpu){
    const auto* p=cpu.ram+channel-GC_RAM_BASE;
    return {unsigned(p[0])*256+p[1],unsigned(p[2])*256+p[3],be32(p+4)};
}
inline State stock(Memory& ram){return {half(ram,channel),half(ram,channel+2),word(ram,channel+4)};}
inline void print(State state){std::printf(" %u %u %08X",state.count,state.previous,state.clock);}
inline bool pressed(Pilot p,unsigned n){
    if(p.mode)return n==12||n==52||n==720;
    if(n==612||n==831)return true;
    if(n<12||n>532)return false;
    const auto within=(n-12)%120;
    return within==0||within==40;
}

struct Calls {
    struct Cut {unsigned kind;u32 caller;State before;u32 base;unsigned fast,inhibit;};
    const Pilot& pilot;
    std::array<Cut,6> sequence{};
    unsigned size=0,refills=0,requests=0,commits=0;
    void add(const CPUState& cpu,unsigned kind){
        if(size==sequence.size())fail("stock observer exceeded its per-visit bound");
        const auto* owner=cpu.ram+caster-GC_RAM_BASE;
        sequence[size++]={kind,cpu.lr-4,stock(cpu),be32(owner+0x768),unsigned(owner[0x6FC]!=0),unsigned(owner[0x597]&1)};
    }
    static void read_refill(const CPUState& cpu,void* context){
        if(cpu.gpr[3]!=caster)return;
        auto& r=*static_cast<Calls*>(context);
        if(cpu.lr!=0x80055D0C||r.refills++)fail("stock refill escaped the normal per-visit owner");
        r.add(cpu,0);
    }
    static void read_debit(const CPUState& cpu,void* context){
        if(cpu.gpr[3]!=caster)return;
        auto& r=*static_cast<Calls*>(context);
        if(cpu.gpr[4]!=0||cpu.gpr[5]!=1||cpu.gpr[6]>1||
           (cpu.gpr[6]&&(cpu.lr-4!=r.pilot.debit_site||r.commits++))){
            std::fprintf(stderr,"live B stock actor debit lr=%08X args=%u,%u,%u\n",cpu.lr,cpu.gpr[4],cpu.gpr[5],cpu.gpr[6]);
            fail("live B stock selected another stock lane");
        }
        r.add(cpu,cpu.gpr[6]?2:1);
    }
    static void read_factory(const CPUState& cpu,void* context){
        if(cpu.gpr[3]!=caster)return;
        auto& r=*static_cast<Calls*>(context);
        const auto site=r.requests?r.pilot.second_factory_site:r.pilot.factory_site;
        const auto key=r.requests?r.pilot.second_key:r.pilot.key;
        if(!site||cpu.lr-4!=site||cpu.gpr[4]!=key||r.requests>=2)
            fail("live B stock selected another carrier factory lane");
        ++r.requests;
        r.add(cpu,3);
    }
    void print()const{
        for(unsigned i=0;i<size;++i){
            const auto& c=sequence[i];
            std::printf("stock-call: %u %08X",c.kind,c.caller);
            retail_live_b_stock::print(c.before);
            std::printf(" %08X %u %u\n",c.base,c.fast,c.inhibit);
        }
    }
};
}
