// Observe actual type-43 allocation, opening and paying-owner stock returns.
#pragma once
#include "retail_live_type60.hpp"

namespace retail_live_wire_stock {
using namespace retail_live_type60;
inline constexpr u16 model=0x0404,member=543,hp=350;
inline constexpr unsigned motion_bytes=158688,view_bytes=153872;
inline constexpr std::array visits{180u,180u,180u,50u};
inline constexpr u32 factory=0x800D9FBC,debit=0x8006DBE0,grant=0x8006DE10;
struct Calls {
    struct Cut {unsigned kind;u32 site;unsigned current,previous;u32 clock;};
    std::array<Cut,6> cuts{};
    unsigned count=0;
    void add(const CPUState& cpu,unsigned kind){
        if(count==cuts.size())fail("wire stock observation bound");
        const auto* p=cpu.ram+stock-GC_RAM_BASE;
        cuts[count++]={kind,cpu.lr-4,unsigned(p[0])*256+p[1],unsigned(p[2])*256+p[3],be32(p+4)};
    }
    static void pay(const CPUState& cpu,void* user){
        if(cpu.gpr[3]!=caster||!cpu.gpr[6])return;
        if(cpu.lr!=0x800D84BC||cpu.gpr[4]!=2||cpu.gpr[5]!=1||cpu.gpr[6]!=1)fail("wire debit escaped paid X");
        static_cast<Calls*>(user)->add(cpu,0);
    }
    static void request(const CPUState& cpu,void* user){
        if(cpu.gpr[3]!=caster)return;
        if(cpu.lr!=0x800D84CC)fail("wire request escaped paid X");
        static_cast<Calls*>(user)->add(cpu,1);
    }
    static void bind(const CPUState& cpu,void* user){
        if(cpu.gpr[3]!=carrier)return;
        if(cpu.lr!=0x800DA264||cpu.gpr[4]!=8)fail("wire opening escaped group 8");
        static_cast<Calls*>(user)->add(cpu,2);
    }
    static void returned(const CPUState& cpu,void* user){
        if(cpu.gpr[3]!=caster)return;
        if(cpu.gpr[4]!=2||(cpu.lr!=0x800DA0B0&&cpu.lr!=0x800DA278&&cpu.lr!=0x800DA4D0))
            fail("wire return escaped an observed paying-owner lane");
        static_cast<Calls*>(user)->add(cpu,3);
    }
    void print(unsigned arm,unsigned n)const{
        for(unsigned i=0;i<count;++i){
            const auto& at=cuts[i];
            std::printf("wire-call: %u %u %u %08X %u %u %08X\n",arm,n,at.kind,at.site,at.current,at.previous,at.clock);
        }
    }
};
}
