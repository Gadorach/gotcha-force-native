// Compare the preceding actor publisher to the regular terminal pair's matrices.
#pragma once
#include "retail_remote_idle_pose.hpp"

namespace retail_remote_pose_stages {
using namespace retail_remote_idle_pose;
constexpr u32 pose_address(u32 owner,unsigned bone){return owner+0x8D4+0x30*bone;}
struct Inlets {
    struct Cut {CPUState seed{};Memory ram;unsigned calls=0;};
    std::array<Cut,3> cuts;
    static void capture(const CPUState& cpu,void* context){
        auto& all=*static_cast<Inlets*>(context);
        const auto who=cpu.gpr[3];
        if(who<actor0||who>actor0+0x3C00||(who-actor0)%0x1E00||cpu.ram_size!=GC_MAIN_RAM_SIZE)
            fail("terminal publisher reached a foreign actor");
        auto& cut=all.cuts[(who-actor0)/0x1E00];
        if(++cut.calls>2)fail("terminal publisher exceeded its visit call budget");
        cut.seed=cpu;cut.seed.host_call=nullptr;cut.seed.external_user_data=nullptr;
        cut.ram.assign(cpu.ram,cpu.ram+cpu.ram_size);
    }
};
inline void matrix_rows(Memory& ram,u32 owner,unsigned visit,unsigned seat,unsigned stage){
    for(unsigned bone=0;bone<20;++bone){
        std::printf("terminal-stage-matrix: %u %u %u %u",visit,seat,stage,bone);
        for(auto w:matrix(ram,pose_address(owner,bone)))std::printf(" %08X",w);
        std::putchar('\n');
    }
}
inline void observe(const Module& mod,const Memory& previous,Memory& pair,const CPUState& seed,unsigned visit){
    auto walk=previous;auto observed=seed;
    Inlets inlets;
    CallObservation capture{publisher};capture.visit=Inlets::capture;capture.context=&inlets;
    if(mod.run_to_or_return(observed,walk,schedule::dispatch,{world_pairs,0x80264290},&capture,1u<<20)!=world_pairs||
       observed.lr!=0x8002C4D0)fail("terminal publisher capture missed the original pair inlet");
    for(unsigned seat=0;seat<inlets.cuts.size();++seat){
        auto& cut=inlets.cuts[seat];
        const auto owner=actor0+seat*0x1E00;
        if(!cut.calls||cut.ram.empty()||*at(cut.ram,owner+0x4A0)||*at(cut.ram,owner+0x661))
            fail("terminal pair left the first/ground/second publisher branch");
        const auto run=[&](Memory& ram,u32 entry,unsigned pass=0){
            auto cpu=cut.seed;cpu.gpr[3]=owner;cpu.gpr[4]=pass;mod.run(cpu,ram,entry,65536);
        };
        auto full=cut.ram;run(full,publisher);
        const bool run_look=!(*at(cut.ram,schedule::scene+0xD2)&*at(cut.ram,owner+0x3E5));
        const auto ground_mode=*at(cut.ram,owner+0x1D98)&15u;
        std::printf("terminal-stage-inlet: %u %u %u %08X %u %02X %08X %u",visit,seat,cut.calls,cut.seed.lr,
                    ground_mode,*at(cut.ram,owner+0x48A),word(cut.ram,owner+0x5E0),unsigned(run_look));
        print(point(cut.ram,owner+0x1DBC));
        for(u32 offset:{0x1D60u,0xB4u,0x670u,0x674u})std::printf(" %08X",word(cut.ram,owner+offset));
        std::putchar('\n');
        const auto joint12=[&](Memory& ram){
            return std::array{half(ram,owner+0x191C),half(ram,owner+0x191E),half(ram,owner+0x1920)};
        };
        const auto before_joints=joint12(cut.ram);
        auto fork=std::move(cut.ram);
        run(fork,seed_adjustment);run(fork,world_matrices);
        const auto first=point(fork,owner+0x1D54);
        std::printf("terminal-stage-adjust: %u %u 0",visit,seat);print(first);
        std::printf(" %08X\n",word(fork,owner+0x1D60));
        matrix_rows(fork,owner,visit,seat,0);
        run(fork,contacts);
        std::printf("terminal-stage-adjust: %u %u 1",visit,seat);
        print(point(fork,owner+0x1D54));std::printf(" %08X\n",word(fork,owner+0x1D60));
        std::printf("terminal-stage-angles: %u %u",visit,seat);
        for(unsigned offset:{0x1D64u,0x1D66u,0x1D68u})std::printf(" %04X",half(fork,owner+offset));
        std::putchar('\n');
        for(unsigned bone=0;bone<20;++bone){
            std::printf("terminal-stage-extra: %u %u %u",visit,seat,bone);
            for(unsigned axis=0;axis<3;++axis)std::printf(" %04X",half(fork,owner+0x18D4+6*bone+2*axis));
            std::putchar('\n');
        }
        const auto chains=*at(fork,owner+0x1D96),feet=*at(fork,owner+0x1D97);
        if(chains>2||feet>2)fail("terminal ground records outside the scoped normal pose");
        std::printf("terminal-stage-records: %u %u %u %u\n",visit,seat,chains,feet);
        for(unsigned i=0;i<chains;++i){
            const auto record=owner+0x1A14+16*i;
            std::printf("terminal-stage-chain: %u %u %u",visit,seat,i);
            print(point(fork,record));
            for(unsigned j=0;j<4;++j)std::printf(" %02X",*at(fork,record+12+j));
            std::putchar('\n');
        }
        for(unsigned i=0;i<feet;++i){
            const auto record=owner+0x1A94+4*i;
            std::printf("terminal-stage-foot: %u %u %u",visit,seat,i);
            for(unsigned j=0;j<3;++j)std::printf(" %02X",*at(fork,record+j));
            std::putchar('\n');
        }
        auto control=fork;
        *at(control,owner+0x1D96)=*at(control,owner+0x1D97)=0;
        run(control,world_matrices,1);
        matrix_rows(control,owner,visit,seat,1);
        control=fork;
        for(unsigned axis=0;axis<3;++axis)put16(at(control,owner+0x191C+2*axis),0);
        run(control,world_matrices,1);
        matrix_rows(control,owner,visit,seat,4);
        const auto second_joints=joint12(fork);
        run(fork,world_matrices,1);
        matrix_rows(fork,owner,visit,seat,2);
        if(run_look)run(fork,look);
        std::printf("terminal-stage-joint12: %u %u",visit,seat);
        for(const auto& sample:{before_joints,second_joints,joint12(fork)})
            for(auto angle:sample)std::printf(" %04X",angle);
        std::putchar('\n');
        matrix_rows(fork,owner,visit,seat,3);
        for(unsigned b=0;b<20;++b){
            const auto addr=pose_address(owner,b);
            const auto wanted=matrix(pair,addr);
            if(matrix(fork,addr)!=wanted||matrix(full,addr)!=wanted||matrix(walk,addr)!=wanted)
                fail("terminal staged and full publisher do not join the current matrix");
        }
        if(point(fork,owner+0x20)!=point(pair,owner+0x20)||local_digest(fork,owner)!=local_digest(pair,owner))
            fail("terminal publisher changed its gameplay root or recovered local samples");
        for(unsigned i=0;i<feet;++i){
            constexpr u32 scratch=stack+0x400;
            const auto bone=*at(fork,owner+0x1A94+4*i);
            if(bone>=20)fail("terminal foot normal escaped the installed rig");
            const auto contact_point=retail_remote_ground_spring::first_point(fork,owner,bone);
            for(unsigned k=0;k<3;++k)put32(at(fork,scratch+4*k),contact_point[k]);
            auto cpu=cut.seed;
            cpu.gpr[3]=owner;cpu.gpr[4]=scratch;cpu.gpr[5]=scratch+12;
            cpu.fpr[1]=std::bit_cast<float>(word(fork,owner+0x670));
            mod.run(cpu,fork,0x8003DE80,65536);
            const auto up=point(fork,scratch+12);
            if(up!=Point{0,0x3F800000,0})fail("terminal foot normal did not select the loaded flat floor");
            std::printf("terminal-stage-normal: %u %u %u",visit,seat,i);print(up);std::putchar('\n');
        }
    }
}
} // namespace retail_remote_pose_stages
