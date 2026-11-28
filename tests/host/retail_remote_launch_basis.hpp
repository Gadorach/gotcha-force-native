// Same paid-initializer inlet; only the named inputs differ in each discarded copy.
#pragma once
#include "retail_world_moving_receiver.hpp"

namespace retail_remote_launch_basis {
using namespace retail_world_moving_receiver;
using MatrixWords=std::array<u32,12>;
inline constexpr u32 initialize=0x800E075C,before_random=0x800055FC;

inline MatrixWords matrix(Memory& ram,u32 address){
    MatrixWords out{};
    for(unsigned i=0;i<out.size();++i)out[i]=word(ram,address+4*i);
    return out;
}
inline void store(Memory& ram,u32 address,const MatrixWords& words){
    for(unsigned i=0;i<words.size();++i)put32(at(ram,address+4*i),words[i]);
}
inline MatrixWords quarter_turn(const MatrixWords& in,const Point& pivot){
    MatrixWords out=in;
    // A negative world-Y quarter-turn of the fixed samples about the actor
    // root. This does not edit the actor's yaw, clock or local descriptor.
    for(unsigned col=0;col<3;++col){
        out[col]=in[8+col]^0x80000000u;
        out[8+col]=in[col];
    }
    const f32 x=std::bit_cast<f32>(pivot[0]),z=std::bit_cast<f32>(pivot[2]);
    out[3]=std::bit_cast<u32>(x-(std::bit_cast<f32>(in[11])-z));
    out[11]=std::bit_cast<u32>(z+(std::bit_cast<f32>(in[3])-x));
    return out;
}
struct Prior {
    MatrixWords point,direction;
    u16 yaw;
    u32 cursor;
};
inline Prior previous(Memory& state,u32 owner,unsigned slot){
    return {matrix(state,owner+0x8D4+0x30*slot),matrix(state,owner+0x904),
            u16(half(state,owner+0x72)),word(state,owner+0x1CDC)};
}
inline void observe(const Module& mod,Memory& inlet,const CPUState& seed,const Prior& prior,
                    u32 owner,u32 cell,unsigned visit,unsigned point_slot){
    const u32 p=owner+0x8D4+0x30*point_slot,d=owner+0x904;
    const auto live_p=matrix(inlet,p),live_d=matrix(inlet,d);
    const auto pivot=point(inlet,owner+0x20);
    const auto base=matrix(inlet,owner+0x114);
    const auto yaw=half(inlet,owner+0x72),cursor=word(inlet,owner+0x1CDC);
    std::printf("source-launch-basis: %u %04X %04X %08X %08X",visit,prior.yaw,yaw,prior.cursor,cursor);
    print(pivot);
    // +Z column of the actual actor base; do not infer it from a target aim.
    print({base[2],base[6],base[10]});
    for(const auto* m:{&live_p,&live_d,&prior.point,&prior.direction})
        for(u32 value:*m)std::printf(" %08X",value);
    std::putchar('\n');
    for(unsigned arm=0;arm<4;++arm){
        auto fork=inlet;auto cpu=seed;
        if(arm==1){ // change the two sampled matrices, not the pose clock
            store(fork,p,quarter_turn(live_p,pivot));store(fork,d,quarter_turn(live_d,pivot));
        }else if(arm==2){ // previous completed publication; no yaw edit
            store(fork,p,prior.point);store(fork,d,prior.direction);
        }else if(arm==3){ // a late scalar edit cannot replace published pose
            put16(at(fork,owner+0x72),u16(yaw-0x4000u));
        }
        if(mod.run_to_or_return(cpu,fork,initialize,{before_random},nullptr,65536)!=before_random||
           cpu.lr!=0x800E096C||cpu.gpr[28]!=cell||cpu.gpr[31]!=owner||
           *at(fork,cell+0x89)!=point_slot||half(fork,owner+0x774)!=(visit==1?7u:6u))
            fail("source launch basis fork crossed the exact paid initializer");
        std::printf("source-launch-sample: %u %u",visit,arm);
        print(point(fork,cell+0x20));print(point(fork,cell+0x38));std::putchar('\n');
    }
}
} // namespace retail_remote_launch_basis
