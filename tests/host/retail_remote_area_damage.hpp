// Exact key-20 damage inlets from the loaded returning pair walk.
#pragma once
#include "retail_remote_area_pair.hpp"

namespace retail_remote_area_damage {
using namespace retail_remote_area_pair;
inline constexpr u32 row=0x802C49E8,settings_global=0x8043B5A0-31824;
inline constexpr u32 mode_global=0x8043B5A0-31856,scene_global=0x8043B5A0-31852;
inline constexpr u32 owner=actor0+0x1E00,hp_mirror=0x803B069C,force_mirror=0x803B068C;
constexpr bool body(u32 addr){return addr==actor0||addr==owner||addr==owner+0x1E00;}
inline unsigned byte(Memory& ram,u32 addr){return *at(ram,addr);}

inline u32 receiver_bank(Memory& ram,u32 actual,u32 link){
    if(link&&byte(ram,actual+0x83)&&!byte(ram,link+0x83))return link;
    return actual;
}
inline void print_actor(Memory& ram,u32 who,unsigned visit,unsigned role){
    if(!body(who)||byte(ram,who+0x83)||!byte(ram,who)||byte(ram,who+0x18)!=1)
        fail("key-20 amount inputs require an admitted ordinary fighter bank");
    const auto team=byte(ram,who+0x88),slot=byte(ram,who+0x3E4),config=word(ram,who+0x4AC);
    const auto settings=word(ram,settings_global),scene=word(ram,scene_global);
    if(team>1||slot>2||!settings||!scene||!config||byte(ram,settings+team)>=32)
        fail("key-20 amount input crossed the loaded team/slot tables");
    std::printf("remote-damage-actor: %u %u %u %u %04X %u %u %u %u %u %u %u %u %u %u %u %u %08X %08X\n",
        visit,role,team,slot,half(ram,who+0x3E8),byte(ram,who+0x3E6),byte(ram,who+0x43A),byte(ram,settings+team),
        half(ram,who+0x1C4),half(ram,who+0x1C6),half(ram,hp_mirror+2*slot),
        word(ram,force_mirror+4*team),word(ram,scene+0x114+60*team),
        byte(ram,who+0x6FC),byte(ram,who+0x6CA),byte(ram,config+156),byte(ram,config+157),
        word(ram,who+0xB4),word(ram,who+0x5E0));
    std::printf("remote-damage-force-selector: %u %u %u\n",visit,role,byte(ram,config+158));
}

inline void writer(const Module& mod,Memory& ram,Memory& original,const CPUState& inlet,
                   unsigned visit,unsigned arm,u32 actual,u32 receive,unsigned expected_request,Memory* retained){
    auto cpu=inlet;
    if(mod.run_to_or_return(cpu,ram,world_pairs,{contact::hp_write},nullptr,65536)!=contact::hp_write||
       cpu.lr!=0x8002F1DC||cpu.gpr[3]!=actual||cpu.gpr[4]!=expected_request||cpu.gpr[21]!=receive)
        fail("accepted key-20 amount did not reach the planned HP leaf");
    const auto before=half(ram,actual+0x1C6),last_token=half(ram,actual+0x20C);
    const auto bank=receiver_bank(ram,actual,word(ram,actual+0x90));
    const auto sampled_hp=half(ram,hp_mirror+2*byte(ram,bank+0x3E4));
    const auto enemy=word(ram,owner+0x418)-word(original,owner+0x418);
    const auto ally=word(ram,owner+0x42C)-word(original,owner+0x42C);
    const auto received=word(ram,actual+0x41C)-word(original,actual+0x41C);
    mod.finish_stopped_leaf(cpu,contact::hp_write,164);
    const auto after=half(ram,actual+0x1C6);
    if(after!=before-std::min(before,expected_request)||(retained&&after!=half(*retained,actual+0x1C6)))
        fail("key-20 writer changed the actual removed HP");
    std::printf("remote-damage-write: %u %u %u %u %u %u %u %u %u %u\n",
                visit,arm,before,expected_request,after,enemy,ally,received,last_token,sampled_hp);
}

inline void probe(const Module& mod,Memory& pair,const CPUState& inlet,Memory& retained,
                  unsigned visit,u32 attack_shape,u32 actual,unsigned expected_request){
    auto at_amount=pair;auto cpu=inlet;
    if(inlet.lr!=0x8002C4D0||mod.run_to_or_return(cpu,at_amount,world_pairs,{contact::amount_entry},nullptr,65536)!=contact::amount_entry||
       cpu.lr!=0x8002F10C||cpu.gpr[3]!=row||cpu.gpr[4]!=word(at_amount,attack_shape+0x20)||cpu.gpr[5]!=actual)
        fail("key-20 damage replay did not cut at the original accepted amount inlet");
    const auto receive=cpu.gpr[21],source=cpu.gpr[4];
    unsigned ordinal=0;
    const auto count=half(at_amount,contact::receiver_count);
    while(ordinal<count&&word(at_amount,contact::receiver_registry+4*ordinal)!=receive)++ordinal;
    const auto link=word(at_amount,actual+0x90),credit=word(at_amount,source+0x90);
    const auto effective=receiver_bank(at_amount,actual,link);
    if(count>receiver_slots+1||ordinal>=count||word(at_amount,receive+0x20)!=actual||credit!=owner||
       word(at_amount,attack_shape+0x24)!=owner||half(at_amount,source+0x26C)!=3||
       half(at_amount,row)!=20||(link&&!body(link))||!body(effective))
        fail("key-20 amount left its exact loaded source or receiver publication");
    const unsigned seat=body(actual)?(actual-actor0)/0x1E00:3;
    const unsigned link_seat=link?(link-actor0)/0x1E00:9;
    const auto mode=word(at_amount,mode_global);
    if(!mode)fail("missing amount mode state");
    std::printf("remote-damage-inlet: %u %u %u %u %u %u %u %04X %04X %08X %u %u %08X %u %04X\n",
        visit,seat,ordinal,count,half(at_amount,row),byte(at_amount,row+6),byte(at_amount,row+7),
        half(at_amount,row+16),half(at_amount,row+18),word(at_amount,source+0xC4),byte(at_amount,mode+50),
        byte(at_amount,actual+0x83),word(at_amount,actual+0x5A0),byte(at_amount,actual+0x71A),half(at_amount,actual+0x59C));
    std::printf("remote-damage-links: %u %u %u %u %u %u %u\n",visit,1u,link_seat,
        (effective-actor0)/0x1E00,byte(at_amount,actual+0x88),half(at_amount,actual+0x1C6),
        half(pair,actual+0x20C));
    print_actor(at_amount,credit,visit,0);print_actor(at_amount,effective,visit,1);
    const auto inlet_cpu=cpu;
    for(unsigned arm=0;arm<9;++arm){
        auto fork=at_amount;cpu=inlet_cpu;
        const auto flags=half(fork,row+16);
        if(arm==1)put16(at(fork,row+16),u16(flags^0x1000));
        if(arm==2)put_float(at(fork,source+0xC4),2);
        if(arm==3||arm==4)*at(fork,effective+0x6CA)=2;
        if(arm==4)put16(at(fork,row+18),u16(half(fork,row+18)|0x4000));
        if(arm==5)put16(at(fork,hp_mirror+2*byte(fork,effective+0x3E4)),u16(half(fork,effective+0x1C4)/2));
        if(arm==6)put16(at(fork,row),0);
        if(arm==7)put_float(at(fork,effective+0xB4),2);
        if(arm==8)*at(fork,word(fork,settings_global)+byte(fork,effective+0x88))=16;
        CallObservation match{0x80066298};
        match.sample=[](const CPUState& state){return std::bit_cast<u32>(float(state.fpr[31]));};
        mod.run_observed(cpu,fork,contact::amount_entry,match,65536);
        const bool lookup=body(actual)&&arm!=6;
        if(match.count!=2u*lookup||(lookup&&(match.caller!=0x8003CFF4||match.samples[0]!=match.samples[1]))||
           (arm==0&&cpu.gpr[3]!=expected_request)||half(fork,actual+0x1C6)!=half(at_amount,actual+0x1C6))
            fail("key-20 amount-only control crossed its lookup or HP boundary");
        std::printf("remote-damage-amount: %u %u %u %08X\n",visit,arm,cpu.gpr[3],lookup?match.samples[0]:0);
    }
    auto normal=pair;
    writer(mod,normal,pair,inlet,visit,0,actual,receive,expected_request,&retained);
    if(visit==8){
        auto low=pair;
        put16(at(low,actual+0x1C6),1);
        // No coordinator or next-frame mirror refresh in this discarded fork.
        writer(mod,low,pair,inlet,visit,1,actual,receive,expected_request,nullptr);
    }
}
} // namespace retail_remote_area_damage
