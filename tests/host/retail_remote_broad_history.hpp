// Selected receiver publication and broad-phase controls, never live edits.
#pragma once
#include "retail_remote_area_pair.hpp"
#include <cmath>

namespace retail_remote_broad_history {
using namespace retail_remote_area_pair;

inline bool overlaps(const Module& mod,Memory& ram,CPUState cpu,u32 area,u32 receiver){
    cpu.gpr[3]=area+0x58;cpu.gpr[4]=receiver+0x58;
    mod.run(cpu,ram,broad,4096);
    if(cpu.gpr[3]>1)fail("receiver broad leaf did not return a boolean");
    return cpu.gpr[3]!=0;
}
inline void copy_point(Memory& ram,u32 to,u32 from){
    const auto bits=point(ram,from);
    for(unsigned k=0;k<bits.size();++k)put32(at(ram,to+4*k),bits[k]);
}
inline void publish(const Module& mod,Memory& ram,CPUState cpu,u32 receiver,bool capsule){
    cpu.gpr[3]=receiver;
    mod.run(cpu,ram,capsule?0x8003B304:0x8003A5E4,65536);
}
inline std::array<u32,3> hp(Memory& ram){
    return {half(ram,actor0+0x1C6),half(ram,actor1+0x1C6),half(ram,actor1+0x1E00+0x1C6)};
}
inline std::array<u32,3> tokens(Memory& ram){
    return {half(ram,actor0+0x20C),half(ram,actor1+0x20C),half(ram,actor1+0x1E00+0x20C)};
}

inline void boundaries(const Module& mod,Memory& ram,const CPUState& seed,u32 area,u32 receiver){
    // Single-axis equality avoids unrelated vector-rounding degrees of
    // freedom. Keep only the broad helper in scope; no pair is admitted here.
    constexpr std::array<std::array<u32,3>,6> tests{{
        {{0x40400000,0x40800000,0x40E00000}}, // 3 + 4 == 7
        {{0x40400000,0x40800000,0x40E00001}},
        {{0x3DCCCCCD,0x40800000,0}},
        {{0x3DCCCCCE,0x40800000,0}},
        {{0x40400000,0x3DCCCCCD,0}},
        {{0x40400000,0x3DCCCCCE,0}},
    }};
    for(unsigned axis=0;axis<3;++axis){
        put32(at(ram,area+0x64+4*axis),0);
        put32(at(ram,receiver+0x64+4*axis),0);
    }
    for(const auto& row:tests){
        put32(at(ram,area+0x7C),row[0]);put32(at(ram,receiver+0x7C),row[1]);
        put32(at(ram,receiver+0x64),row[2]);
        std::printf("remote-broad-boundary: %08X %08X %08X %u\n",row[0],row[1],row[2],
                    unsigned(overlaps(mod,ram,seed,area,receiver)));
    }
}

inline void observe(const Module& mod,Memory& pair,const CPUState& seed,unsigned visit,u32 area,
                    const Registry& receivers){
    auto fork=pair;
    std::array<std::array<u32,receiver_slots>,4> fields{}; // actual, settled, and linearized versions of both
    if(word(pair,area+0x7C)!=word(pair,area+0x88)||word(pair,area+0x58))
        fail("receiver broad history requires the original terminal-area sphere");
    for(unsigned i=0;i<receivers.size();++i){
        const auto r=receivers[i],kind=word(pair,r+0x58),descriptor=word(pair,r+0x28),own=word(pair,r+0x20);
        const bool cap=kind==2;
        if((kind!=0&&!cap)||(half(pair,descriptor+2)&0x91u)||word(pair,own+0xC0)!=0x3F800000||
           point(pair,own+0x1CC)!=std::array<u32,3>{})
            fail("receiver broad history escaped the ordinary unit-scale no-correction route");
        const auto raw=word(pair,r+0x7C),core=word(pair,r+0x88);
        const auto centre=point(pair,r+0x64),older=point(pair,r+0x70);
        const auto a=point(pair,r+0x8C),b=point(pair,r+0x98);
        const auto before=overlaps(mod,pair,seed,area,r);
        auto cpu=seed;cpu.gpr[3]=area;cpu.gpr[4]=r;cpu.gpr[5]=2;
        mod.run(cpu,pair,relation,4096);
        const bool eligible=cpu.gpr[3]!=0;

        // First change just stored history at the consumer, without
        // making a publication. Then publish again at the same pose.
        copy_point(fork,r+0x70,r+0x64);
        if(cap){
            copy_point(fork,r+0xD4,r+0x8C);
            copy_point(fork,r+0xE0,r+0x98);
        }
        if(overlaps(mod,fork,seed,area,r)!=before)fail("broad leaf consumed previous geometry directly");
        publish(mod,fork,seed,r,cap);
        const auto settled=word(fork,r+0x7C);
        if(point(fork,r+0x64)!=centre||point(fork,r+0x70)!=centre||word(fork,r+0x88)!=core||
           (cap&&(point(fork,r+0x8C)!=a||point(fork,r+0x98)!=b||point(fork,r+0xD4)!=a||point(fork,r+0xE0)!=b)))
            fail("ordinary same-pose republication altered current geometry");
        const auto settled_hit=overlaps(mod,fork,seed,area,r);

        // Reinstall the earlier centre as the publisher's current inlet.
        // Deliberately leave its current endpoints rather than supplying
        // earlier endpoints. The broad field must still be exact.
        for(unsigned k=0;k<older.size();++k)put32(at(fork,r+0x64+4*k),older[k]);
        publish(mod,fork,seed,r,cap);
        if(point(fork,r+0x64)!=centre||point(fork,r+0x70)!=older||word(fork,r+0x7C)!=raw||
           word(fork,r+0x88)!=core||(cap&&(point(fork,r+0x8C)!=a||point(fork,r+0x98)!=b)))
            fail("previous centre alone did not reproduce the original stored broad field");

        const u32 linear=cap?std::bit_cast<u32>(std::sqrt(std::bit_cast<float>(raw))):raw;
        put32(at(fork,r+0x7C),linear);
        const auto linear_hit=overlaps(mod,fork,seed,area,r);
        const u32 settled_linear=cap?std::bit_cast<u32>(std::sqrt(std::bit_cast<float>(settled))):settled;
        put32(at(fork,r+0x7C),settled_linear);
        const auto settled_linear_hit=overlaps(mod,fork,seed,area,r);
        fields[0][i]=raw;fields[1][i]=settled;fields[2][i]=linear;fields[3][i]=settled_linear;

        std::printf("remote-broad-shape: %u %u %u %u %u %u %u %u %08X %08X %08X %08X %08X",
                    visit,i,kind,unsigned(eligible),unsigned(before),unsigned(settled_hit),unsigned(linear_hit),
                    unsigned(settled_linear_hit),core,raw,settled,linear,settled_linear);
        for(const auto& p:{centre,older})print(p);
        std::putchar('\n');
    }
    for(unsigned arm=0;arm<fields.size();++arm){
        // Copy only the previous controls' scalar outputs. Do not let the
        // replayed publishers replace the narrow inputs or pass lists.
        fork=pair;
        for(unsigned i=0;i<receivers.size();++i)put32(at(fork,receivers[i]+0x7C),fields[arm][i]);
        auto cpu=seed;CallObservation writes{contact::hp_write};
        mod.run_observed(cpu,fork,world_pairs,writes,65536);
        std::printf("remote-broad-pair: %u %u %u",visit,arm,writes.count);
        for(const auto v:hp(fork))std::printf(" %u",v);
        for(const auto v:tokens(fork))std::printf(" %u",v);
        std::putchar('\n');
        if(visit==19){
            // The only attack is token 4. Observe actual downstream
            // capsule dispatch, rather than labelling broad as a hit.
            fork=pair;
            for(unsigned i=0;i<receivers.size();++i)put32(at(fork,receivers[i]+0x7C),fields[arm][i]);
            Trace trace{0,area,sphere_capsule,receivers,{},{}};
            CallObservation narrow{sphere_capsule};narrow.visit=Trace::observe;narrow.context=&trace;
            cpu=seed;mod.run_observed(cpu,fork,world_pairs,narrow,65536);
            if(hp(fork)!=hp(pair)||tokens(fork)!=tokens(pair))fail("second area broad-only control wrote HP or token");
            if(accepted(mod,fork,seed,sphere_capsule,trace.second_area))
                fail("second area broad-only control admitted a narrow capsule contact");
            std::printf("remote-broad-capsule-visit: %u %u %05X\n",visit,arm,trace.second_area.mask);
        }
    }
    if(visit==19)boundaries(mod,fork,seed,area,receivers[0]);
}
} // namespace retail_remote_broad_history
