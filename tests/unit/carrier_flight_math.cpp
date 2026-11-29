#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/character_carrier_flight.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"carrier flight: %s\n",why);std::abort();}
}
f32 scalar(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 bits=0;
    const auto r=std::from_chars(token.data(),token.data()+token.size(),bits,16);
    check(r.ec==std::errc{}&&r.ptr==token.data()+token.size(),"hexadecimal source word");
    const auto value=bits_to_f32(bits);
    check(std::isfinite(value)&&std::abs(value)<=20000,"qualified numeric source inlet");
    return value;
}
template<std::size_t N> std::array<f32,N> values(){
    std::array<f32,N> data;
    for(auto& value:data)value=scalar();
    return data;
}
bool same(const CarrierVec& a,const CarrierVec& b){
    for(unsigned i=0;i<a.size();++i)if(f32_to_bits(a[i])!=f32_to_bits(b[i]))return false;
    return true;
}
bool unit(const CarrierVec& a){return std::abs(std::hypot(a[0],a[1],a[2])-1.f)<.0001f;}
void source(){
    for(unsigned i=0;i<4;++i){
        const auto matrix=values<12>();
        const auto local=values<3>(),root=values<3>();
        const auto speed=scalar();
        const auto direction=values<3>(),velocity=values<3>();
        check(local==CarrierVec{-10,0,90}&&same(character_carrier_socket_point(matrix,local),root),
              "joint-space point is transformed before aiming");
        check(speed==15&&unit(direction)&&same(character_carrier_velocity(direction,speed),velocity),
              "launch scales the observed unit aim, before the first speed increase");
    }
    for(unsigned i=0;i<31;++i){
        const auto previous=scalar(),speed=scalar();
        const auto in=values<3>(),ramped=values<3>(),renormalized=values<3>(),pre_turn=values<3>();
        const auto start=values<3>(),turned=values<3>(),end=values<3>();
        const auto cap=character_carrier_ramp(previous,45,5);
        check(cap&&*cap==speed&&unit(in)&&same(character_carrier_velocity(in,*cap),ramped),
              "each powered step ramps and scales the observed direction before steering");
        check(unit(renormalized)&&same(character_carrier_velocity(renormalized,speed),pre_turn),
              "the movement helper separately normalizes and rescales even without a turn");
        check(same(character_carrier_endpoint(start,turned),end),
              "root uses the selected displacement before the world tail");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact source case count");
    std::puts("Carrier flight: four launch transforms and 31 early flight steps PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){source();return 0;}
    check(argc==1,"expected no arguments or the source comparison");
    check(character_carrier_ramp(15,45,5)==20&&character_carrier_ramp(43,45,5)==45&&
          character_carrier_ramp(45,45,5)==45&&!character_carrier_ramp(-1,45,5),
          "bounded cap, no second launch normalization or aim ownership");
}
