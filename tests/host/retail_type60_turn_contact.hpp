// Read-only cuts inside the original turn and accepted contact on key 0.
#pragma once
#include "retail_type60_flight.hpp"

namespace retail_type60_turn_contact {
using namespace retail_type60_flight;
inline constexpr u32 dot=0x8020BB58,rotate=0x8020B408,normalize=0x8020BAB8;
inline constexpr u32 subtract=0x8020BA78,add=0x8020BA54,acos_entry=0x8023CB38;
inline constexpr u32 selected=0x803B0720;
struct CosineRead{
    unsigned count=0;
    u32 operand=0;
    static void probe(const CPUState& cpu,void* ptr){
        if(cpu.lr!=0x8006C28C||cpu.gpr[30]!=carrier)return;
        auto& result=*static_cast<CosineRead*>(ptr);
        ++result.count;result.operand=std::bit_cast<u32>(float(cpu.fpr[1]));
    }
};

inline void turn(const Module& mod,const Memory& before,const CPUState& seed,unsigned arm,unsigned visit){
    auto input=observe_call(mod,before,seed,carrier+0x38,dot,0x8006C258);
    const auto target_delta=input.seed.gpr[4];
    auto rotation=observe_call(mod,before,seed,target_delta+12,rotate,0x8006C2FC);
    auto rotated=observe_call(mod,before,seed,carrier+0x38,normalize,0x8006C464);
    auto fork=before;auto cpu=seed;
    CosineRead readout;
    CallObservation input_cosine{acos_entry};input_cosine.visit=CosineRead::probe;input_cosine.context=&readout;
    if(rotation.seed.gpr[4]!=target_delta||rotated.seed.gpr[4]!=carrier+0x38)
        fail("live carrier turn escaped its stack axis or outgoing direction");
    if(mod.run_to_or_return(cpu,fork,retail_scene_entry::dispatch,{0x80264290},&input_cosine,1u<<20)||readout.count!=1)
        fail("the original carrier did not supply one clamped cosine");
    std::printf("type60-turn: %u %u %08X %08X",arm,visit,readout.operand,std::bit_cast<u32>(float(rotation.seed.fpr[1])));
    vec(input.ram,carrier+0x38);vec(input.ram,target_delta);vec(rotation.ram,target_delta);vec(rotated.ram,carrier+0x38);
    std::putchar('\n');
}

inline void contact_root(const Module& mod,Memory& before,Memory& joined,const CPUState& seed,unsigned arm,unsigned visit){
    const auto attack=word(before,attack_list);
    if(word(before,attack+0x20)!=carrier)fail("live carrier contact needs its own posted attack shape");
    auto point=observe_call(mod,before,seed,selected,subtract,0x8002DE5C);
    auto root=observe_call(mod,before,seed,carrier+0x20,add,0x8002DE94);
    auto centre=observe_call(mod,before,seed,attack+0x64,add,0x8002DEB4);
    auto hp=observe_call(mod,before,seed,victim,retail_stationary_contact::hp_write,0x8002F1DC);
    const auto slot=receiver_slot(root.ram,root.seed.gpr[31]);
    if(!slot||point.seed.gpr[4]!=attack+0x98||root.seed.gpr[5]!=carrier+0x20||centre.seed.gpr[5]!=attack+0x64||
       point.seed.gpr[5]!=root.seed.gpr[4]||root.seed.gpr[4]!=centre.seed.gpr[4]||hp.seed.gpr[4])
        fail("live carrier root rewrite escaped the accepted shape pair and correction temporary");
    for(unsigned i=0;i<3;++i){
        const auto root_word=carrier+0x20+4*i,centre_word=attack+0x64+4*i;
        if(word(root.ram,root_word)!=word(point.ram,root_word)||word(hp.ram,root_word)!=word(centre.ram,root_word)||
           word(centre.ram,centre_word)!=word(point.ram,centre_word))
            fail("live carrier correction did not precede the zero-HP writer as sampled");
    }
    std::printf("type60-contact-root: %u %u %u %u",arm,visit,word(point.ram,attack+0x58),slot);
    for(const auto base:{selected,attack+0x98,carrier+0x20,attack+0x64})vec(point.ram,base);
    vec(root.ram,root.seed.gpr[4]);vec(root.ram,attack+0x98);vec(centre.ram,carrier+0x20);
    vec(hp.ram,attack+0x64);vec(joined,carrier+0x20);
    std::putchar('\n');
}
} // namespace retail_type60_turn_contact
