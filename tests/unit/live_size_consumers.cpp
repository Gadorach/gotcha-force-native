#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/core/types.hpp"

namespace {
using namespace gf;
void check(bool pass,const char* why){
    if(!pass){std::fprintf(stderr,"live size consumers: %s\n",why);std::abort();}
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 value=0;
    const auto r=std::from_chars(token.data(),token.data()+token.size(),value,16);
    check(r.ec==std::errc{}&&r.ptr==token.data()+token.size(),"invalid source word");
    return value;
}
void observed(){
    for(unsigned i=0;i<189;++i){
        const auto refresh=bits_to_f32(word()),published=bits_to_f32(word());
        const auto limit=word(),radius=word();
        check(refresh>=1&&refresh<=1.4f&&published>=1&&published<=1.4f,"normal size sample domain");
        check(f32_to_bits(f32(40.f*refresh))==limit,"the step dimension uses its earlier refresh scale");
        check(f32_to_bits(f32(22.f*published))==radius,"sphere core uses the current collider scale");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of source size samples");
    std::puts("Live size consumers: 189 step limits and 189 sphere core radii PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--live-size"){observed();return 0;}
    check(argc==1,"expected no arguments or a source comparison");
    const f32 entering=1,updated=bits_to_f32(0x3F866666);
    check(f32_to_bits(f32(40.f*entering))==0x42200000&&f32_to_bits(f32(22.f*updated))==0x41B8CCCC,
          "a refreshed step and a current core need not use the same size on one visit");
}
