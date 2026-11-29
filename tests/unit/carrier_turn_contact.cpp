#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/character_carrier_flight.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"carrier turn/contact: %s\n",why);std::abort();}
}
f32 scalar(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 raw{};
    const auto result=std::from_chars(token.data(),token.data()+token.size(),raw,16);
    check(result.ec==std::errc{}&&result.ptr==token.data()+token.size(),"hexadecimal source word");
    const auto f=bits_to_f32(raw);
    check(std::isfinite(f)&&std::abs(f)<=20000,"qualified source number");
    return f;
}
CarrierVec vector(){return {scalar(),scalar(),scalar()};}
bool exact(const CarrierVec& a,const CarrierVec& b){
    for(unsigned i=0;i<3;++i)if(f32_to_bits(a[i])!=f32_to_bits(b[i]))return false;
    return true;
}
void matched(){
    for(unsigned n=0;n<11;++n){
        const auto cosine=scalar(),angle=scalar();
        const auto in=vector(),delta=vector(),axis=vector(),out=vector();
        f64 dot=0;
        for(unsigned i=0;i<3;++i){
            const auto j=(i+1)%3,k=(i+2)%3;
            dot+=f64(in[i])*delta[i];
            check(std::abs(f64(in[j])*delta[k]-f64(in[k])*delta[j]-axis[i])<.0001,"source cross axis");
        }
        const auto magnitude=std::hypot(f64(delta[0]),f64(delta[1]),f64(delta[2]));
        check(magnitude>0&&std::abs(std::clamp(dot/magnitude,-1.,1.)-cosine)<.000001,"source clamped cosine input");
        const auto candidate=character_carrier_turn(in,axis,cosine,3.f);
        check(candidate&&f32_to_bits(candidate->radians)==f32_to_bits(angle),"rounded three-degree angle cap");
        for(unsigned i=0;i<3;++i)
            check(std::abs(candidate->direction[i]-out[i])<=.000002f,"portable rotation bound");
    }
    for(unsigned n=0;n<3;++n){
        const auto selected=vector(),end=vector(),root=vector(),centre=vector();
        const auto delta=vector(),new_end=vector(),new_root=vector(),new_centre=vector();
        const auto out=character_carrier_contact_shift(selected,end,root,centre);
        check(exact(out.delta,delta)&&exact(out.sweep_end,new_end)&&exact(out.root,new_root)&&exact(out.centre,new_centre),
              "word-exact selected contact correction");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact turn and contact count");
    std::puts("Carrier turn/contact: 11 bounded turns and 3 exact root shifts PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){matched();return 0;}
    check(argc==1,"expected no arguments or the source comparison");
    const auto cap=character_carrier_turn({1,0,0},{0,0,1},0,3);
    check(cap&&f32_to_bits(cap->radians)==0x3D567750&&cap->direction[1]>0,
          "a right-angle request stays within the three-degree cap");
    check(!character_carrier_turn({1,0,0},{0,0,0},1,3),"parallel-axis fallback is not admitted here");
}
