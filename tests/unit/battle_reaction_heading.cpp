#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/battle_reaction_heading.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"reaction heading: %s\n",why);std::abort();}
}
u32 word(){
    std::string text;
    u32 value=0;
    check(bool(std::cin>>std::setw(9)>>text)&&text.size()==8,"bounded observed word");
    const auto result=std::from_chars(text.data(),text.data()+text.size(),value,16);
    check(result.ec==std::errc{}&&result.ptr==text.data()+text.size(),"observed hexadecimal word");
    return value;
}
s16 halfword(){
    const auto bits=word();
    check(bits<=0xffff,"signed heading word extent");
    return std::bit_cast<s16>(u16(bits));
}
CharacterMovementTurn turn(){return {halfword(),halfword(),halfword()};}
bool equal(const CharacterMovementTurn& a,const CharacterMovementTurn& b){
    return a.body72==b.body72&&a.delta5aa==b.delta5aa&&a.rate7e==b.rate7e;
}
void observed(){
    for(unsigned i=0;i<3;++i){
        const auto body=halfword(),bearing=halfword();
        const auto divisor=word();
        const auto expected=turn();
        CharacterMovementTurn out;
        check(divisor<=32767&&battle_reaction_heading_begin(body,bearing,u16(divisor),&out)&&equal(out,expected),
              "reaction sector, snap and signed turn budget");
    }
    for(unsigned i=0;i<157;++i){
        const auto rate=bits_to_f32(word());
        const auto status=word();
        const auto in=turn(),expected=turn();
        CharacterMovementTurn out;bool done=false;
        check(status<=1&&character_movement_turn_step(in,rate,&out,&done)&&equal(out,expected)&&done==bool(status),
              "shared turn writes match before the later pose program");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of reaction heading rows");
    std::puts("Reaction heading: 3 exact allocations, 148 original steps and 9 controls PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--reaction-turns"){observed();return 0;}
    check(argc==1,"expected no arguments or a qualified heading comparison");
    CharacterMovementTurn out;bool done=false;
    check(battle_reaction_heading_begin(8192,0,120,&out)&&equal(out,{0,0,0})&&
          battle_reaction_heading_begin(8193,0,120,&out)&&equal(out,{16384,-16384,-136}),
          "sector half-quadrant boundary uses the prior body independently of bearing");
    check(!battle_reaction_heading_begin(0,0,0,&out)&&!battle_reaction_heading_begin(0,0,32768,&out),
          "zero and unsigned divisors do not select the bounded branch");
    check(character_movement_turn_begin({17,-31,0},4,&out)&&equal(out,{17,-31,-7}),
          "negative division truncates toward zero without moving the body");
    check(character_movement_turn_step({32760,14,20},1,&out,&done)&&equal(out,{-32762,0,0})&&done,
          "crossing uses exact residual and a signed halfword store");
    check(character_movement_turn_step({7,-3,0},1,&out,&done)&&equal(out,{7,0,0})&&done,
          "absent turn rate clears the residual without snapping");
}
