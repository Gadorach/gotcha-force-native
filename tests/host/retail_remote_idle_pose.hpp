// Neutral source continuation and exact-matrix cuts for the two paid B visits.
#pragma once
#include "retail_remote_launch_basis.hpp"
#include "retail_remote_ground_spring.hpp"
#include "retail_remote_leg_pose.hpp"

namespace retail_remote_idle_pose {
using namespace retail_remote_launch_basis;
inline constexpr u32 publisher=0x800465FC,seed_adjustment=0x80046754,
    world_matrices=0x80046BD0,contacts=0x80046E7C,look=0x80047904;

inline u64 local_digest(Memory& ram,u32 owner){
    u64 hash=0xCBF29CE484222325ull;
    // Ordinary local lane's 20 quaternions, translations and scales.
    // Do not hash accumulated world/contact state into the loop comparison.
    for(const auto& span:{std::pair{0xED4u,20u*16u},std::pair{0x12D4u,20u*12u},std::pair{0x15D4u,20u*12u}})
        for(unsigned i=0;i<span.second;++i)hash=(hash^*at(ram,owner+span.first+i))*0x100000001B3ull;
    return hash;
}
inline void neutral_series(const Module& mod,Memory fork,const CPUState& seed,u32 owner,u32 scene){
    constexpr unsigned visits=123;
    const auto root=point(fork,owner+0x20);
    const auto prints=[&](unsigned n){
        const auto cursor=word(fork,owner+0x1CDC);
        std::printf("source-idle-visit: %u %08X %016llX %08X %08X %08X",n,cursor,
                    static_cast<unsigned long long>(local_digest(fork,owner)),word(fork,owner+0x12E4),
                    word(fork,owner+0x1D58),word(fork,owner+0x1D60));
        for(unsigned slot:{1u,4u,8u}){
            const auto m=matrix(fork,owner+0x8D4+0x30*slot);
            print({m[3],m[7],m[11]});
        }
        std::putchar('\n');
    };
    prints(0);
    for(unsigned n=1;n<=visits;++n){
        const std::array prior{word(fork,scene+168),word(fork,scene+172),word(fork,scene+176)};
        auto cpu=seed;CallObservation launches{0x800E058C};
        if(mod.run_to_or_return(cpu,fork,schedule::dispatch,{0x80264290},&launches,1u<<20)||
           word(fork,scene+168)!=prior[0]+1||word(fork,scene+172)!=prior[1]+1||word(fork,scene+176)!=prior[2]+1||
           launches.count||half(fork,owner+0x774)!=8||half(fork,owner+0x72)||point(fork,owner+0x20)!=root||
           half(fork,attack_count)||half(fork,contact::receiver_count)!=20)
            fail("Remote neutral pose continuation left its loaded layout or coordinator");
        prints(n);
    }
}
struct PaidPose {
    u32 owner;
    CPUState seed{};
    Memory ram;
    static void capture(const CPUState& cpu,void* context){
        auto& out=*static_cast<PaidPose*>(context);
        if(cpu.gpr[3]!=out.owner||cpu.lr!=0x80054164)return;
        if(!out.ram.empty()||cpu.ram_size!=GC_MAIN_RAM_SIZE)fail("Remote paid pose publisher boundary changed");
        out.seed=cpu;
        // The active cut and its user data are borrowed from the surrounding
        // dispatch. A later independent replay must not retain either.
        out.seed.host_call=nullptr;
        out.seed.external_user_data=nullptr;
        out.ram.assign(cpu.ram,cpu.ram+cpu.ram_size);
    }
};
inline void paid(const Module& mod,PaidPose& inlet,Memory& initializer,CPUState launch_seed,
                 u32 cell,unsigned visit,unsigned slot,u32 scene,bool inspect_spring=false,bool inspect_legs=false){
    const auto owner=inlet.owner,p=owner+0x8D4+0x30*slot;
    if(inlet.ram.empty())fail("Remote paid launch lost its preceding actor pose publisher");
    const auto stamp=[&](Memory& ram,const char* tag){
        std::printf("source-idle-%s: %u",tag,visit);
        for(u32 field:{owner+0x1CDC,owner+0x12E4,owner+0x1DC0,owner+0x1D58,owner+0x1D60,
                       owner+0x904+28,p+28})
            std::printf(" %08X",word(ram,field));
        const auto values=matrix(ram,p);
        for(auto v:values)std::printf(" %08X",v);
        std::putchar('\n');
    };
    if(*at(inlet.ram,owner+0x4A0)||*at(inlet.ram,owner+0x661)||
       (*at(inlet.ram,scene+0xD2)&*at(inlet.ram,owner+0x3E5)))
        fail("Remote paid pose first/ground/second/look branch changed");
    stamp(inlet.ram,"publisher-inlet");
    const auto call=[&](Memory& ram,u32 entry,u32 pass=0){
        auto cpu=inlet.seed;cpu.gpr[3]=owner;cpu.gpr[4]=pass;
        mod.run(cpu,ram,entry,65536);
    };
    // The translated module can keep these calls within one native chunk.
    // Replay the actual branch's four stages and compare to the full source
    // publisher and the joined initializer, not an assumed partial return.
    auto fork=inlet.ram;
    call(fork,seed_adjustment);call(fork,world_matrices);
    stamp(fork,"first-pass");
    const u32 old_adjust=word(fork,owner+0x1D58);
    const auto flags=word(fork,owner+0x5E0);
    const unsigned index=*at(fork,owner+0x1D98)&15u;
    if(flags&0x20000000u)fail("Remote pose did not select the indexed grounded callback");
    const u32 handler=word(fork,0x802D0D60+4*index);
    std::printf("source-idle-ground: %u %u %08X\n",visit,index,handler);
    Memory only_ground_y;
    if(inspect_spring){
        retail_remote_ground_spring::observe(mod,fork,inlet.seed,owner,visit);
        retail_remote_ground_spring::matrices(fork,owner,visit,0);
        only_ground_y=fork;
    }
    call(fork,contacts);
    auto no_ground_y=fork;
    call(fork,world_matrices,1);
    stamp(fork,"before-look");
    call(fork,look);
    stamp(fork,"final");
    if(inspect_spring)retail_remote_ground_spring::matrices(fork,owner,visit,1);
    if(inspect_legs)retail_remote_leg_pose::observe_legs(mod,no_ground_y,fork,inlet.seed,owner,visit);
    auto full=inlet.ram;call(full,publisher);
    if(inspect_spring)for(unsigned bone=0;bone<20;++bone)
        if(const auto address=owner+0x8D4+0x30*bone;
           matrix(full,address)!=matrix(fork,address)||matrix(initializer,address)!=matrix(fork,address))
            fail("Remote ground spring published a foreign full-rig matrix");
    if(matrix(full,p)!=matrix(fork,p)||matrix(full,owner+0x904)!=matrix(fork,owner+0x904))
        fail("Remote staged pose differs from the full original publisher");
    if(matrix(fork,p)!=matrix(initializer,p)||matrix(fork,owner+0x904)!=matrix(initializer,owner+0x904))
        fail("Remote paid initializer is not using the ordinary final published matrices");
    if(inspect_spring){
        // The complementary control: keep the first-world state and use only
        // the new adjustment. Clear the retained contact/constraint counts
        // too, so the second pass cannot consume records from the prior visit.
        *at(only_ground_y,owner+0x1D96)=0;
        *at(only_ground_y,owner+0x1D97)=0;
        put32(at(only_ground_y,owner+0x1D58),word(fork,owner+0x1D58));
        call(only_ground_y,world_matrices,1);call(only_ground_y,look);
        retail_remote_ground_spring::matrices(only_ground_y,owner,visit,2);
    }
    // Change only the one grounded adjustment out of that pass. Its prior
    // value is the original first-pass value, not an injected pose sample.
    put32(at(no_ground_y,owner+0x1D58),old_adjust);
    call(no_ground_y,world_matrices,1);call(no_ground_y,look);
    stamp(no_ground_y,"prior-adjust-y");

    // Keep the already authorized launch and substitute the two matrices
    // produced by the single-field control. Stop before RNG as usual.
    auto launch=initializer;
    for(const u32 address:{p,owner+0x904})store(launch,address,matrix(no_ground_y,address));
    if(mod.run_to_or_return(launch_seed,launch,initialize,{before_random},nullptr,65536)!=before_random||
       launch_seed.lr!=0x800E096C||launch_seed.gpr[28]!=cell||launch_seed.gpr[31]!=owner||
       *at(launch,cell+0x89)!=slot||half(launch,owner+0x774)!=(visit==1?7u:6u))
        fail("Remote grounded-y control escaped the original paid initializer");
    std::printf("source-idle-adjust-launch: %u",visit);
    print(point(launch,cell+0x20));print(point(launch,cell+0x38));std::putchar('\n');
}
} // namespace retail_remote_idle_pose
