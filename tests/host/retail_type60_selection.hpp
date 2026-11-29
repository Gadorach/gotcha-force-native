// The original nearest-pair route, with live scratch inputs but no new pair.
#pragma once
#include "retail_type60_turn_contact.hpp"

namespace retail_type60_selection {
using namespace retail_type60_flight;
inline constexpr u32 pair_pass=0x8002DB58,relate=0x8002FD7C,broad=0x80039F6C;
inline constexpr u32 narrow=0x80030490,distance=0x8020BC88,add=0x8020BA54;
inline constexpr u32 sphere_capsule=0x80030A3C,capsule_capsule=0x80031E50;
inline constexpr u32 a_scratch=0x803B04D0,b_scratch=0x803B0368,point=0x803B0720;
inline constexpr unsigned slots=18,shape_bytes=360;
using Words=std::array<u32,3>;

inline u32 raw(const CPUState& cpu,u32 address){
    if(address<GC_RAM_BASE||address-GC_RAM_BASE>cpu.ram_size-4)fail("type-60 pair read outside guest RAM");
    return be32(cpu.ram+address-GC_RAM_BASE);
}
inline Words triple(const CPUState& cpu,u32 address){return {raw(cpu,address),raw(cpu,address+4),raw(cpu,address+8)};}
inline void print(const Words& xs){for(auto x:xs)std::printf(" %08X",x);}

struct Slot{
    u32 address=0,owner=0;
    unsigned descriptor=0,kind=0;
    bool relation=false,broad=false,broad_pass=false,narrow=false,scored=false;
    u32 category=0;
    std::array<u8,2*shape_bytes> operands{};
    Words from{},to{},point_at_rank{};
};
struct Reads{
    u32 attack=0,entry=0;
    std::array<Slot,slots> pool{};
    std::array<unsigned,slots> score_order{};
    unsigned scores=0,selected=0;
    unsigned slot(u32 pointer)const{
        for(unsigned i=0;i<slots;++i)if(pool[i].address==pointer)return i;
        fail("type-60 pair escaped the normal receiver registry");
    }
    static void observe(const CPUState& cpu,void* info){
        auto& r=*static_cast<Reads*>(info);
        if(cpu.gpr[27]!=r.attack)return;
        if(r.entry==broad&&cpu.lr==0x8002DCF0){
            auto& row=r.pool[r.slot(cpu.gpr[26])];
            if(row.broad||!row.relation||cpu.gpr[3]!=r.attack+0x58||cpu.gpr[4]!=row.address+0x58)
                fail("type-60 broad inlet disagrees with the published shape or isolated relation");
            row.broad=true;
        }else if((r.entry==sphere_capsule&&cpu.lr==0x800304E4)||(r.entry==capsule_capsule&&cpu.lr==0x800304F0)){
            auto& row=r.pool[r.slot(cpu.gpr[26])];
            const bool swapped=r.entry==sphere_capsule;
            if(row.narrow||!row.broad||cpu.gpr[3]!=(swapped?b_scratch:a_scratch)||cpu.gpr[4]!=(swapped?a_scratch:b_scratch)||
               raw(cpu,a_scratch)!=2||raw(cpu,b_scratch)!=row.kind||row.kind!=(swapped?0u:2u))
                fail("type-60 narrow dispatch inlet");
            row.narrow=true;row.category=(2u<<3)|row.kind;
            std::memcpy(row.operands.data(),cpu.ram+a_scratch-GC_RAM_BASE,shape_bytes);
            std::memcpy(row.operands.data()+shape_bytes,cpu.ram+b_scratch-GC_RAM_BASE,shape_bytes);
        }else if(r.entry==distance&&cpu.lr==0x8002DDBC){
            const auto i=r.slot(cpu.gpr[26]);
            auto& row=r.pool[i];
            if(row.scored||!row.narrow||r.scores==slots||cpu.gpr[3]!=b_scratch+12||cpu.gpr[4]!=a_scratch+52)
                fail("type-60 rank did not use the actual receiver centre and sweep start");
            row.scored=true;row.from=triple(cpu,cpu.gpr[3]);row.to=triple(cpu,cpu.gpr[4]);
            row.point_at_rank=triple(cpu,point);
            r.score_order[r.scores++]=i;
        }else if(r.entry==add&&cpu.lr==0x8002DE94){
            if(r.selected||cpu.gpr[3]!=carrier+0x20||cpu.gpr[5]!=carrier+0x20)
                fail("type-60 selected more than one ordinary root shift");
            r.selected=r.slot(cpu.gpr[31])+1;
        }
    }
};

// Inspect the first subtraction after each geometric construction. The
// capsule solver supplies both closest points; the sphere fallback supplies
// its projected axis point. A sphere crossing bypasses the fallback.
struct NarrowCut {
    unsigned route=0;
    bool nonparallel=false;
    Words first{},second{};
    static void observe(const CPUState& cpu,void* context){
        auto& cut=*static_cast<NarrowCut*>(context);
        if(cpu.lr==0x80038C80){
            if(cut.nonparallel)fail("duplicate nonparallel capsule path");
            cut.nonparallel=true;
        }else if(cpu.lr==0x80030A94){
            if(cut.route)fail("duplicate sphere fallback inlet");
            cut.route=1;
        }else if(cpu.lr==0x80030B74){
            if(cut.route!=1)fail("unexpected sphere closest point");
            cut.route=2;
            cut.first=triple(cpu,cpu.gpr[4]);
        }else if(cpu.lr==0x80031E9C){
            if(cut.route)fail("duplicate capsule closest points");
            cut.route=3;
            cut.first=triple(cpu,cpu.gpr[3]);cut.second=triple(cpu,cpu.gpr[4]);
        }
    }
};

inline void probe(const Module& mod,const Memory& before,const CPUState& seed,unsigned arm,unsigned visit,bool taken,
                  bool geometry=false){
    auto pair=before;auto inlet=seed;
    if(mod.run_to_or_return(inlet,pair,retail_scene_entry::dispatch,{pair_pass,0x80264290},nullptr,1u<<20)!=pair_pass||
       inlet.lr!=0x8002C4D0||half(pair,contact::receiver_count)!=slots||half(pair,attack_count)!=1)
        fail("type-60 selection did not reach the original ordinary pair lane");
    Reads trace;
    trace.attack=word(pair,attack_list);
    if(word(pair,trace.attack+0x20)!=carrier||word(pair,trace.attack+0x58)!=2)
        fail("type-60 selection needs its original swept attack");
    for(unsigned i=0;i<slots;++i){
        auto& r=trace.pool[i];
        r.address=word(pair,contact::receiver_registry+4*i);
        r.owner=word(pair,r.address+0x20);
        if(r.owner!=caster&&r.owner!=victim)fail("type-60 selection found a foreign receiver");
        const auto base=word(pair,r.owner+0x3FC)+32,descriptor=word(pair,r.address+0x28);
        if(descriptor<base||descriptor>=base+16*80||(descriptor-base)%80||trace.slot(r.address)!=i)
            fail("type-60 selection has a duplicate or foreign descriptor");
        r.descriptor=(descriptor-base)/80;r.kind=word(pair,r.address+0x58);
    }
    auto relation_copy=pair;
    for(auto& row:trace.pool){
        auto cpu=inlet;
        cpu.gpr[3]=trace.attack;cpu.gpr[4]=row.address;cpu.gpr[5]=2;
        mod.run(cpu,relation_copy,relate,4096);
        row.relation=cpu.gpr[3]!=0;
    }
    for(const auto entry:{broad,sphere_capsule,capsule_capsule,distance,add}){
        trace.entry=entry;
        auto fork=pair;auto cpu=inlet;
        CallObservation marker{entry};marker.visit=Reads::observe;marker.context=&trace;
        mod.run_observed(cpu,fork,pair_pass,marker,65536);
        if(half(fork,victim+0x1C6)!=180||half(fork,victim+0x20C)!=unsigned(taken)||
           word(fork,victim+0x41C)||word(fork,caster+0x418))
            fail("the sampled pair replay changed HP/credit or accepted a different token");
    }
    u32 relation_mask=0,broad_mask=0,broad_positive=0,narrow_mask=0,positive=0,rank_mask=0;
    unsigned count=0;
    auto scratch=pair;
    for(unsigned i=0;i<slots;++i){
        auto& r=trace.pool[i];
        if(r.broad){
            auto cpu=inlet;
            cpu.gpr[3]=trace.attack+0x58;cpu.gpr[4]=r.address+0x58;
            mod.run(cpu,scratch,broad,4096);
            r.broad_pass=cpu.gpr[3]!=0;
        }
        if(r.broad_pass!=r.narrow)fail("an original broad hit escaped the qualified sphere/capsule callbacks");
        relation_mask|=u32(r.relation)<<i;broad_mask|=u32(r.broad)<<i;narrow_mask|=u32(r.narrow)<<i;
        broad_positive|=u32(r.broad_pass)<<i;
        rank_mask|=u32(r.scored)<<i;count+=unsigned(r.narrow);
    }
    std::printf("type60-select: %u %u %u %08X %08X %08X %08X %08X %u %u\n",
                arm,visit,unsigned(taken),relation_mask,broad_mask,broad_positive,narrow_mask,rank_mask,trace.selected,count);
    for(unsigned i=0;i<slots;++i){
        const auto& r=trace.pool[i];
        if(!r.narrow)continue;
        std::memcpy(contact::at(scratch,a_scratch),r.operands.data(),shape_bytes);
        std::memcpy(contact::at(scratch,b_scratch),r.operands.data()+shape_bytes,shape_bytes);
        auto cpu=inlet;
        cpu.gpr[3]=a_scratch;cpu.gpr[4]=b_scratch;cpu.gpr[5]=r.category;
        NarrowCut cut;
        if(geometry){
            CallObservation marker{0x8020BA78};marker.visit=NarrowCut::observe;marker.context=&cut;
            mod.run_observed(cpu,scratch,narrow,marker,4096);
        }else mod.run(cpu,scratch,narrow,4096);
        const bool hit=cpu.gpr[3]!=0;
        positive|=u32(hit)<<i;
        if(hit!=r.scored)fail("type-60 discarded narrow replay did not agree with the live rank calls");
        if(hit)for(unsigned k=0;k<3;++k)if(word(scratch,point+4*k)!=r.point_at_rank[k])
            fail("type-60 discarded narrow replay did not produce the actual ranked point");
        std::printf("type60-candidate: %u %u %u %u %u %u %u",arm,visit,i,unsigned(r.owner==victim),r.descriptor,r.kind,unsigned(hit));
        if(hit)vec(scratch,point);
        else std::printf(" 00000000 00000000 00000000");
        const auto dump=[&](unsigned bank,unsigned offset,unsigned words){
            for(unsigned k=0;k<words;++k)std::printf(" %08X",be32(r.operands.data()+bank+offset+4*k));
        };
        dump(0,0x30,1);dump(0,0x34,3);dump(0,0x40,3);
        dump(shape_bytes,0x30,1);dump(shape_bytes,0x0C,3);
        if(r.kind==2){
            dump(shape_bytes,0x34,3);dump(shape_bytes,0x40,3);
        }else std::printf(" 00000000 00000000 00000000 00000000 00000000 00000000");
        std::putchar('\n');
        if(geometry){
            std::printf("type60-geometry: %u %u %u %u %u",arm,visit,i,cut.route,unsigned(cut.nonparallel));
            print(cut.first);print(cut.second);
            dump(0,0x4C,12);
            if(r.kind==2)dump(shape_bytes,0x4C,12);
            else for(unsigned j=0;j<12;++j)std::printf(" 00000000");
            std::putchar('\n');
        }
    }
    if(positive!=rank_mask||bool(trace.selected)!=taken||(trace.selected&&!(positive&(1u<<(trace.selected-1)))))
        fail("type-60 nearest path lost the actually selected pair");
    constexpr u32 slot0=stack+0x400,slot1=slot0+12;
    for(unsigned n=0;n<trace.scores;++n){
        const auto i=trace.score_order[n];const auto& r=trace.pool[i];
        for(unsigned k=0;k<3;++k){
            put32(contact::at(scratch,slot0+4*k),r.from[k]);
            put32(contact::at(scratch,slot1+4*k),r.to[k]);
        }
        auto cpu=inlet;cpu.gpr[3]=slot0;cpu.gpr[4]=slot1;
        mod.run(cpu,scratch,distance,1024);
        std::printf("type60-rank: %u %u %u %08X",arm,visit,i,std::bit_cast<u32>(float(cpu.fpr[1])));
        print(r.from);print(r.to);
        std::putchar('\n');
    }
}
} // namespace retail_type60_selection
