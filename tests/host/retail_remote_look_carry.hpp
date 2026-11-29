// Observe the current joint-12 input, late look writer, and next pose inlet.
#pragma once
#include "retail_remote_pose_stages.hpp"
#include "retail_remote_look_inlets.hpp"

namespace retail_remote_look_carry {
using namespace retail_remote_pose_stages;
inline constexpr u32 target_heading=0x80066580,aim=0x8006C728,atan_leaf=0x800452A0,prefix_decay=0x80059F5C,hit_reset=0x8005C290;
using Joint=std::array<u16,3>;
inline Joint joint(Memory& ram,u32 who){
    return {u16(half(ram,who+0x191C)),u16(half(ram,who+0x191E)),u16(half(ram,who+0x1920))};
}
inline void print_joint(const Joint& values){for(auto value:values)std::printf(" %04X",value);}

struct AimInlet {
    u32 actor;
    CPUState seed{};
    Memory ram;
    static void capture(const CPUState& cpu,void* context){
        auto& self=*static_cast<AimInlet*>(context);
        if(!self.ram.empty()||cpu.gpr[3]!=self.actor||cpu.lr!=0x800479B0||
           cpu.gpr[4]||cpu.gpr[5]!=12||cpu.gpr[6]!=3||cpu.gpr[7]!=2||cpu.gpr[8]!=1)
            fail("look trace left row 0 / joint 12 / reference 3 / mode 2");
        self.seed=cpu;self.seed.host_call=nullptr;self.seed.external_user_data=nullptr;
        self.ram.assign(cpu.ram,cpu.ram+cpu.ram_size);
    }
};
struct Angles {
    std::array<std::array<u32,2>,4> args{};
    unsigned count=0;
    static void visit(const CPUState& cpu,void* context){
        auto& angles=*static_cast<Angles*>(context);
        constexpr std::array returns{0x8006C8ECu,0x8006C900u,0x8006C978u,0x8006C98Cu};
        if(angles.count>=returns.size()||cpu.lr!=returns[angles.count])
            fail("look trace changed the four quantized angle sites");
        angles.args[angles.count++]={std::bit_cast<u32>(float(cpu.fpr[1])),std::bit_cast<u32>(float(cpu.fpr[2]))};
    }
};

inline Joint replay_look(const Module& mod,const CPUState& seed,Memory& current,u32 actor,unsigned visit,unsigned seat,
                         unsigned arm,bool inspect_inlets=false){
    auto decision=current;
    auto cpu=seed;cpu.gpr[3]=actor;
    mod.run(cpu,decision,target_heading,65536);
    const auto heading=u16(cpu.gpr[3]);
    const auto prior=joint(current,actor);
    const auto yaw=u16(half(current,actor+0x72));
    const auto has_target=unsigned(word(current,actor+0x508)!=0);
    const auto behavior=word(current,actor+0x5E0);
    const auto gate=*at(current,actor+0x741);
    AimInlet input{actor,{},{}};
    CallObservation seen{aim};seen.visit=AimInlet::capture;seen.context=&input;
    auto look_copy=current;
    cpu=seed;cpu.gpr[3]=actor;
    mod.run_observed(cpu,look_copy,look,seen,65536);
    if(seen.count>1)fail("look tail issued more than one aim call");
    const auto output=joint(look_copy,actor);
    for(unsigned i=0;i<20;++i)
        if(matrix(look_copy,pose_address(actor,i))!=matrix(current,pose_address(actor,i)))
            fail("late look altered the current publisher's matrix");
    if(point(look_copy,actor+0x20)!=point(current,actor+0x20)||
       local_digest(look_copy,actor)!=local_digest(current,actor)||output[2]!=prior[2])
        fail("late look altered the gameplay root, local samples, or joint Z angle");
    std::printf("remote-look-result: %u %u %u %04X %04X %u %08X %02X %u",
                visit,seat,arm,yaw,heading,has_target,behavior,gate,seen.count);
    print_joint(prior);print_joint(output);std::putchar('\n');
    if(inspect_inlets)retail_remote_look_inlets::matrices(current,actor,visit,seat,arm);
    if(seen.count){
        const auto aim_prior=joint(input.ram,actor);
        Angles angles;
        CallObservation quantized{atan_leaf};quantized.visit=Angles::visit;quantized.context=&angles;
        cpu=input.seed;mod.run_observed(cpu,input.ram,aim,quantized,65536);
        if(quantized.count!=angles.count||angles.count!=4u*has_target||joint(input.ram,actor)!=output)
            fail("direct aim replay did not reproduce its late look write");
        std::printf("remote-look-aim: %u %u %u %u",visit,seat,arm,angles.count);
        print_joint(aim_prior);std::putchar('\n');
        for(unsigned i=0;i<angles.count;++i){
            const auto& a=angles.args[i];
            cpu=seed;cpu.fpr[1]=std::bit_cast<float>(a[0]);cpu.fpr[2]=std::bit_cast<float>(a[1]);
            mod.run(cpu,input.ram,atan_leaf,65536);
            std::printf("remote-look-angle: %u %u %u %u %08X %08X %04X\n",
                        visit,seat,arm,i,a[0],a[1],u16(cpu.gpr[3]));
        }
    }
    return output;
}

inline bool watched(unsigned visit){return visit>=1&&visit<=19;}

inline void stage_world(const Module& mod,const CPUState& seed,Memory& staged,u32 actor){
    const auto call=[&](u32 entry,unsigned pass=0){
        auto cpu=seed;cpu.gpr[3]=actor;cpu.gpr[4]=pass;mod.run(cpu,staged,entry,65536);
    };
    call(seed_adjustment);call(world_matrices);call(contacts);call(world_matrices,1);
}
inline void writer_input(Memory& ram,u32 actor,unsigned visit,unsigned seat,unsigned late){
    const auto data=word(ram,actor+0x4AC);
    std::printf("remote-look-writer-input: %u %u %u %u %02X %02X",visit,seat,late,*at(ram,actor+0x18),
                *at(ram,actor+0x660),*at(ram,actor+0x1D98));
    print(point(ram,actor+0x20));print(point(ram,actor+0x50C));
    for(unsigned o=0x15C;o<0x16C;o+=2)std::printf(" %04X",half(ram,data+o));
    std::putchar('\n');
}

inline void observe_late(const Module& mod,const Memory& previous,Memory& pair,Memory& end,const CPUState& seed,
                         unsigned visit,Memory* targets){
    unsigned who=3;
    for(unsigned seat=0;seat<3;++seat){
        const auto actor=actor0+seat*0x1E00;
        if(half(pair,actor+0x20C)==half(end,actor+0x20C))continue;
        if(who!=3)fail("look cut encountered more than one changed hit owner per visit");
        who=seat;
    }
    if(who==3)return;
    const auto actor=actor0+who*0x1E00;
    auto finished=previous;auto cpu=seed;
    Inlets cuts;
    CallObservation hook{0x800466DC};hook.visit=Inlets::capture;hook.context=&cuts;
    if(mod.run_to_or_return(cpu,finished,schedule::dispatch,{0x80264290},&hook,1u<<20))
        fail("late look writer did not return through the coordinator");
    auto& cut=cuts.cuts[who];
    if(cut.calls!=1||cut.seed.lr!=0x8002C88C||*at(cut.ram,actor+0x4A0)||*at(cut.ram,actor+0x661)||
       (*at(cut.ram,schedule::scene+0xD2)&*at(cut.ram,actor+0x3E5))||
       joint(finished,actor)!=joint(end,actor)){
        std::fprintf(stderr,"late look visit %u seat %u wrapper counts %u/%u/%u lr=%08X\n",
                     visit,who,cuts.cuts[0].calls,cuts.cuts[1].calls,cuts.cuts[2].calls,cut.seed.lr);
        fail("late look lost its scoped publisher or returning state");
    }
    auto reset_walk=previous;cpu=seed;
    Inlets resets;
    CallObservation reset_hook{hit_reset};reset_hook.visit=Inlets::capture;reset_hook.context=&resets;
    if(mod.run_to_or_return(cpu,reset_walk,schedule::dispatch,{0x80264290},&reset_hook,1u<<20))
        fail("hit reset probe did not return through the coordinator");
    auto& reset=resets.cuts[who];
    if(reset.calls!=1||joint(reset.ram,actor)!=joint(pair,actor)){
        std::fprintf(stderr,"look hit reset visit %u seat %u counts %u/%u/%u lr=%08X\n",
                     visit,who,resets.cuts[0].calls,resets.cuts[1].calls,resets.cuts[2].calls,reset.seed.lr);
        fail("hit reset did not receive the written pre-pair cache");
    }
    const auto before_reset=joint(reset.ram,actor);
    const auto selector=*at(reset.ram,actor+0x591);
    if(selector>=9)fail("hit reset selector not an ordinary contact route");
    const auto selected=word(reset.ram,0x802D3580+4*selector);
    if(targets)retail_remote_look_inlets::clear(mod,reset.seed,reset.ram,actor,visit,who);
    cpu=reset.seed;mod.run(cpu,reset.ram,hit_reset,65536);
    if(joint(reset.ram,actor)!=joint(cut.ram,actor))
        fail("hit reaction entry did not clear the cache before late publication");
    std::printf("remote-look-hit-reset: %u %u %08X %u %08X",visit,who,reset.seed.lr,selector,selected);
    print_joint(before_reset);print_joint(joint(reset.ram,actor));std::putchar('\n');
    std::printf("remote-look-late: %u %u %08X %u %u",visit,who,cut.seed.lr,half(cut.ram,actor+0x1C6),
                half(cut.ram,actor+0x20C));
    print_joint(joint(pair,actor));print_joint(joint(cut.ram,actor));print_joint(joint(end,actor));std::putchar('\n');
    auto staged=std::move(cut.ram);
    if(targets&&(word(staged,actor+0x508)!=word(*targets,actor+0x508)||
                 point(staged,actor+0x50C)!=point(*targets,actor+0x50C)))
        fail("accepted hit moved the cached target before late publication");
    stage_world(mod,cut.seed,staged,actor);
    for(unsigned bone=0;bone<20;++bone)
        if(matrix(staged,pose_address(actor,bone))!=matrix(end,pose_address(actor,bone)))
            fail("late look read a different source world");
    writer_input(staged,actor,visit,who,1);
    if(replay_look(mod,cut.seed,staged,actor,visit,who,4,bool(targets))!=joint(end,actor))
        fail("late look did not produce the completed visit cache");
}

inline void clear_previous_cache(const Module& mod,const Memory& previous,Memory& regular,const CPUState& seed){
    constexpr auto actor=actor0+0x1E00;
    auto cleared=previous;
    const auto previous_angle=joint(cleared,actor);
    if(previous_angle==Joint{})fail("carry fork needs a nonzero completed look sample");
    put16(at(cleared,actor+0x191C),0);put16(at(cleared,actor+0x191E),0);
    auto cpu=seed;
    Inlets observed;
    CallObservation hook{publisher};hook.visit=Inlets::capture;hook.context=&observed;
    if(mod.run_to_or_return(cpu,cleared,schedule::dispatch,{world_pairs,0x80264290},&hook,1u<<20)!=world_pairs||
       observed.cuts[1].calls!=1||joint(observed.cuts[1].ram,actor)!=Joint{}||
       point(regular,actor+0x20)!=point(cleared,actor+0x20)||
       local_digest(regular,actor)!=local_digest(cleared,actor)||half(regular,actor+0x1C6)!=half(cleared,actor+0x1C6))
        fail("clearing the preceding cache altered anything other than the publisher angle inlet");
    for(unsigned s=0;s<3;++s)for(unsigned i=0;i<20;++i){
        const auto address=pose_address(actor0+s*0x1E00,i);
        if((matrix(regular,address)!=matrix(cleared,address))!=(s==1&&i==12))
            fail("the previous cache did not isolate the next joint 12 matrix");
    }
    const auto count=half(regular,contact::receiver_count);
    if(count!=21||half(cleared,contact::receiver_count)!=count)fail("look cache fork changed the receiver registry extent");
    unsigned targeted=0;
    for(unsigned i=0;i<count;++i){
        const auto cell=word(regular,contact::receiver_registry+4*i);
        if(word(cleared,contact::receiver_registry+4*i)!=cell)fail("look cache fork changed a registry identity");
        const bool bone=word(regular,cell+0x60)==pose_address(actor,12);
        if((point(cleared,cell+0x64)!=point(regular,cell+0x64))!=bone)
            fail("look cache fork did not isolate exactly its receiving centre");
        if(bone){
            ++targeted;
            std::printf("remote-look-clear-previous: 2 1 %u",i);
            print_joint(previous_angle);print(point(regular,cell+0x64));print(point(cleared,cell+0x64));std::putchar('\n');
        }
    }
    if(targeted!=1)fail("look cache fork needs exactly one consuming receiver");
}

inline void observe(const Module& mod,const Memory& previous,Memory& end,const CPUState& seed,unsigned visit,
                    bool inspect_inlets=false){
    auto walk=previous;auto cpu=seed;
    Inlets observed;
    CallObservation hook{publisher};hook.visit=Inlets::capture;hook.context=&observed;
    if(mod.run_to_or_return(cpu,walk,schedule::dispatch,{world_pairs,0x80264290},&hook,1u<<20)!=world_pairs||
       cpu.lr!=0x8002C4D0)fail("look carry missed the original pair pass");
    auto prefix_walk=previous;cpu=seed;
    Inlets prefixes;
    CallObservation incoming{prefix_decay};incoming.visit=Inlets::capture;incoming.context=&prefixes;
    if(mod.run_to_or_return(cpu,prefix_walk,schedule::dispatch,{world_pairs,0x80264290},&incoming,1u<<20)!=world_pairs)
        fail("look prefix did not reach the regular pair pass");
    auto targets=inspect_inlets?retail_remote_look_inlets::targets(mod,previous,seed):Memory{};
    for(unsigned seat=0;seat<observed.cuts.size();++seat){
        const auto actor=actor0+seat*0x1E00;
        auto& cut=observed.cuts[seat];
        if(cut.calls!=1||cut.seed.lr!=0x80054164||*at(cut.ram,actor+0x4A0)||*at(cut.ram,actor+0x661)||
           (*at(cut.ram,schedule::scene+0xD2)&*at(cut.ram,actor+0x3E5)))
            fail("look carry left the ordinary publisher and independent look route");
        const auto previous_angle=[&](){
            const auto* a=previous.data()+(actor-GC_RAM_BASE+0x191C);
            return Joint{u16(u16(a[0])<<8|a[1]),u16(u16(a[2])<<8|a[3]),u16(u16(a[4])<<8|a[5])};
        }();
        std::printf("remote-look-carry: %u %u %04X %u %u",visit,seat,half(cut.ram,actor+0x3E8),
                    half(cut.ram,actor+0x20C),half(end,actor+0x20C));
        print_joint(previous_angle);print_joint(joint(cut.ram,actor));print_joint(joint(walk,actor));print_joint(joint(end,actor));
        std::putchar('\n');
        auto& prefix=prefixes.cuts[seat];
        if(prefix.calls!=1||prefix.seed.lr!=0x80059104||joint(prefix.ram,actor)!=previous_angle)
            fail("look prefix did not receive the previous completed cache");
        const auto config=word(prefix.ram,actor+0x4B0);
        std::printf("remote-look-prefix: %u %u %08X %08X %02X",visit,seat,word(prefix.ram,actor+0x5E0),
                    word(prefix.ram,actor+0x1DC8),*at(prefix.ram,actor+0x661));
        for(unsigned offset=0xB0;offset<0xB8;++offset)
            std::printf(" %02X",*at(prefix.ram,config+offset));
        cpu=prefix.seed;mod.run(cpu,prefix.ram,prefix_decay,65536);
        if(joint(prefix.ram,actor)!=joint(cut.ram,actor))
            fail("look prefix direct replay did not feed publisher inlet");
        print_joint(joint(prefix.ram,actor));std::putchar('\n');
        auto staged=std::move(cut.ram);
        if(inspect_inlets)retail_remote_look_inlets::target(previous,targets,staged,actor,visit,seat);
        stage_world(mod,cut.seed,staged,actor);
        for(unsigned bone=0;bone<20;++bone)
            if(matrix(staged,pose_address(actor,bone))!=matrix(walk,pose_address(actor,bone)))
                fail("look writer did not read the normal current matrices");
        writer_input(staged,actor,visit,seat,0);
        if(replay_look(mod,cut.seed,staged,actor,visit,seat,0,inspect_inlets)!=joint(walk,actor))
            fail("late look writes did not reach the retained pair inlet");
        if(visit==2&&seat==1){
            for(unsigned arm=1;arm<=3;++arm){
                auto fork=staged;
                if(arm==1)put32(at(fork,actor+0x5E0),word(fork,actor+0x5E0)|1u);
                if(arm==2)put32(at(fork,actor+0x508),0);
                if(arm==3)*at(fork,actor+0x741)=1;
                (void)replay_look(mod,cut.seed,fork,actor,visit,seat,arm,inspect_inlets);
            }
        }
    }
    if(visit==2)clear_previous_cache(mod,previous,walk,seed);
    observe_late(mod,previous,walk,end,seed,visit,inspect_inlets?&targets:nullptr);
}
} // namespace retail_remote_look_carry
