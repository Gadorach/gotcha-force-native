// Detached controls at two live powered callback inlets. No edited receiver
// or lock is ever sent back to the running world or to the pair pass.
#pragma once
#include "retail_type60_flight.hpp"

namespace retail_type60_lock_loss {
using namespace retail_type60_flight;
inline constexpr u32 powered=0x80144834,gate=0x80083874;
inline constexpr u32 shape_lock=carrier+0xC8,owner_lock=carrier+0xCC,cadence=carrier+0x1CB;
inline constexpr u32 root=carrier+0x20,velocity=carrier+0x38;
inline constexpr u32 centre_distance=0x8020BC88;

struct RunCut {
    unsigned turns=0,straight=0,owner_calls=0;
    u32 point=0;
    static void turn(const CPUState& cpu,void* data){
        if(cpu.lr!=0x80083B54||cpu.gpr[3]!=carrier)return;
        auto& cut=*static_cast<RunCut*>(data);
        ++cut.turns;cut.point=cpu.gpr[4];
    }
    static void move(const CPUState& cpu,void* data){
        if(cpu.lr!=0x80083B70&&cpu.lr!=0x80083B84)return;
        auto& cut=*static_cast<RunCut*>(data);
        if(cpu.gpr[3]!=root||cpu.gpr[4]!=velocity||cpu.gpr[5]!=root)fail("carrier straight-lane operands changed");
        cut.straight=cpu.lr==0x80083B70?1:2;
    }
    static void notify(const CPUState& cpu,void* data){
        if(cpu.lr!=0x800833DC||cpu.gpr[3]!=carrier)return;
        if(cpu.gpr[4]!=victim||cpu.gpr[5]!=1)fail("carrier refresh owner callback changed operands");
        ++static_cast<RunCut*>(data)->owner_calls;
    }
};

inline void candidate(const Module& mod,Memory& fork,const CPUState& seed,unsigned visit,unsigned control,u32 expected_shape){
    const auto shape=word(fork,shape_lock),owner=word(fork,owner_lock);
    if((shape&&shape!=expected_shape)||(owner&&owner!=victim)||word(fork,expected_shape+0x58))
        fail("lock-loss control escaped the captured normal sphere");
    auto checked=fork;auto cpu=seed;
    cpu.gpr[3]=carrier;cpu.fpr[1]=50.;
    CallObservation range{centre_distance};
    mod.run_observed(cpu,checked,gate,range,4096);
    const auto verdict=cpu.gpr[3],after_gate=word(checked,shape_lock);
    const auto cd_before=byte(fork,cadence);
    if(verdict!=unsigned(!after_gate)||(after_gate&&after_gate!=shape)||word(checked,owner_lock)!=owner||
       byte(checked,cadence)!=cd_before||half(checked,carrier+0x1C)!=half(fork,carrier+0x1C))
        fail("range check changed anything beyond the shape lock");
    if(range.count>1||(range.count&&(range.caller!=0x800838FC||range.arguments[0]!=expected_shape+0x64||range.arguments[1]!=root)))
        fail("lock-loss gate used another range geometry");
    u32 squared=0;
    if(range.count){
        auto readout=seed;readout.gpr[3]=expected_shape+0x64;readout.gpr[4]=root;
        mod.run(readout,checked,centre_distance,4096);
        squared=std::bit_cast<u32>(float(readout.fpr[1]));
    }
    auto motion=fork;cpu=seed;cpu.gpr[3]=carrier;
    RunCut cuts;
    CallObservation move{0x8020BA54};move.visit=RunCut::move;move.context=&cuts;
    mod.run_observed(cpu,motion,powered,move,4096);
    motion=fork;cpu=seed;cpu.gpr[3]=carrier;
    CallObservation notify{0x8006D228};notify.visit=RunCut::notify;notify.context=&cuts;
    mod.run_observed(cpu,motion,powered,notify,4096);
    cpu=seed;cpu.gpr[3]=carrier;
    CallObservation turn{turn_to};turn.visit=RunCut::turn;turn.context=&cuts;
    mod.run_observed(cpu,fork,powered,turn,4096);
    if(word(fork,shape_lock)!=after_gate||word(fork,owner_lock)!=owner||byte(fork,carrier+0x18)!=1||
       half(fork,carrier+0x1C)+1!=half(checked,carrier+0x1C)||
       (cuts.turns&&(cuts.turns!=1||cuts.point!=expected_shape+0x64||cuts.straight))||
       (!cuts.turns&&cuts.straight!=(after_gate?1u:2u)))
        fail("lock-loss control did not return through the same powered motion");
    for(unsigned i=0;i<3;++i){
        if(word(fork,root+4*i)!=word(motion,root+4*i)||word(fork,velocity+4*i)!=word(motion,velocity+4*i))
            fail("lock-loss forks changed motion while observing it");
    }
    std::printf("type60-lock-loss: %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u",
                visit,control,unsigned(bool(shape)),unsigned(bool(owner)),unsigned(byte(checked,victim)),
                unsigned(byte(checked,victim+0x83)),unsigned(byte(checked,victim+0x656)),unsigned(cd_before),
                verdict,unsigned(bool(after_gate)),unsigned(byte(fork,cadence)),cuts.turns,cuts.straight,cuts.owner_calls,
                unsigned(half(checked,carrier+0x1C)),unsigned(half(fork,carrier+0x1C)),range.count);
    std::printf(" %08X %08X",squared,word(checked,expected_shape+0x88));
    vec(checked,expected_shape+0x64);vec(checked,root);vec(fork,velocity);vec(fork,root);
    std::putchar('\n');
}

inline void probe(const Module& mod,const Memory& before,const CPUState& seed,unsigned visit){
    auto base=before;auto cpu=seed;
    if(mod.run_to_or_return(cpu,base,retail_scene_entry::dispatch,{powered,0x80264290},nullptr,1u<<20)!=powered||
       cpu.gpr[3]!=carrier||word(base,owner_lock)!=victim||byte(base,cadence)!=33-visit||
       !byte(base,victim)||byte(base,victim+0x83)||byte(base,victim+0x656))
        fail("lock-loss controls need the original grounded powered inlet");
    const auto shape=word(base,shape_lock);
    if(receiver_slot(base,shape)!=8||word(base,shape+0x58)||word(base,shape+0x88)!=std::bit_cast<u32>(20.f))
        fail("lock-loss controls need the original normal Sasuke aim sphere");
    const auto position=[&](Memory& fork,f32 distance){
        const f32 x=std::bit_cast<f32>(word(fork,root));
        put32(contact::at(fork,shape+0x64),std::bit_cast<u32>(f32(x+distance)));
        for(unsigned k:{4u,8u})put32(contact::at(fork,shape+0x64+k),word(fork,root+k));
    };
    for(unsigned control=0;control<(visit==31?2u:14u);++control){
        auto fork=base;
        switch(control){
            case 0:break;
            case 1:*contact::at(fork,victim)=0;break;
            case 2:put32(contact::at(fork,owner_lock),0);break;
            case 3:*contact::at(fork,victim+0x83)=1;break;
            case 4:*contact::at(fork,victim+0x656)=1;break;
            case 5:case 6:case 7:position(fork,float(64+control));break;
            case 8:position(fork,71.f);put32(contact::at(fork,shape+0x88),std::bit_cast<u32>(22.f));break;
            case 9:case 10:continue; // Replayed from the preceding loss, below.
            case 11:*contact::at(fork,victim+0x83)=1;*contact::at(fork,victim+0x656)=1;break;
            case 12:*contact::at(fork,victim+0x83)=1;*contact::at(fork,victim)=0;break;
            case 13:*contact::at(fork,victim+0x83)=1;position(fork,70.f);break;
        }
        candidate(mod,fork,seed,visit,control,shape);
        if(visit==32&&control==1){
            *contact::at(fork,victim)=byte(base,victim);
            position(fork,150.f);
            auto restored=fork;
            candidate(mod,fork,seed,visit,9,shape);
            put32(contact::at(restored,shape_lock),shape);
            candidate(mod,restored,seed,visit,10,shape);
        }
    }
}
}
