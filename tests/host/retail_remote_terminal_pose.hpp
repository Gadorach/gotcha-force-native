// Actor pose inlets joined to the original terminal-area publications.
#pragma once
#include <cmath>
#include "retail_remote_area_receivers.hpp"
#include "retail_remote_launch_basis.hpp"

namespace retail_remote_terminal_pose {
using namespace retail_remote_area_receivers;
using retail_remote_launch_basis::matrix;
inline void stamp(Memory& ram,unsigned visit){
    for(unsigned seat=0;seat<3;++seat){
        const auto owner=actor0+seat*0x1E00;
        std::printf("terminal-pose-owner: %u %u %04X %u",visit,seat,half(ram,owner+0x3E8),half(ram,owner+0x1C6));
        print(point(ram,owner+0x20));print(point(ram,owner+0x58));
        for(unsigned offset:{0x70u,0x72u,0x74u,0x6B8u,0x20Cu})
            std::printf(" %04X",half(ram,owner+offset));
        for(unsigned offset:{0x4A0u,0x4A1u,0x5DAu,0x5DBu,0x1D98u,0x1D99u})
            std::printf(" %02X",*at(ram,owner+offset));
        for(unsigned offset:{0x6D0u,0x1CDCu,0x1D58u,0x1D60u})
            std::printf(" %08X",word(ram,owner+offset));
        std::putchar('\n');
        std::printf("terminal-pose-roots: %u %u",visit,seat);
        for(unsigned offset:{0x8D4u,0x114u,0x1AA4u})
            for(const auto v:matrix(ram,owner+offset))std::printf(" %08X",v);
        std::putchar('\n');
        for(unsigned lane=0;lane<4;++lane){
            const auto p=owner+0x1AD4+64*lane;
            std::printf("terminal-pose-lane: %u %u %u",visit,seat,lane);
            for(unsigned offset:{0u,4u,8u,12u,16u,20u,48u,52u})std::printf(" %08X",word(ram,p+offset));
            std::putchar('\n');
        }
        for(unsigned b=1;b<20;++b){
            std::printf("terminal-pose-local: %u %u %u",visit,seat,b);
            for(unsigned lane=0;lane<4;++lane)std::printf(" %08X",word(ram,owner+0xED4+16*b+4*lane));
            print(point(ram,owner+0x12D4+12*b));
            print(point(ram,owner+0x15D4+12*b));
            std::putchar('\n');
        }
    }
}
inline void tau_root(const Module& mod,Memory& pair,const CPUState& inlet,unsigned visit,const Registry& cells){
    constexpr u32 tau=actor0+0x3C00;
    const auto bone0=matrix(pair,tau+0x8D4),collider=matrix(pair,tau+0x1AA4);
    const auto ordinary=point(pair,cells[18]+0x64),root=point(pair,cells[19]+0x64);
    const auto offset=std::bit_cast<f32>(word(pair,tau+0x6D0));
    for(unsigned arm=0;arm<2;++arm){
        auto fork=pair;
        if(arm)put_float(at(fork,tau+0x6D0),offset+16.f);
        auto cpu=inlet;cpu.gpr[3]=tau;cpu.gpr[4]=1;
        mod.run(cpu,fork,0x80046BD0,65536);
        auto expected=collider;
        if(arm)expected[7]=std::bit_cast<u32>(std::bit_cast<f32>(bone0[7])+(offset+16.f));
        if(matrix(fork,tau+0x8D4)!=bone0||matrix(fork,tau+0x1AA4)!=expected)
            fail("Tau collider offset did not stay on the separate world-Y term");
        // The full second pass can consume pose modifiers for the next
        // visit. Restore ordinary matrices before the registry replay so
        // it isolates only the recomputed special root.
        for(unsigned b=1;b<20;++b)
            retail_remote_launch_basis::store(fork,tau+0x8D4+48*b,matrix(pair,tau+0x8D4+48*b));
        for(u32 fn:{0x8008A28Cu,0x80089AECu}){cpu=inlet;mod.run(cpu,fork,fn,65536);}
        if(half(pair,contact::receiver_count)!=half(fork,contact::receiver_count)||
           word(fork,cells[19]+0x60)!=tau+0x1AA4||point(fork,cells[18]+0x64)!=ordinary)
            fail("Tau collider offset crossed the ordinary receiver boundary");
        const auto result=point(fork,cells[19]+0x64);
        if(result[0]!=root[0]||result[2]!=root[2]||(!arm&&result[1]!=root[1])||
           (arm&&std::abs(std::bit_cast<f32>(result[1])-std::bit_cast<f32>(root[1])-16.f)>.0001f))
            fail("Tau collider root did not relocate only the special receiver");
        std::printf("terminal-pose-root-control: %u %u %08X",visit,arm,expected[7]);
        print(result);std::putchar('\n');
    }
}
} // namespace retail_remote_terminal_pose
