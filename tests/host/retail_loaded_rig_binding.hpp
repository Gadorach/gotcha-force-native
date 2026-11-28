// Exact normal record-zero identity across a loaded wrapper and its live JObjs.
#pragma once
#include "retail_contact_effect_archive.hpp"
#include "retail_stationary_contact.hpp"

namespace retail_loaded_rig_binding {
using namespace retail_fixture;
namespace archive=retail_contact_effect_archive;
namespace contact=retail_stationary_contact;
inline constexpr unsigned bones=20;
struct Link {u32 joint=0,offset=0;unsigned preorder=0;};
struct Rig {u32 outer=0,root_offset=0;std::array<Link,bones> slots{};};

inline Rig observe(const Module& mod,std::vector<u8>& ram,CPUState cpu,u32 owner,unsigned seat){
    if(seat>=3)fail("loaded rig physical seat extent");
    constexpr u32 basis=0x81060000;
    const u32 ctx=0x803BB4C0+3120*seat,expected_wrapper=basis+0x270000+0x58000*seat-0x4400;
    const auto at=[&](u32 a){return contact::at(ram,a);};
    const auto word=[&](u32 a){return be32(at(a));};
    const auto byte=[&](u32 a){return unsigned(*at(a));};
    const auto runtime=[](u32 a){return a>=archive::payload&&a<=archive::arena+0x100000-0x84&&!(a&3);};
    cpu.gpr[3]=owner;
    mod.run(cpu,ram,0x80006F98);
    if(cpu.gpr[3]!=ctx||word(owner+0x1DB4)!=ctx+0x608||byte(owner+0x1D90)!=bones)
        fail("loaded rig needs the exact normal 20-joint owner");
    const auto header=word(ctx+0x600),wrapper=word(ctx+0x604),outer=word(ctx+0x708);
    if(header!=0x81064000+32*seat||wrapper!=expected_wrapper||word(header+20)!=wrapper+256||
       outer<0x81066000||outer>=0x81066000+44*96||word(outer+20))
        fail("loaded rig crossed the normal record-zero archive owner");
    const auto prefix=word(wrapper),links=word(wrapper+4),order=word(wrapper+8);
    if(prefix!=256||links<12||links>prefix-bones*4||order<12||order>prefix-bones)
        fail("loaded rig wrapper bone table extent");
    const auto block=wrapper+prefix+32,extent=word(wrapper+prefix+4),symbol=word(header+16);
    const auto source=[&](u32 a){return a>=block&&a-block<=extent&&extent-(a-block)>=4&&!(a&3);};
    if(extent<64||extent>(256u<<10)||!source(symbol))fail("loaded rig scene symbol extent");
    const auto records=word(symbol);
    if(!source(records)||!source(word(records)))fail("loaded rig record-zero extent");
    const auto descriptor=word(word(records)),root=word(outer+12);
    Rig rig{outer,descriptor-block,{}};
    unsigned count=0;
    const auto walk=[&](auto&& self,u32 desc,u32 joint,u32 sdk_parent,unsigned parent)->void{
        if(!desc||!joint){
            if(desc||joint)fail("paired source descriptor and live JObj topology changed");
            return;
        }
        if(count>=bones||!source(desc)||extent-(desc-block)<64||!runtime(joint)||word(joint+12)!=sdk_parent)
            fail("loaded descriptor/JObj walk extent or parent");
        const unsigned ordinal=count++,slot=byte(wrapper+order+ordinal);
        if(slot>=bones||rig.slots[slot].joint||word(ctx+0x608+4*slot)!=joint)
            fail("loaded wrapper ordinal does not select the logical JObj");
        const auto table=owner+0x1994+4*slot;
        if(std::memcmp(at(table),at(wrapper+links+4*slot),3)||byte(table+2)!=parent||byte(table+3)!=slot)
            fail("loaded body did not retain the exact logical link row");
        rig.slots[slot]={joint,desc-block,ordinal};
        self(self,word(desc+8),word(joint+16),joint,slot);
        self(self,word(desc+12),word(joint+8),sdk_parent,parent);
    };
    walk(walk,descriptor,root,0,255);
    if(count!=bones||rig.slots[0].joint!=root)fail("loaded rig did not cover the normal record-zero body");
    for(unsigned i=0;i<bones;++i){
        const auto table=owner+0x1994+4*i;
        const auto live=[&](unsigned slot){
            if(slot!=255&&slot>=bones)fail("loaded rig logical link extent");
            return slot==255?0:rig.slots[slot].joint;
        };
        if(word(rig.slots[i].joint+16)!=live(byte(table))||word(rig.slots[i].joint+8)!=live(byte(table+1)))
            fail("loaded rig logical links do not point to the live hierarchy");
    }
    return rig;
}
} // namespace retail_loaded_rig_binding
