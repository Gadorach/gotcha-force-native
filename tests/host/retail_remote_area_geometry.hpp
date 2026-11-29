// Forward observations from the loaded Remote Bomber cascade; no pose edits.
#pragma once
#include "retail_world_moving_receiver.hpp"
#include "retail_remote_area_receivers.hpp"
#include "retail_remote_broad_history.hpp"
#include "retail_remote_launch_basis.hpp"
#include "retail_remote_idle_pose.hpp"
#include "retail_remote_terminal_pose.hpp"

namespace retail_remote_area_geometry {
using namespace retail_world_moving_receiver;

inline void launch(const Module& mod,Memory fork,CPUState cpu,u32 owner,u32 cell,unsigned visit,
                   bool inspect_basis=false,bool inspect_idle=false,bool inspect_spring=false,bool inspect_legs=false){
    constexpr u32 init=0x800E075C,before_random=0x800055FC;
    const unsigned point_slot=visit==1?4:8;
    const auto prior=inspect_basis?retail_remote_launch_basis::previous(fork,owner,point_slot):
                                  retail_remote_launch_basis::Prior{};
    retail_remote_idle_pose::PaidPose paid{owner,{},{}};
    CallObservation publication{retail_remote_idle_pose::publisher};
    publication.visit=retail_remote_idle_pose::PaidPose::capture;publication.context=&paid;
    if(mod.run_to_or_return(cpu,fork,schedule::dispatch,{init,0x80264290},inspect_idle?&publication:nullptr,1u<<20)!=init||
       cpu.gpr[3]!=cell||word(fork,cell+0x90)!=owner||cpu.gqr[5]!=0x00070007)
        fail("loaded geometry lost the original paid placement initializer");
    if(inspect_basis)retail_remote_launch_basis::observe(mod,fork,cpu,prior,owner,cell,visit,point_slot);
    if(inspect_idle)retail_remote_idle_pose::paid(mod,paid,fork,cpu,cell,visit,point_slot,schedule::scene,inspect_spring,inspect_legs);
    if(mod.run_to_or_return(cpu,fork,init,{before_random},nullptr,65536)!=before_random||
       cpu.lr!=0x800E096C||cpu.gpr[28]!=cell||cpu.gpr[31]!=owner)
        fail("loaded geometry did not reach the bounded point/direction cut");
    const unsigned pose=*at(fork,cell+0x13),bone=*at(fork,cell+0x89);
    if((visit!=1&&visit!=6)||pose!=(visit==1?12u:11u)||bone!=(visit==1?4u:8u)||
       half(fork,owner+0x774)!=(visit==1?7u:6u)||half(fork,cell+0x152)!=600)
        fail("loaded geometry lost the two paid Remote pose routes");
    std::printf("remote-geometry-launch: %u %u %u %u",visit,pose,bone,half(fork,owner+0x774));
    print(point(fork,cell+0x64));print(point(fork,cell+0x20));print(point(fork,cell+0x38));
    std::printf(" %08X",word(fork,cell+0x44));
    for(unsigned i=0;i<12;++i)std::printf(" %08X",word(fork,owner+0x8D4+0x30*bone+4*i));
    for(unsigned i=0;i<3;++i)std::printf(" %08X",word(fork,owner+0x8D4+0x30+16*i));
    std::putchar('\n');
}

inline void parent(Memory& ram,u32 cell,unsigned visit,unsigned token){
    if(!*at(ram,cell)||*at(ram,cell+0x18)!=1||*at(ram,cell+0x19)||half(ram,cell+0x26C)!=token)
        fail("loaded geometry parent is not the exact live paid carrier");
    std::printf("remote-geometry-parent: %u %u %u",visit,token,half(ram,cell+0x152));
    print(point(ram,cell+0x20));std::printf(" %08X\n",word(ram,cell+0x44));
}

inline void probe(const Module& mod,Memory& pair,const CPUState& inlet,unsigned visit,u32 area,u32 sibling_shape=0,
                   bool inspect_receivers=false,bool inspect_terminal_pose=false,bool inspect_broad=false){
    const auto token=visit==19?4u:3u;
    const auto source=word(pair,area+0x20);
    if(inlet.lr!=0x8002C4D0||half(pair,contact::receiver_count)!=20u+bool(sibling_shape)||
       half(pair,source+0x26C)!=token||word(pair,area+0x58)||
       point(pair,source+0x20)!=point(pair,area+0x64))
        fail("loaded geometry left the published source pair inlet");
    unsigned found=0,sibling=0;
    const auto attacks_count=half(pair,attack_count);
    if(!attacks_count||attacks_count>2)fail("loaded geometry attack list extent");
    for(unsigned i=0;i<attacks_count;++i)found+=word(pair,attacks+4*i)==area;
    if(found!=1)fail("loaded geometry area not published exactly once");
    std::printf("remote-geometry-area: %u %u",visit,token);
    print(point(pair,area+0x64));
    std::printf(" %08X %08X\n",word(pair,area+0x88),word(pair,area+0x7C));
    unsigned body_ordinal=0;
    std::array<u32,20> body_cells{};
    for(unsigned j=0;j<half(pair,contact::receiver_count);++j){
        const auto receive=word(pair,contact::receiver_registry+4*j);
        if(sibling_shape&&receive==sibling_shape){++sibling;continue;}
        const unsigned seat=body_ordinal<9?0:body_ordinal<18?1:2;
        const auto owner=actor0+0x1E00*seat;
        slot(receive);
        if(body_ordinal>=body_cells.size()||word(pair,receive+0x20)!=owner||word(pair,receive+0x24)!=owner||
           std::find(body_cells.begin(),body_cells.begin()+body_ordinal,receive)!=body_cells.begin()+body_ordinal)
            fail("loaded geometry receiver left its exact body");
        body_cells[body_ordinal]=receive;
        const auto bank=word(pair,owner+0x3FC),descriptor=word(pair,receive+0x28);
        if(descriptor<bank+32||descriptor>=bank+32+33*80||(descriptor-bank-32)%80)
            fail("loaded geometry descriptor outside the body's bank");
        const auto index=(descriptor-bank-32)/80;
        const unsigned kind=*at(pair,descriptor),selector=*at(pair,descriptor+1);
        const auto mask=half(pair,descriptor+2),matrix=word(pair,receive+0x60);
        if((kind!=0&&kind!=2)||word(pair,receive+0x58)!=kind||!(mask&2)||
           (selector>=32&&selector!=0x80)||matrix!=owner+(selector==0x80?0x1AA4:0x8D4+0x30*selector))
            fail("loaded geometry receiver lost its descriptor or matrix route");
        std::printf("remote-geometry-body: %u %u %u %u %u %u %04X %08X",visit,body_ordinal++,seat,index,kind,selector,mask,
                    word(pair,owner+0xC0));
        print(point(pair,owner+0x1CC));
        for(unsigned i=0;i<12;++i)std::printf(" %08X",word(pair,matrix+4*i));
        print(point(pair,receive+0x64));print(point(pair,receive+0x70));
        std::printf(" %08X %08X",word(pair,receive+0x88),word(pair,receive+0x7C));
        if(kind==2)for(u32 offset:{0x8Cu,0x98u,0xD4u,0xE0u})print(point(pair,receive+offset));
        std::putchar('\n');
    }
    if(body_ordinal!=20||sibling!=unsigned(bool(sibling_shape)))fail("loaded geometry receiver coverage changed");
    auto fork=pair;auto cpu=inlet;
    CallObservation amounts{contact::amount_entry};
    amounts.sample=[](const CPUState& state){return state.gpr[21];}; // reaction receiver side
    mod.run_observed(cpu,fork,world_pairs,amounts,65536);
    if(amounts.count!=unsigned(visit!=19))fail("loaded geometry amount call count changed");
    if(amounts.count){
        const unsigned seat=visit==2?1:visit==3?2:0;
        const auto accepted=std::find(body_cells.begin(),body_cells.end(),amounts.samples[0]);
        if(accepted==body_cells.end()||amounts.caller!=0x8002F108||amounts.arguments[0]!=0x802C49E8||
           amounts.arguments[1]!=source||amounts.arguments[2]!=actor0+seat*0x1E00||
           word(pair,*accepted+0x20)!=amounts.arguments[2])
            fail("loaded geometry amount did not retain the exact receiving descriptor");
        std::printf("remote-geometry-writer: %u %u %u\n",visit,seat,unsigned(accepted-body_cells.begin()));
    }
    if(inspect_receivers)retail_remote_area_receivers::observe(mod,pair,inlet,visit,area,body_cells);
    if(inspect_broad)retail_remote_broad_history::observe(mod,pair,inlet,visit,area,body_cells);
    if(inspect_terminal_pose){
        retail_remote_terminal_pose::stamp(pair,visit);
        retail_remote_terminal_pose::tau_root(mod,pair,inlet,visit,body_cells);
    }
}
} // namespace retail_remote_area_geometry
