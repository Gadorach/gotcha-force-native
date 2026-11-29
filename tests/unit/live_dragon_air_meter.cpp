#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/character_air_resource.hpp"

namespace {
using namespace gf;
constexpr AirMeterRules rules{AirMeterRecoveryGate::PreviousGroundedCache,10000,0,2000,{100,25,200,15}};
void check(bool value,const char* why){
    if(!value){std::fprintf(stderr,"live Dragon meter: %s\n",why);std::abort();}
}
unsigned decimal(unsigned limit){
    unsigned value=0;
    check(bool(std::cin>>value)&&value<=limit,"bounded integer field");
    return value;
}
f32 rate(){
    std::string word;
    check(bool(std::cin>>std::setw(9)>>word)&&word.size()==8,"bounded rate word");
    u32 bits=0;
    const auto result=std::from_chars(word.data(),word.data()+word.size(),bits,16);
    check(result.ec==std::errc{}&&result.ptr==word.data()+word.size(),"hexadecimal rate");
    return bits_to_f32(bits);
}
CharacterAirResourceState state(){
    return {s16(decimal(10000)),s16(decimal(255)),u8(decimal(127))};
}
bool same(const CharacterAirResourceState& a,const CharacterAirResourceState& b){
    return a.value736==b.value736&&a.delay73a==b.delay73a&&a.air_actions747==b.air_actions747;
}
void compare(bool archived_costs){
    unsigned debits=0;
    for(unsigned model=0;model<6;++model){
        auto input=rules;
        if(archived_costs)for(auto& cost:input.costs)cost=s16(decimal(10000));
        for(unsigned arm=0;arm<3;++arm){
            CharacterAirResourceState carried{input.limit,0,0};
            for(unsigned n=0;n<260;++n){
                const auto cached=u8(decimal(1));
                const auto before=state(), recovered=state();
                const auto slot=u8(decimal(4)); // 4 means no observed debit call.
                const auto multiplier=rate();
                const auto after=state();
                CharacterAirResourceState next;
                check(same(carried,before),"visit begins with the last published resource");
                check(character_air_resource_recover(before,input,0,cached,&next)&&same(next,recovered),
                      "recover using the cache before the action pass, not later contact");
                if(slot<4){
                    check(character_air_resource_consume(next,input,slot,multiplier,&next),"actual named charge is supported");
                    ++debits;
                }
                check(same(next,after),"the original world publishes the independently predicted meter state");
                carried=next;
            }
        }
    }
    std::cin>>std::ws;
    check(debits&&std::cin.eof()&&!std::cin.bad(),"exact Dragon witness extent");
    std::printf("Dragon air meter: 4680 visits, %u observed charges PASS\n",debits);
}
}

int main(int argc,char** argv){
    if(argc==2){
        const std::string_view mode=argv[1];
        check(mode=="--source"||mode=="--source-archived-costs","expected a bounded source comparison mode");
        compare(mode=="--source-archived-costs");return 0;
    }
    check(argc==1,"expected default or bounded source comparison");
    CharacterAirResourceState after;
    check(character_air_resource_recover({7900,0,0},rules,0,1,&after)&&after.value736==7900,
          "airborne resource visit does not refill");
    check(character_air_resource_recover(after,rules,0,0,&after)&&after.value736==9900,
          "the following grounded resource visit refills by the configured increment");
}
