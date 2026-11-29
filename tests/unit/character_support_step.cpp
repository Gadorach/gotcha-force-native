#include <bit>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include "engine/gameplay/character_support_step.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"character support step: %s\n",why);std::abort();}
}
u32 word(){
    std::string text;
    check(bool(std::cin>>std::setw(9)>>text)&&text.size()==8,"bounded observation word");
    u32 value=0;
    const auto parsed=std::from_chars(text.data(),text.data()+text.size(),value,16);
    check(parsed.ec==std::errc{}&&parsed.ptr==text.data()+text.size(),"hexadecimal observation word");
    return value;
}
void observed(){
    for(unsigned i=0;i<8;++i){
        const auto floor=bits_to_f32(word()),prior=bits_to_f32(word()),limit=bits_to_f32(word());
        const auto departure=word();
        CharacterSupportStep step;
        check(departure<=1&&character_support_step(floor,prior,limit,&step)&&
              step.band==(departure?CharacterSupportStepBand::Drop:CharacterSupportStepBand::Within),
              "ordinary static departure predicate agrees with original leaf");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of source comparisons");
    std::puts("Support step: 6 original boundary verdicts and 2 history controls PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source-bands"){observed();return 0;}
    check(argc==1,"expected default tests or exact source comparisons");
    CharacterSupportStep step;
    using Band=CharacterSupportStepBand;
    check(character_support_step(-40,0,40,&step)&&step.band==Band::Within&&step.difference==-40,
          "equality is still within the step band");
    check(character_support_step(std::nextafter(-40.f,-100.f),0,40,&step)&&step.band==Band::Drop,
          "one representable value below the boundary is a drop");
    check(character_support_step(40,0,40,&step)&&step.band==Band::Within&&
          character_support_step(std::nextafter(40.f,100.f),0,40,&step)&&step.band==Band::Rise,
          "the upper boundary is also strict");
    check(character_support_step(10,50,40,&step)&&step.band==Band::Within&&
          character_support_step(10,51,40,&step)&&step.band==Band::Drop,
          "the caller's reference, not the current pose, chooses the band");
    const auto prior=step;
    constexpr auto large=std::numeric_limits<f32>::max();
    check(!character_support_step(10,0,-1,&step)&&
          !character_support_step(large,-large,40,&step)&&
          !character_support_step(10,std::numeric_limits<f32>::quiet_NaN(),40,&step)&&
          step.band==prior.band&&step.difference==prior.difference,
          "invalid inputs can never publish a partially classified step");
}
