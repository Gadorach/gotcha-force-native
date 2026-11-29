#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/battle_pair_targeting.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"carrier selection: %s\n",why);std::abort();}
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 bits{};
    const auto result=std::from_chars(token.data(),token.data()+token.size(),bits,16);
    check(result.ec==std::errc{}&&result.ptr==token.data()+token.size(),"hexadecimal source word");
    return bits;
}
std::array<f32,3> vector(){return {bits_to_f32(word()),bits_to_f32(word()),bits_to_f32(word())};}
void source(){
    unsigned winners=0;
    for(unsigned visit=0;visit<7;++visit){
        const auto count=word(),expected=word(),wrong_point=word();
        check(count<=18&&expected<=18&&wrong_point<=18,"bounded scan count and result");
        std::array<BattlePairScoredSlot,18> scan{},by_point{};
        for(unsigned i=0;i<count;++i){
            const auto slot=word(),score=word();
            const auto receiver=vector(),start=vector(),selected_point=vector();
            const auto got=battle_pair_swept_score(receiver,start);
            check(slot<18&&f32_to_bits(got)==score,"paired receiver-to-sweep-start score");
            scan[i]={u8(slot),got};
            by_point[i]={u8(slot),battle_pair_swept_score(selected_point,start)};
        }
        std::optional<u8> winner;
        check(battle_pair_nearest_scored(std::span(scan).first(count),400000000.f,&winner)&&
              (winner?unsigned(*winner)+1:0)==expected,"select the actual admitted candidate in original scan order");
        winners+=unsigned(winner.has_value());
        std::optional<u8> substitute;
        check(battle_pair_nearest_scored(std::span(by_point).first(count),400000000.f,&substitute)&&
              (substitute?unsigned(*substitute)+1:0)==wrong_point&&(!winner||winner!=substitute),
              "a point-distance substitution chooses the wrong shape on every hit");
    }
    std::cin>>std::ws;
    check(winners==3&&std::cin.eof()&&!std::cin.bad(),"exact live selection extent");
    std::puts("Carrier selection: seven live rankings, three selected receivers PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){source();return 0;}
    check(argc==1,"expected no arguments or a source comparison");
    const std::array scan{BattlePairScoredSlot{6,16},BattlePairScoredSlot{9,9},BattlePairScoredSlot{2,9}};
    std::optional<u8> winner;
    check(battle_pair_nearest_scored(scan,100,&winner)&&winner==2,"last tied admitted shape wins");
    check(battle_pair_nearest_scored(scan,8,&winner)&&!winner,"no choice beyond the starting threshold");
    const std::array duplicate{scan[0],scan[0]};
    check(!battle_pair_nearest_scored(duplicate,100,&winner)&&!winner,"ambiguous duplicate inputs are refused");
}
