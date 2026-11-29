// Same-visit forks of the cast release and the independent receiver writers.
#pragma once
#include <cstdint>
#include "retail_remote_landing.hpp"
#include "retail_scene_entry.hpp"
#include "retail_stationary_contact.hpp"

namespace retail_live_type60 {
using namespace retail_fixture;
namespace contact=retail_stationary_contact;
using Memory=std::vector<u8>;
inline constexpr u32 cast=0x8014452C,program=0x8004CD24,bind_shape=0x8008AC80;
inline constexpr u32 effect=0x80176EC0,consume=0x800681E4,delta=0x8043612C;
inline constexpr u32 victim=0x81020000,caster=victim+0x1E00,stock=caster+0x784;
inline constexpr u32 carrier=0x8107B000,attack_list=0x803C477C,attack_count=0x8043B5A0-21328;
struct Route {
    u16 model,member,hp;
    u32 view_bytes,program_return,release_site;
    unsigned key;
    int steps;
};
inline constexpr std::array routes{
    Route{0x0902,636,150,182700,0x80160298,0x801602FC,0,1},
    Route{0x0907,640,150,178328,0x801B6884,0x801B68E8,1,-1},
    Route{0x0909,642,180,186476,0x80160298,0x8016030C,2,2},
    Route{0x090C,645,180,186168,0x801B6884,0x801B68F8,3,-2},
};
inline unsigned byte(Memory& ram,u32 address){return *contact::at(ram,address);}
inline u32 word(Memory& ram,u32 address){return be32(contact::at(ram,address));}
inline u16 half(Memory& ram,u32 address){return contact::half(ram,address);}

inline u32 sasuke_core_sphere(Memory& ram){
    const auto count=half(ram,contact::receiver_count);
    if(count!=18||half(ram,attack_count)>1)fail("live size receiver registry left the normal body/attack lists");
    u32 sphere=0;
    const auto descriptor=word(ram,victim+0x3FC)+32+9*80;
    for(unsigned j=0;j<count;++j){
        const auto cell=word(ram,contact::receiver_registry+4*j);
        if(word(ram,cell+0x20)!=victim||word(ram,cell+0x28)!=descriptor)continue;
        if(sphere||word(ram,cell+0x58))fail("live Sasuke sphere identity");
        sphere=cell;
    }
    if(!sphere)fail("the live body lost its exact sphere");
    return sphere;
}

inline void observe_release(const Module& mod,const Memory& before,const CPUState& seed,unsigned arm,Route route=routes[0]){
    auto copy=before;auto cpu=seed;
    retail_remote_landing::Inlet inlet{};
    inlet.target=caster;inlet.caller=route.program_return;
    CallObservation program_call{program};program_call.visit=retail_remote_landing::Inlet::capture;program_call.context=&inlet;
    auto stop=mod.run_to_or_return(cpu,copy,retail_scene_entry::dispatch,{0x80087CF0,0x80264290},&program_call,1u<<20);
    if(stop!=0x80087CF0||inlet.ram.empty()||inlet.seed.gpr[4]!=15||byte(inlet.ram,caster+0x540)!=2)
        fail("live Patra X missed the release program's exact inlet");
    cpu=inlet.seed;mod.run(cpu,inlet.ram,program,65536);
    if(byte(inlet.ram,caster+0x1CEF)!=1||byte(inlet.ram,caster+0x1CF0)!=1||
       half(inlet.ram,stock)!=2||byte(inlet.ram,carrier))
        fail("the live Patra X program did not supply the exact unspent release event");
    copy=before;cpu=seed;
    CallObservation factory{cast};
    stop=mod.run_to_or_return(cpu,copy,retail_scene_entry::dispatch,{0x80087CF0,0x80264290},&factory,1u<<20);
    if(stop!=0x80087CF0||cpu.lr!=0x80029490||factory.count!=1||factory.caller!=route.release_site||
        factory.arguments[0]!=caster||factory.arguments[1]!=route.key||half(copy,stock)!=1||byte(copy,caster+0x1CEF)||
       byte(copy,caster+0x1CF0)||!byte(copy,carrier)||byte(copy,carrier+0x18)||byte(copy,carrier+0x10)!=60||
        byte(copy,carrier+0x11)!=route.key||word(copy,carrier+0x8C)!=caster||word(copy,carrier+0x90)!=caster)
        fail("the live release did not debit before producing the unbound type-60 carrier");
    std::printf("live-size-release: %u 1 1 2 1 %08X %u\n",arm,factory.caller,route.key);
}

inline void observe_shape(const Module& mod,const Memory& before,Memory& joined,const CPUState& seed,unsigned arm){
    auto copy=before;auto cpu=seed;
    CallObservation bind{bind_shape};
    if(mod.run_to_or_return(cpu,copy,retail_scene_entry::dispatch,{0x80264290},&bind,1u<<20)||
       bind.count!=1||bind.caller!=0x801446C4||bind.arguments[0]!=carrier||bind.arguments[1]!=6||
       half(joined,attack_count)!=1||byte(joined,carrier+0x18)!=1)
        fail("live size carrier did not pass its separate group-6 shape bind");
    const auto cell=word(joined,attack_list);
    if(word(joined,cell+0x20)!=carrier||word(joined,cell+0x24)!=caster||word(joined,cell+0x58)||
       word(joined,cell+0x28)!=word(joined,caster+0x3FC)+0xAA0+7*80||
       word(joined,cell+0x88)!=std::bit_cast<u32>(50.f))
        fail("live type-60 publication changed its caster, descriptor or sphere");
    std::printf("live-size-bind: %u %08X 6 7 %08X %08X %08X %08X\n",arm,bind.caller,word(joined,cell+0x88),
                word(joined,cell+0x64),word(joined,cell+0x68),word(joined,cell+0x6C));
}

inline void observe_hit(const Module& mod,const Memory& before,const CPUState& seed,unsigned arm,unsigned visit,
                        u32 effect_cell=0,Route route=routes[0]){
    auto copy=before;auto cpu=seed;
    CallObservation hp{contact::hp_write};
    if(mod.run_to_or_return(cpu,copy,retail_scene_entry::dispatch,{0x80264290},&hp,1u<<20)||
       hp.count!=1||hp.caller!=0x8002F1D8||hp.arguments[0]!=victim||hp.arguments[1]||half(copy,victim+0x1C6)!=180)
        fail("live type-60 did not use the ordinary zero-HP writer on Sasuke");
    copy=before;cpu=seed;
    CallObservation fx{effect};
    const unsigned selector=route.steps<0?2:1;
    const u32 effect_site=route.steps<0?0x8002F798u:0x8002F848u;
    if(mod.run_to_or_return(cpu,copy,retail_scene_entry::dispatch,{0x80264290},&fx,1u<<20)||
        fx.count!=1||fx.caller!=effect_site||fx.arguments[0]!=victim||fx.arguments[1]!=selector||
        fx.arguments[2]!=1||half(copy,contact::free_count+4)||
        (effect_cell&&(!byte(copy,effect_cell)||byte(copy,effect_cell+0x10)!=33||word(copy,effect_cell+0x8C)!=victim)))
         fail("live contact did not request its separate recipient effect with the offered resources");
    copy=before;cpu=seed;
    const auto stop=mod.run_to_or_return(cpu,copy,retail_scene_entry::dispatch,{consume,0x80264290},nullptr,1u<<20);
    if(stop!=consume||cpu.lr!=0x8002C5D4||cpu.gpr[3]!=victim||std::bit_cast<std::int32_t>(cpu.gpr[4])!=route.steps||
        std::bit_cast<std::int8_t>(u8(byte(copy,delta)))!=route.steps||byte(copy,delta+1)||
        half(copy,victim+0x20C)!=1||half(copy,victim+0x750)||
       word(copy,victim+0xB4)!=0x3F800000||word(copy,victim+0xB8)!=0x3F800000)
         fail("live zero-HP contact did not queue the signed step before the separate size consumer");
    std::printf("live-size-hit: %u %u %08X 0 %08X %u 1 %u %08X %d 1 %08X %08X\n",arm,visit,hp.caller,fx.caller,selector,
                 unsigned(bool(effect_cell)),
                 cpu.lr-4,route.steps,word(copy,victim+0xB4),word(copy,victim+0xB8));
}
} // namespace retail_live_type60
