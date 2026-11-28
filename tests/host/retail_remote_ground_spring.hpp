// Source-only scalar spring observations from the paid first-world buffers.
#pragma once
#include "retail_remote_launch_basis.hpp"

namespace retail_remote_ground_spring {
using namespace retail_remote_launch_basis;
inline constexpr u32 contacts=0x80046E7C,ground=0x8003D6E4;
inline void matrices(Memory& ram,u32 owner,unsigned visit,unsigned pass){
    for(unsigned bone=0;bone<20;++bone){
        std::printf("ground-spring-matrix: %u %u %u",visit,pass,bone);
        for(auto value:matrix(ram,owner+0x8D4+0x30*bone))std::printf(" %08X",value);
        std::putchar('\n');
    }
}
inline Point first_point(Memory& first,u32 owner,unsigned bone){
    const auto m=matrix(first,owner+0x8D4+0x30*bone);
    return {m[3],m[7],m[11]};
}
struct Probes {
    u32 owner;
    unsigned count=0;
    std::array<Point,4> points{};
    std::array<u32,4> argument{};
    static void visit(const CPUState& cpu,void* context){
        auto& trace=*static_cast<Probes*>(context);
        if(cpu.lr!=0x80047004)return;
        const auto pos=cpu.gpr[4];
        if(cpu.gpr[3]!=trace.owner||trace.count>=4||pos<GC_RAM_BASE||pos-GC_RAM_BASE>cpu.ram_size-12)
            fail("Remote ground spring queried a foreign owner or point");
        const auto* p=cpu.ram+(pos-GC_RAM_BASE);
        trace.points[trace.count]={be32(p),be32(p+4),be32(p+8)};
        trace.argument[trace.count++]=std::bit_cast<u32>(float(cpu.fpr[1]));
    }
};
inline void observe(const Module& mod,Memory& first,const CPUState& seed,u32 owner,unsigned visit){
    const auto config=word(first,owner+0x4B0);
    const auto control=*at(first,owner+0x1D99);
    const auto root=first_point(first,owner,0);
    std::printf("ground-spring-root: %u",visit);print(root);std::putchar('\n');
    std::printf("ground-spring-inlet: %u %02X %08X %08X %08X %08X %08X",visit,control,
                word(first,owner+0xB4),word(first,owner+0x670),word(first,owner+0x674),
                word(first,owner+0x1D58),word(first,owner+0x1D60));
    for(unsigned i=0;i<4;++i)std::printf(" %02X",*at(first,config+0x22+8*i));
    std::putchar('\n');
    if(control!=5||*at(first,config+0x22)!=16||*at(first,config+0x2A)!=19||
       *at(first,config+0x32)!=255||root[1]!=0)
        fail("Remote ground spring needs the qualified two-foot static-floor inlet");
    for(unsigned arm=0;arm<5;++arm){
        auto fork=first;auto cpu=seed;
        constexpr std::array<u8,5> foot_masks{0,0x40,0x80,0xC0,0};
        constexpr std::array<unsigned,5> counts{2,1,1,0,2};
        *at(fork,owner+0x1D99)=u8(control|foot_masks[arm]);
        if(arm==4)put32(at(fork,owner+0x1D60),0);
        cpu.gpr[3]=owner;
        Probes trace{owner};
        CallObservation query{ground};query.visit=Probes::visit;query.context=&trace;
        mod.run_observed(cpu,fork,contacts,query,65536);
        if(trace.count!=counts[arm]||*at(fork,owner+0x1D96)!=trace.count)
            fail("Remote ground spring did not keep the measured accepted foot count");
        std::printf("ground-spring-arm: %u %u %u %08X %08X\n",visit,arm,trace.count,
                    word(fork,owner+0x1D58),word(fork,owner+0x1D60));
        for(unsigned i=0;i<trace.count;++i){
            // The static height leaf is given the observed owner, point and
            // clearance, on the same first-world state. Its temporary point
            // sits above the private fixture stack, outside the live grid.
            auto height_fork=first;auto query_cpu=seed;
            constexpr u32 scratch=stack+0x400;
            for(unsigned k=0;k<3;++k)put32(at(height_fork,scratch+4*k),trace.points[i][k]);
            query_cpu.gpr[3]=owner;query_cpu.gpr[4]=scratch;query_cpu.fpr[1]=std::bit_cast<float>(trace.argument[i]);
            mod.run(query_cpu,height_fork,ground,65536);
            const auto height=std::bit_cast<u32>(float(query_cpu.fpr[1]));
            const auto target=point(fork,owner+0x1A14+16*i);
            const auto bone=*at(fork,owner+0x1A20+16*i);
            const unsigned expected=arm==1||i==1?19:16;
            if(bone!=expected||trace.points[i]!=first_point(first,owner,expected)||
               target[0]!=trace.points[i][0]||target[2]!=trace.points[i][2]||
               std::bit_cast<u32>(std::bit_cast<float>(height)+std::bit_cast<float>(trace.argument[i]))!=target[1])
                fail("Remote foot height return differs from the selected ground record");
            std::printf("ground-spring-foot: %u %u %u %u",visit,arm,i,bone);
            print(trace.points[i]);std::printf(" %08X %08X %08X\n",height,trace.argument[i],target[1]);
        }
    }
}
} // namespace retail_remote_ground_spring
