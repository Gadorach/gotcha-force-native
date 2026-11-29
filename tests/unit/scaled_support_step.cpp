#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/character_support_step.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* reason){
    if(!ok){std::fprintf(stderr,"scaled support step: %s\n",reason);std::abort();}
}
u32 word(){
    std::string value;
    check(bool(std::cin>>std::setw(9)>>value)&&value.size()==8,"bounded source word");
    u32 out=0;
    const auto result=std::from_chars(value.data(),value.data()+value.size(),out,16);
    check(result.ec==std::errc{}&&result.ptr==value.data()+value.size(),"hexadecimal source word");
    return out;
}
bool drop(f32 coefficient,f32 refreshed_scale){
    const auto limit=character_scaled_support_limit(coefficient,refreshed_scale);
    CharacterSupportStep step;
    check(limit&&character_support_step(10,110,*limit,&step),"support comparison accepts the numeric inlet");
    return step.band==CharacterSupportStepBand::Drop;
}
void compare(){
    unsigned decisions=0;
    for(unsigned i=0;i<112;++i){
        const auto coefficient=bits_to_f32(word()),refresh=bits_to_f32(word());
        const auto observed=word(),has_verdict=word(),fell=word();
        check((coefficient==80||coefficient==140)&&std::isfinite(refresh)&&refresh>=.7f&&refresh<=1.4f,
              "qualified coefficient and actual refresh-scale domain");
        const auto sampled=character_scaled_support_limit(coefficient,refresh);
        check(sampled&&f32_to_bits(*sampled)==observed,"binary32 dimension write matches the source sample");
        check(has_verdict<=1&&fell<=has_verdict,"declared coordinate verdict");
        if(has_verdict){++decisions;check(drop(coefficient,refresh)==bool(fell),"observed crossing drop decision");}
    }
    std::cin>>std::ws;
    check(decisions==8&&std::cin.eof()&&!std::cin.bad(),"exact matrix extent");
    std::puts("Scaled support: 112 dimension words and 8 crossing decisions PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source-scales"){compare();return 0;}
    check(argc==1,"expected no arguments or a source comparison");
    check(drop(80,1)&&!drop(80,1.4f)&&!drop(140,1)&&drop(140,.7f),
          "settled size changes can reverse a 100-unit drop decision in either direction");
    check(drop(80,std::nextafter(1.25f,0.f))&&!drop(80,1.25f),
          "the binary32 equality boundary remains a snap");
}
