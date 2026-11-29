#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/character_recipient_effect.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"recipient effect: %s\n",why);std::abort();}
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 bits{};
    const auto result=std::from_chars(token.data(),token.data()+token.size(),bits,16);
    check(result.ec==std::errc{}&&result.ptr==token.data()+token.size(),"hexadecimal source word");
    return bits;
}
f32 scalar(){
    const auto x=bits_to_f32(word());
    check(std::isfinite(x)&&std::abs(x)<=20'000,"bounded position or scale");
    return x;
}
constexpr RecipientEffectTiming timing{15,{15,15,15}};
void source(){
    for(const unsigned hit:{36,41}){
        const auto applied=scalar(),factor=scalar();
        check(f32_to_bits(f32(f64(applied)*factor))==word(),"first effect scale samples the applied recipient scale");
        CarrierJointMatrix matrix;
        for(auto& x:matrix)x=scalar();
        const CarrierVec local{scalar(),scalar(),scalar()};
        const auto transformed=character_carrier_socket_point(matrix,local);
        for(auto x:transformed)check(f32_to_bits(x)==word(),"word-exact struck joint anchor");
        for(unsigned visit=hit;visit<=74;++visit){
            const auto phase=word(),draw=word(),playing=word(),delay=word(),bound=word();
            std::array<u32,3> ages{};
            for(auto& age:ages)age=word();
            const auto sample=character_recipient_effect_sample(timing,u16(visit-hit));
            check(sample&&unsigned(sample->phase)==phase&&unsigned(sample->draw_enabled)==draw&&
                  sample->playing==playing&&sample->delay==delay&&sample->bound==bound,
                  "effect birth, waves and retirement phase");
            for(unsigned i=0;i<ages.size();++i)check(sample->age[i]==ages[i],"effect part age and terminal retention");
        }
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact source extent");
    std::puts("Recipient effect: two live anchors and 73 effect states PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){source();return 0;}
    check(argc==1,"expected no arguments or source comparison");
    const auto init=character_recipient_effect_sample(timing,1),wave=character_recipient_effect_sample(timing,16);
    check(init&&init->playing==1&&init->age[0]==0&&wave&&wave->bound==7&&wave->playing==6&&wave->age[1]==1,
          "first part binds at zero age, delayed parts tick on arrival");
    const auto off=character_recipient_effect_sample(timing,31),retired=character_recipient_effect_sample(timing,32);
    check(off&&off->phase==RecipientEffectPhase::Hidden&&!off->draw_enabled&&off->bound==7&&
          retired&&retired->phase==RecipientEffectPhase::Returned&&!retired->bound,"presentation closes before descriptor return");
    check(!character_recipient_effect_sample({15,{14,15,15}},0),"unsupported gap refuses");
}
