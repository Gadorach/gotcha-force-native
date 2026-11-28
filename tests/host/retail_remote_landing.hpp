// Original movement and recovery calls observed in the loaded key-20 layout.
#pragma once
#include <cmath>
#include "retail_remote_area_pair.hpp"

namespace retail_remote_landing {
using namespace retail_remote_area_pair;
inline constexpr std::array<unsigned,3> handoffs{57,49,52};
inline constexpr u32 floor_pass=0x800677B0,height_and_normal=0x8003E0A8;
inline constexpr u32 landing=0x8005D258,recovery=0x8005D494;
inline constexpr u32 pose_program=0x8004CD24,height_only=0x8003D6E4;
inline constexpr u32 build_offset=0x8004D08C;

inline bool floor_visit(unsigned visit,unsigned seat){return visit==handoffs[seat]||(seat==2&&visit==51);}
inline bool recovery_visit(unsigned visit,unsigned seat){return visit>handoffs[seat]&&visit<=handoffs[seat]+15;}
inline bool watched(unsigned visit){
    for(unsigned seat=0;seat<3;++seat)if(floor_visit(visit,seat)||recovery_visit(visit,seat))return true;
    return false;
}
struct Inlet {
    u32 target,caller;
    CPUState seed{};
    Memory ram;
    static void capture(const CPUState& cpu,void* context){
        auto& out=*static_cast<Inlet*>(context);
        if(cpu.gpr[3]!=out.target||cpu.lr!=out.caller)return;
        if(!out.ram.empty()||cpu.ram_size!=GC_MAIN_RAM_SIZE)fail("landing probe changed original call ownership");
        out.seed=cpu;
        out.seed.host_call=nullptr;
        out.seed.external_user_data=nullptr;
        out.ram.assign(cpu.ram,cpu.ram+cpu.ram_size);
    }
};
inline Inlet observe_call(const Module& mod,const Memory& previous,const CPUState& seed,u32 actor,u32 entry,u32 caller){
    Inlet out{actor,caller,{},{}};
    auto fork=previous;auto cpu=seed;
    CallObservation seen{entry};seen.visit=Inlet::capture;seen.context=&out;
    if(mod.run_to_or_return(cpu,fork,schedule::dispatch,{0x80264290},&seen,1u<<20)||out.ram.empty())
        fail("landing probe could not locate the current returning source call");
    return out;
}
inline void pose_state(Memory& ram,u32 actor,unsigned visit,unsigned seat,unsigned stage){
    std::printf("remote-landing-state: %u %u %u",visit,seat,stage);
    for(unsigned k:{0x544u,0x6FEu,0x5DBu,0x1D98u,0x1DBu})
        std::printf(" %02X",*at(ram,actor+k));
    for(unsigned k:{0x44u,0x48u,0x4Cu,0x50u,0x568u,0x1AD4u,0x1DCCu,0x1CDCu})
        std::printf(" %08X",word(ram,actor+k));
    print(point(ram,actor+0x20));
    for(unsigned k:{0x1D0Eu,0x1D0Fu,0x1D10u})
        std::printf(" %02X",*at(ram,actor+k));
    std::printf(" %08X %08X %04X\n",word(ram,actor+0x5B4),word(ram,actor+0x6D0),half(ram,actor+0x5AE));
}
struct FloorQuery {u32 height;Point normal;bool operator==(const FloorQuery&)const=default;};
inline FloorQuery query_floor(const Module& mod,Memory& ram,const CPUState& seed,u32 actor){
    auto cpu=seed;
    constexpr u32 scratch=stack+0x400;
    cpu.gpr[3]=actor;cpu.gpr[4]=actor+0x20;cpu.gpr[5]=scratch;
    cpu.fpr[1]=std::bit_cast<float>(word(ram,actor+0x668));
    mod.run(cpu,ram,height_and_normal,65536);
    return {std::bit_cast<u32>(float(cpu.fpr[1])),point(ram,scratch)};
}
struct OffsetCalls {
    u32 actor;
    std::array<Inlet,4> calls{};
    unsigned count=0;
    static void capture(const CPUState& cpu,void* context){
        auto& out=*static_cast<OffsetCalls*>(context);
        if(cpu.gpr[3]!=out.actor)return;
        if(out.count==out.calls.size())fail("landing offset writer exceeded its observed call budget");
        auto& call=out.calls[out.count++];
        call.target=out.actor;call.caller=cpu.lr;
        Inlet::capture(cpu,&call);
    }
};
inline u32 observe_offset(const Module& mod,const Memory& previous,const CPUState& seed,unsigned visit,unsigned seat){
    const u32 actor=actor0+0x1E00*seat;
    OffsetCalls calls{actor};
    auto fork=previous;auto cpu=seed;
    CallObservation seen{build_offset};seen.visit=OffsetCalls::capture;seen.context=&calls;
    if(mod.run_to_or_return(cpu,fork,schedule::dispatch,{0x80264290},&seen,1u<<20)||!calls.count)
        fail("landing offset probe could not see its producer");
    u32 first_written=0;
    for(unsigned i=0;i<calls.count;++i){
        auto& in=calls.calls[i];
        const auto before=word(in.ram,actor+0x6D0);
        const auto y=word(in.ram,actor+0x24);
        if(*at(in.ram,actor+0x3E8)==5||*at(in.ram,actor+0x661)||
           !(word(in.ram,actor+0x5E0)&0x40)||*at(in.ram,actor+0x71D))
            fail("landing offset builder left its ordinary joint-driven branch");
        const auto config=word(in.ram,actor+0x4B0);
        const auto body_probe=*at(in.ram,config+0xF);
        if(body_probe>=20)fail("landing offset body probe outside the bound rig");
        const auto joint_y=[&](unsigned bone){return word(in.ram,actor+0x8D4+48*bone+28);};
        const auto body_y=joint_y(body_probe),bone_one_y=joint_y(1);
        const auto centre_adjust=word(in.ram,actor+0x66C),clearance=word(in.ram,actor+0x670);
        const auto weight=word(in.ram,actor+0x6D8);
        std::array<unsigned,4> feet{};
        std::array<u32,4> foot_y{};
        unsigned count=0;
        for(;count<feet.size();++count){
            const auto bone=*at(in.ram,config+0x22+8*count);
            if(bone==255)break;
            if(bone>=20)fail("landing offset foot probe outside the bound rig");
            feet[count]=bone;foot_y[count]=joint_y(bone);
        }
        cpu=in.seed;mod.run(cpu,in.ram,build_offset,65536);
        if(!i)first_written=word(in.ram,actor+0x6D0);
        std::printf("remote-landing-offset: %u %u %u %08X %08X %08X %08X\n",visit,seat,i,in.caller,
                    y,before,word(in.ram,actor+0x6D0));
        std::printf("remote-landing-offset-operands: %u %u %u %08X %u %08X %08X %08X %08X %u",visit,seat,i,
                    bone_one_y,body_probe,body_y,centre_adjust,clearance,weight,count);
        for(unsigned j=0;j<count;++j)std::printf(" %u %08X",feet[j],foot_y[j]);
        std::putchar('\n');
    }
    return first_written;
}
inline void observe_floor(const Module& mod,const Memory& previous,Memory& finished,const CPUState& seed,
                          unsigned visit,unsigned seat){
    const u32 actor=actor0+0x1E00*seat;
    auto probe=observe_call(mod,previous,seed,actor,floor_pass,0x8005CDA4);
    auto query=probe.ram;
    const auto floor=query_floor(mod,query,probe.seed,actor);
    if(floor!=FloorQuery{0,{0,0x3F800000,0}}||word(probe.ram,actor+0x754)||
       *at(probe.ram,actor+0x7C9)||*at(probe.ram,actor+0x1DB))fail("only the observed flat unattached floor path is qualified");
    std::printf("remote-landing-floor: %u %u",visit,seat);
    print(point(probe.ram,actor+0x20));print(point(probe.ram,actor+0x2C));
    for(unsigned k:{0x668u,0x6D0u,0x6D4u,0x698u,0x754u})
        std::printf(" %08X",word(probe.ram,actor+k));
    std::printf(" %02X %02X %08X",*at(probe.ram,actor+0x7C9),*at(probe.ram,actor+0x1DB),floor.height);
    print(floor.normal);std::putchar('\n');
    auto untouched=probe.ram;auto cpu=probe.seed;mod.run(cpu,untouched,floor_pass,65536);
    std::printf("remote-landing-floor-result: %u %u %u",visit,seat,cpu.gpr[3]);
    print(point(untouched,actor+0x20));print(point(finished,actor+0x20));std::putchar('\n');
    const float equal=-std::bit_cast<float>(word(probe.ram,actor+0x24));
    for(unsigned arm=0;arm<4;++arm){
        auto fork=probe.ram;
        const auto offset=arm==0?0.f:arm==2?std::nextafter(equal,INFINITY):equal;
        put_float(at(fork,actor+0x6D0),offset);
        if(arm==3)put_float(at(fork,actor+0x30),-equal-1); // upward displacement, same plane/equality
        auto selected=fork;
        if(query_floor(mod,selected,probe.seed,actor)!=floor)fail("landing offset control changed the selected plane");
        cpu=probe.seed;mod.run(cpu,fork,floor_pass,65536);
        if(half(fork,actor+0x1C6)!=half(probe.ram,actor+0x1C6)||
           *at(fork,actor+0x6FE)!=*at(probe.ram,actor+0x6FE))
            fail("floor operand control changed HP or selected a recovery program");
        std::printf("remote-landing-floor-control: %u %u %u %08X %u",visit,seat,arm,std::bit_cast<u32>(offset),cpu.gpr[3]);
        print(point(fork,actor+0x20));std::putchar('\n');
    }
    const auto early_offset=observe_offset(mod,previous,seed,visit,seat);
    if(visit==51&&seat==2){
        auto fork=probe.ram;
        put32(at(fork,actor+0x6D0),early_offset);
        auto selected=fork;
        if(query_floor(mod,selected,probe.seed,actor)!=floor)fail("early offset control changed the selected plane");
        cpu=probe.seed;mod.run(cpu,fork,floor_pass,65536);
        std::printf("remote-landing-early-offset-control: %u %u %08X %u",visit,seat,early_offset,cpu.gpr[3]);
        print(point(fork,actor+0x20));std::putchar('\n');
    }
}
inline void observe_program_visit(const Module& mod,Memory& ram,const CPUState& seed,u32 entry,u32 actor,
                                  u32 caller,unsigned visit,unsigned seat,unsigned stage){
    Inlet program{actor,caller,{},{}};
    CallObservation seen{pose_program};seen.visit=Inlet::capture;seen.context=&program;
    auto cpu=seed;mod.run_observed(cpu,ram,entry,seen,65536);
    if(program.ram.empty()||seen.count!=1||program.seed.gpr[4]!=15)
        fail("unexpected pose program visit in landing or recovery");
    const auto print_program=[&](){
        std::printf(" %02X %02X %08X",*at(program.ram,actor+0x1D0E),
                    *at(program.ram,actor+0x1D98),word(program.ram,actor+0x1AD4));
    };
    std::printf("remote-landing-program: %u %u %u %08X",visit,seat,stage,caller);
    print_program();
    auto leaf=program.seed;mod.run(leaf,program.ram,pose_program,65536);
    print_program();std::putchar('\n');
}
inline void observe_slide_floor(const Module& mod,Inlet& probe,u32 actor,unsigned visit,unsigned seat){
    Inlet floor{actor,0x8005D30C,{},{}};
    CallObservation seen{height_only};seen.visit=Inlet::capture;seen.context=&floor;
    auto cpu=probe.seed;mod.run_observed(cpu,probe.ram,landing,seen,65536);
    if(floor.ram.empty()||floor.seed.gpr[4]!=actor+0x20)fail("first slide did not request its own floor height");
    auto leaf=floor.seed;mod.run(leaf,floor.ram,height_only,65536);
    std::printf("remote-landing-slide-floor: %u %u %08X\n",visit,seat,std::bit_cast<u32>(float(leaf.fpr[1])));
}
inline void observe(const Module& mod,const Memory& previous,Memory& finished,const CPUState& seed,unsigned visit,
                    bool program_controls=false){
    for(unsigned seat=0;seat<3;++seat){
        const u32 actor=actor0+0x1E00*seat;
        if(floor_visit(visit,seat))observe_floor(mod,previous,finished,seed,visit,seat);
        else if(recovery_visit(visit,seat)){
            const u32 entry=visit<=handoffs[seat]+8?landing:recovery;
            auto probe=observe_call(mod,previous,seed,actor,entry,0x8005C708);
            pose_state(probe.ram,actor,visit,seat,0);
            const unsigned age=visit-handoffs[seat];
            const u32 caller=age==2?0x8005D3B0:age>=4&&age<=8?0x8005D428:age>=10?0x8005D978:0;
            if(age==4){
                auto fork=probe.ram;auto edge=probe.seed;
                if(word(fork,actor+0x5B4))fail("landing input control requires an unpressed held-word inlet");
                put32(at(fork,actor+0x5B4),0x200);
                if(program_controls)observe_program_visit(mod,fork,edge,entry,actor,caller,visit,seat,3);
                else mod.run(edge,fork,entry,65536);
                if(half(fork,actor+0x1C6)!=half(probe.ram,actor+0x1C6))
                    fail("landing input control changed HP");
                pose_state(fork,actor,visit,seat,3);
            }
            if(program_controls&&(age==2||age==4||age==8||age==10||age==11||age==15)){
                auto fork=probe.ram;auto controlled=probe.seed;
                if(*at(fork,actor+0x1D0E)||!(*at(fork,actor+0x579)&2))
                    fail("recovery program control left its active, unfinished lane");
                const bool force=age==4||age==11;
                if(force)*at(fork,actor+0x1D0E)=1;
                else *at(fork,actor+0x579)&=~2u;
                observe_program_visit(mod,fork,controlled,entry,actor,caller,visit,seat,force?4:5);
                if(half(fork,actor+0x1C6)!=half(probe.ram,actor+0x1C6))
                    fail("recovery program control changed HP");
                pose_state(fork,actor,visit,seat,force?4:5);
            }
            auto cpu=probe.seed;
            if(program_controls&&age==1)observe_slide_floor(mod,probe,actor,visit,seat);
            else if(program_controls&&caller)observe_program_visit(mod,probe.ram,cpu,entry,actor,caller,visit,seat,1);
            else mod.run(cpu,probe.ram,entry,65536);
            pose_state(probe.ram,actor,visit,seat,1);
            pose_state(finished,actor,visit,seat,2);
        }
    }
}
} // namespace retail_remote_landing
