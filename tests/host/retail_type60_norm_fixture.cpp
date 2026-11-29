// The only inputs are captured live vectors. Run the original numeric leaves
// in private scratch; never advance a world, pose, pair pass or object clock.
#include "retail_recomp_fixture.hpp"
#include <array>
#include <cmath>

namespace {
using namespace retail_fixture;
constexpr u32 a=actor,b=a+16,out=b+16;
constexpr u32 detached=actor+0x100;
constexpr unsigned norms=91,turns=11;
using Vec=std::array<u32,3>;
u8* at(std::vector<u8>& ram,u32 address){return ram.data()+address-GC_RAM_BASE;}
Vec read(){
    std::array<u8,12> raw{};
    if(std::fread(raw.data(),1,raw.size(),stdin)!=raw.size())fail("short carrier numeric input");
    Vec words{};
    for(unsigned k=0;k<3;++k){
        words[k]=be32(raw.data()+4*k);
        const auto x=std::bit_cast<float>(words[k]);
        if(!std::isfinite(x)||std::abs(x)>20'000.f)fail("carrier numeric input bounds");
    }
    if(!(words[0]&0x7FFF'FFFF)&&!(words[1]&0x7FFF'FFFF)&&!(words[2]&0x7FFF'FFFF))fail("zero carrier numeric input");
    return words;
}
void store(std::vector<u8>& ram,u32 address,const Vec& v){
    for(unsigned k=0;k<3;++k)put32(at(ram,address+4*k),v[k]);
}
void print(std::vector<u8>& ram,u32 address){
    for(unsigned k=0;k<3;++k)std::printf(" %08X",be32(at(ram,address+4*k)));
}
u32 fp(const CPUState& cpu,unsigned index){return std::bit_cast<u32>(float(cpu.fpr[index]));}
struct TurnCuts {
    unsigned rotations=0,cosines=0;
    u32 cosine=0,angle=0;
    Vec axis{};
    static void acos(const CPUState& cpu,void* ptr){
        auto& cut=*static_cast<TurnCuts*>(ptr);
        if(cpu.lr!=0x8006C28C)fail("unexpected detached acos caller");
        ++cut.cosines;cut.cosine=fp(cpu,1);
    }
    static void rotate(const CPUState& cpu,void* ptr){
        auto& cut=*static_cast<TurnCuts*>(ptr);
        if(cpu.lr!=0x8006C2FC||cpu.gpr[4]!=cpu.gpr[1]+8)fail("unexpected detached axis inlet");
        ++cut.rotations;cut.angle=fp(cpu,1);
        for(unsigned k=0;k<3;++k)cut.axis[k]=be32(cpu.ram+cpu.gpr[4]-GC_RAM_BASE+4*k);
    }
};
void detached_turn(const Module& mod,std::vector<u8>& ram,unsigned i,const Vec& delta){
    store(ram,b,delta);
    store(ram,detached+0x20,{});
    TurnCuts cuts;
    for(unsigned mode=0;mode<2;++mode){
        store(ram,detached+0x38,{0x40400000,0,0});
        CallObservation mark{mode?0x8020B408u:0x8023CB38u};
        mark.visit=mode?TurnCuts::rotate:TurnCuts::acos;mark.context=&cuts;
        CPUState cpu{};
        cpu.gpr[3]=detached;cpu.gpr[4]=b;cpu.fpr[1]=3.;
        mod.run_observed(cpu,ram,0x8006C1C8,mark,4096);
    }
    if(cuts.cosines!=cuts.rotations||cuts.rotations>1)fail("detached turn lost its acos/rotation path");
    std::printf("carrier-turn-control: %u %u %08X %08X",i,cuts.rotations,cuts.cosine,cuts.angle);
    for(auto w:cuts.axis)std::printf(" %08X",w);
    print(ram,detached+0x38);
    store(ram,a,{0x40400000,0,0});
    CPUState len{},heading{};
    len.gpr[3]=b;
    mod.run(len,ram,0x8020BB14,256);
    heading.gpr[3]=a;heading.gpr[4]=a;
    mod.run(heading,ram,0x8020BAB8,256);
    std::printf(" %08X",fp(len,1));
    print(ram,a);
    std::putchar('\n');
}
}

int main(int argc,char** argv){
    if(argc!=3)fail("usage: retail-type60-norm-fixture qualified.dol unmodified-recomp.so < captured-vectors");
    auto ram=load_ram(argv[1]);
    const Module mod(argv[2],ram);
    for(unsigned i=0;i<norms;++i){
        store(ram,a,read());
        CPUState cpu{};
        cpu.gpr[3]=a;cpu.gpr[4]=a;
        mod.run(cpu,ram,0x8020BAB8,256);
        // These four FPRs survive the leaf's final component multiply: the
        // paired square, the rounded half-estimate, the Newton correction,
        // and their rounded product. They are not the raw estimate itself.
        std::printf("carrier-norm: %u %08X %08X %08X %08X",i,fp(cpu,4),fp(cpu,0),fp(cpu,6),fp(cpu,5));
        print(ram,a);
        std::putchar('\n');
    }
    for(unsigned i=0;i<turns;++i){
        store(ram,a,read());store(ram,b,read());
        CPUState len{},dot{},cross{};
        len.gpr[3]=b;
        mod.run(len,ram,0x8020BB14,256);
        dot.gpr[3]=a;dot.gpr[4]=b;
        mod.run(dot,ram,0x8020BB58,256);
        cross.gpr[3]=a;cross.gpr[4]=b;cross.gpr[5]=out;
        mod.run(cross,ram,0x8020BB78,256);
        std::printf("carrier-steer: %u %08X %08X %08X",i,fp(len,0),fp(len,1),fp(dot,1));
        print(ram,out);
        std::putchar('\n');
    }
    if(std::getc(stdin)!=EOF||std::ferror(stdin))fail("extra carrier numeric input");
    detached_turn(mod,ram,0,{0,0x41200000,0});
    detached_turn(mod,ram,1,{0xC1200000,0,0});
    detached_turn(mod,ram,2,{});
}
