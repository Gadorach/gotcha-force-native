// Scoped receiver identities and gates at the loaded Remote area pair inlet.
#pragma once
#include "retail_loaded_rig_binding.hpp"
#include "retail_remote_area_pair.hpp"

namespace retail_remote_area_receivers {
using namespace retail_remote_area_pair;

inline u32 eligible(const Module& mod,Memory& pair,const CPUState& inlet,u32 attack,const Registry& cells){
    u32 mask=0;
    for(unsigned i=0;i<cells.size();++i){
        auto cpu=inlet;cpu.gpr[3]=attack;cpu.gpr[4]=cells[i];cpu.gpr[5]=2;
        mod.run(cpu,pair,relation,4096);
        if(cpu.gpr[3])mask|=1u<<i;
    }
    return mask;
}

struct Attempts {
    const Registry& cells;
    u32 attack,mask=0;
    static void visit(const CPUState& cpu,void* context){
        auto& seen=*static_cast<Attempts*>(context);
        if(cpu.gpr[27]!=seen.attack)return;
        const auto it=std::find(seen.cells.begin(),seen.cells.end(),cpu.gpr[26]);
        if(it==seen.cells.end())return; // the parent sibling has a separate receipt
        if(cpu.lr!=0x800304F0||cpu.gpr[3]!=attack_scratch||cpu.gpr[4]!=receiver_scratch)
            fail("Remote receiver probe escaped the ordinary narrow kernel");
        const u32 bit=1u<<unsigned(it-seen.cells.begin());
        if(seen.mask&bit)fail("Remote receiver probe repeated a body descriptor");
        seen.mask|=bit;
    }
};
inline void root_controls(const Module& mod,const Memory& pair,const CPUState& inlet,const Registry& cells){
    constexpr u32 tau=actor1+0x1E00;
    const u32 root=cells.back();
    auto fork=pair;
    if(word(fork,root+0x60)!=tau+0x1AA4||word(fork,cells[18]+0x60)!=tau+0x8D4+3*0x30)
        fail("Tau loaded root and ordinary receiver matrix must remain distinct");
    const auto baseline=point(fork,root+0x64),ordinary=point(fork,cells[18]+0x64);
    for(unsigned arm=0;arm<2;++arm){
        fork=pair;
        const u32 matrix=tau+(arm?0x1AA4:0x8D4);
        const f32 old=std::bit_cast<f32>(word(fork,matrix+12));
        put_float(at(fork,matrix+12),old+16.f);
        for(u32 fn:{0x8008A28Cu,0x80089AECu}){
            auto cpu=inlet;mod.run(cpu,fork,fn,65536);
        }
        const auto count=half(fork,contact::receiver_count);
        if(count!=21)fail("root fork cannot replace any receiving descriptor");
        for(unsigned i=0;i<cells.size();++i){
            unsigned published=0;
            for(unsigned j=0;j<count;++j)published+=word(fork,contact::receiver_registry+4*j)==cells[i];
            if(published!=1)fail("Tau root fork left the original receiver registry");
        }
        auto expected=baseline;
        if(arm)expected[0]=std::bit_cast<u32>(std::bit_cast<f32>(expected[0])+16.f);
        const auto actual=point(fork,root+0x64);
        if(actual!=expected||word(fork,root+0x60)!=tau+0x1AA4||
           point(fork,cells[18]+0x64)!=ordinary)
            fail("Tau root-only receiver did not follow the separately tagged matrix");
        std::printf("area-receiver-root: %u",arm);print(baseline);print(actual);std::putchar('\n');
    }
}

inline void observe(const Module& mod,Memory& pair,const CPUState& inlet,unsigned visit,u32 attack,const Registry& cells){
    u32 broad_mask=0;
    for(unsigned i=0;i<cells.size();++i){
        auto cpu=inlet;cpu.gpr[3]=attack+0x58;cpu.gpr[4]=cells[i]+0x58;
        mod.run(cpu,pair,broad,4096);
        if(cpu.gpr[3])broad_mask|=1u<<i;
    }
    const auto eligible_mask=eligible(mod,pair,inlet,attack,cells);
    const auto attempts=[&](Memory& fork,u32 kernel){
        auto cpu=inlet;
        Attempts seen{cells,attack};
        CallObservation narrow{kernel};narrow.visit=Attempts::visit;narrow.context=&seen;
        mod.run_observed(cpu,fork,world_pairs,narrow,65536);
        return seen.mask;
    };
    auto fork=pair;
    const u32 spheres=attempts(fork,sphere_sphere);
    fork=pair;
    const u32 capsules=attempts(fork,sphere_capsule);
    if((spheres&capsules)||((spheres|capsules)&~(eligible_mask&broad_mask)))
        fail("Remote receiver kernel escaped the corresponding geometry and relation gates");
    std::printf("area-receiver-pair: %u %05X %05X %05X %05X\n",visit,eligible_mask,broad_mask,spheres,capsules);
    if(visit!=3)return;

    for(unsigned seat=0;seat<3;++seat){
        const auto owner=actor0+0x1E00*seat;
        const auto rig=retail_loaded_rig_binding::observe(mod,pair,inlet,owner,seat);
        const auto model=half(pair,owner+0x3E8);
        std::printf("area-receiver-rig: %04X %08X %zu\n",model,rig.root_offset,rig.slots.size());
        for(unsigned i=0;i<rig.slots.size();++i){
            const auto& slot=rig.slots[i];
            const auto table=owner+0x1994+4*i;
            std::printf("area-receiver-joint: %04X %u %u %08X %u %u %u\n",model,i,slot.preorder,slot.offset,
                        *at(pair,table),*at(pair,table+1),*at(pair,table+2));
        }
    }
    root_controls(mod,pair,inlet,cells);

    // This fork changes an actor-owned relation bit, not a descriptor,
    // radius, team, or registered shape.
    constexpr u32 tau=actor1+0x1E00;
    fork=pair;
    const u16 mask=u16(half(fork,tau+0x272));
    if(mask&2)fail("Tau relation control needs an initially unmasked body");
    put16(at(fork,tau+0x272),mask|2);
    const auto masked=eligible(mod,fork,inlet,attack,cells);
    auto cpu=inlet;
    CallObservation writes{contact::hp_write};
    mod.run_observed(cpu,fork,world_pairs,writes,65536);
    if(writes.count||half(fork,tau+0x1C6)!=60||half(fork,contact::receiver_count)!=21||
       (eligible_mask^masked)!=0xC0000||(masked&0xC0000))
        fail("Tau relation control did not suppress the same overlap without unpublishing");
    for(unsigned j=0;j<21;++j)if(word(fork,contact::receiver_registry+4*j)!=word(pair,contact::receiver_registry+4*j))
        fail("Tau relation control changed the selected shape registry");
    std::printf("area-receiver-mask-fork: 3 %04X %04X %05X 0 60\n",mask,mask|2,masked);
}
} // namespace retail_remote_area_receivers
