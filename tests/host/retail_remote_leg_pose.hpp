// Same-owner replays of the second-world leg and foot leaves.
#pragma once
#include "retail_remote_ground_spring.hpp"

namespace retail_remote_leg_pose {
using namespace retail_remote_ground_spring;
inline constexpr u32 chain=0x80047368,constraint=0x8004784C,normal=0x8003DE80,second_world=0x80046BD0,look=0x80047904;
inline u32 bone_matrix(u32 owner,unsigned bone){return owner+0x8D4+0x30*bone;}
inline int signed_axis(u32 raw){return std::bit_cast<s8>(u8(raw));}
inline void observe_legs(const Module& mod,const Memory& before,Memory& final,const CPUState& seed,u32 owner,unsigned visit){
    const auto run=[&](Memory& ram,u32 entry,u32 r4=0,u32 r5=0,u32 r6=0){
        auto cpu=seed;cpu.gpr[3]=owner;cpu.gpr[4]=r4;cpu.gpr[5]=r5;cpu.gpr[6]=r6;
        mod.run(cpu,ram,entry,65536);
    };
    if(before.at(owner-GC_RAM_BASE+0x1D96)!=2||before.at(owner-GC_RAM_BASE+0x1D97)!=2)
        fail("Remote leg needs both live chain and constraint records");
    auto no_look=before;run(no_look,second_world,1);
    for(unsigned i=0;i<20;++i)if(matrix(no_look,bone_matrix(owner,i))!=matrix(final,bone_matrix(owner,i)))
        fail("Remote look tail changed the leg comparison");
    auto plain=before;
    *at(plain,owner+0x1D97)=0;
    run(plain,second_world,1);run(plain,look);
    for(unsigned i=0;i<20;++i){
        const bool same=matrix(plain,bone_matrix(owner,i))==matrix(final,bone_matrix(owner,i));
        if(same==(i==16||i==19))fail("Remote disabling constraints must change only the two terminal feet");
    }
    auto input=before;
    // The translator fuses the traversal calls; replay the identified leaves
    // with their own original inputs, including only the new parent from pass 2.
    store(input,bone_matrix(owner,13),matrix(no_look,bone_matrix(owner,13)));
    for(unsigned i=0;i<2;++i){
        const unsigned hip=14+3*i,foot=hip+2,rec=owner+0x1A14+16*i,con=owner+0x1A94+4*i;
        if(*at(input,rec+12)!=foot||*at(input,con)!=foot||
           *at(input,owner+0x1994+4*hip+2)!=13||*at(input,owner+0x1994+4*hip)!=hip+1||
           *at(input,owner+0x1994+4*(hip+1))!=foot)
            fail("Remote leg topology or records changed");
        const auto old_foot=matrix(input,bone_matrix(owner,foot));
        run(input,chain,13,i,owner+0x12D4+12*hip);
        if(matrix(input,bone_matrix(owner,hip))!=matrix(final,bone_matrix(owner,hip))||
           matrix(input,bone_matrix(owner,hip+1))!=matrix(final,bone_matrix(owner,hip+1))||
           matrix(input,bone_matrix(owner,foot))!=old_foot)
            fail("Remote direct chain replay didn't join the source second world");
        run(input,constraint,hip+1,i,owner+0x12D4+12*foot);
        if(matrix(input,bone_matrix(owner,foot))!=matrix(final,bone_matrix(owner,foot)))
            fail("Remote direct constraint replay didn't join the source second world");
        auto cpu=seed;cpu.gpr[3]=owner;
        constexpr u32 scratch=stack+0x400;
        cpu.gpr[4]=scratch;cpu.gpr[5]=scratch+12;
        cpu.fpr[1]=std::bit_cast<float>(word(input,owner+0x670));
        const auto origin=first_point(input,owner,foot);
        for(unsigned k=0;k<3;++k)put32(at(input,scratch+4*k),origin[k]);
        mod.run(cpu,input,normal,65536);
        const auto up=point(input,scratch+12);
        if(up!=Point{0,0x3F800000,0})fail("Remote direct constraint normal changed");
        std::printf("leg-inlet: %u %u %d %d %d %d %d",visit,hip,signed_axis(*at(input,rec+13)),
                    signed_axis(*at(input,rec+14)),signed_axis(*at(input,rec+15)),
                    signed_axis(*at(input,con+1)),signed_axis(*at(input,con+2)));
        print(point(input,rec));print(up);
        for(unsigned n=hip;n<=foot;++n)print(point(input,owner+0x12D4+12*n));
        std::putchar('\n');
        std::printf("leg-unconstrained: %u %u",visit,foot);
        for(auto x:matrix(plain,bone_matrix(owner,foot)))std::printf(" %08X",x);
        std::putchar('\n');
    }
}
} // namespace retail_remote_leg_pose
