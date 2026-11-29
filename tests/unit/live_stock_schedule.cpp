#include <array>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/weapon_stock_mode_zero.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"live stock schedule: %s\n",why);std::abort();}
}
unsigned decimal(unsigned limit){
    unsigned value=0;
    check(bool(std::cin>>value)&&value<=limit,"bounded integer field");
    return value;
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 value=0;
    const auto result=std::from_chars(token.data(),token.data()+token.size(),value,16);
    check(result.ec==std::errc{}&&result.ptr==token.data()+token.size(),"hexadecimal source word");
    return value;
}
WeaponStockState state(){
    return {s16(decimal(10)),s16(decimal(10)),300,bits_to_f32(word())};
}
struct Pilot {s16 limit;WeaponStockRefillMode mode;};
constexpr std::array pilots{Pilot{5,WeaponStockRefillMode::AddOnDebit},Pilot{10,WeaponStockRefillMode::SeedOnDepletion},
                            Pilot{10,WeaponStockRefillMode::SeedOnDepletion}};
bool same(WeaponStockState a,WeaponStockState b){
    return a.current==b.current&&a.previous==b.previous&&a.refill_preset==b.refill_preset&&
           f32_to_bits(a.refill_clock)==f32_to_bits(b.refill_clock);
}
}

unsigned compare_clock(Pilot pilot,unsigned visits,unsigned fanout=1){
    unsigned commits=0;
    WeaponStockState carry{pilot.limit,pilot.limit,300,0};
    for(unsigned n=0;n<visits;++n){
        const auto cuts=decimal(6);
        check(same(carry,state()),"visit starts on the previous published stock");
        bool paid=false,paid_seen=false,refilled=false;
        unsigned requests=0;
        for(unsigned i=0;i<cuts;++i){
            const auto kind=decimal(3);
            check(same(carry,state()),"live operation inlet carries the predicted count and float clock");
            const auto base=bits_to_f32(word());
            const bool fast=decimal(1),inhibit=decimal(1);
            if(kind==0){
                check(!refilled,"one original refill call per returning visit");
                refilled=true;
                const f32 step=fast?f32(f64(base)*10):base;
                const bool ok=pilot.mode==WeaponStockRefillMode::AddOnDebit?
                    weapon_stock_mode_one_refill(carry,pilot.limit,step,inhibit,&carry):
                    weapon_stock_mode_zero_refill(carry,pilot.limit,step,inhibit,&carry);
                check(ok,"live clock in the supported refill domain");
            }else if(kind==3){
                check(paid&&requests<fanout,"ordered factory requests must follow one accepted channel debit");
                ++requests;
            }else{
                WeaponStockPlan plan;
                check(weapon_stock_plan(carry,pilot.mode,kind==1?WeaponStockOperation::CheckOnly:WeaponStockOperation::Debit,1,&plan),
                      "live B stock check or commitment is supported");
                if(kind==2){
                    check(!paid_seen,"one committing request per visit");
                    paid_seen=true;paid=plan.accepted;commits+=paid;
                }
                carry=plan.state;
            }
        }
        check(same(carry,state())&&refilled&&requests==(paid?fanout:0),"world tail preserves stock and paid-only request fanout");
    }
    return commits;
}

void source(){
    unsigned commits=0;
    for(const auto pilot:pilots)commits+=compare_clock(pilot,900);
    std::cin>>std::ws;
    check(commits>0&&std::cin.eof()&&!std::cin.bad(),"exact witness extent");
    std::printf("Live stock schedule: 2700 world visits, %u paid requests PASS\n",commits);
}

void carrier(bool p125){
    for(unsigned i=0;i<(p125?3u:2u);++i)
        for(unsigned arm=0;arm<3;++arm)
            check(compare_clock(pilots[p125?1:i],340)==1,"one paid request regardless of carrier or shape availability");
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact live B carrier extent");
    std::puts(p125?"Live p125 B: 3060 visits and nine paid requests PASS":
                   "Live B carrier: 2040 visits and six paid requests PASS");
}

void rifle(bool team=false){
    constexpr Pilot stock{5,WeaponStockRefillMode::SeedOnDepletion};
    for(const auto fanout:{1u,2u,1u,2u}){
        if(!team)check(compare_clock(stock,40,fanout)==0,"the close cue does not commit rifle stock");
        for(unsigned arm=0;arm<(team?2u:3u);++arm)
            check(compare_clock(stock,220,fanout)==1,"a single paid cue funds all selected rifle requests");
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact live p076 extent");
    std::puts(team?"Live p076 team B: 1760 visits, 8 debits and 12 requests PASS":
                   "Live p076 B: 2800 visits, 12 debits and 18 requests PASS");
}

void wire(){
    constexpr std::array visits{180u,180u,180u,50u};
    const auto observed=[](){return WeaponStockState{s16(decimal(1)),s16(decimal(1)),0,bits_to_f32(word())};};
    unsigned paid=0,returned=0;
    for(const auto horizon:visits){
        WeaponStockState stock{1,1,0,0};
        for(unsigned n=0;n<horizon;++n){
            const auto count=decimal(6);
            for(unsigned j=0;j<count;++j){
                const auto kind=decimal(3);
                check(same(stock,observed()),"wire call sees the correct prior channel state");
                if(kind==0){
                    WeaponStockPlan plan;
                    check(weapon_stock_plan(stock,WeaponStockRefillMode::ClearClockOnDebit,WeaponStockOperation::Debit,1,&plan)&&
                          plan.accepted,"live paid X must have stock");
                    stock=plan.state;++paid;
                }else if(kind==3){
                    check(weapon_stock_return_one(stock,1,&stock),"return one to the paying channel");
                    ++returned;
                }
            }
            check(same(stock,observed()),"live wire tail has the predicted stock and clock");
        }
    }
    std::cin>>std::ws;
    check(paid==3&&returned==2&&std::cin.eof()&&!std::cin.bad(),"exact live wire extent");
    std::printf("Live wire stock: 590 visits, %u debits and %u returns PASS\n",paid,returned);
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){source();return 0;}
    if(argc==2&&std::string_view(argv[1])=="--wire"){wire();return 0;}
    if(argc==2&&std::string_view(argv[1])=="--carrier"){carrier(false);return 0;}
    if(argc==2&&std::string_view(argv[1])=="--carrier-p125"){carrier(true);return 0;}
    if(argc==2&&std::string_view(argv[1])=="--rifle"){rifle();return 0;}
    if(argc==2&&std::string_view(argv[1])=="--rifle-team"){rifle(true);return 0;}
    check(argc==1,"expected no arguments or a bounded source comparison");
    WeaponStockPlan plan;
    check(weapon_stock_plan({1,1,300,0},WeaponStockRefillMode::SeedOnDepletion,WeaponStockOperation::Debit,1,&plan)&&
          plan.accepted&&plan.state.current==0&&plan.state.refill_clock==300,"authored depletion arms rather than immediately refilling");
    auto carry=plan.state;
    check(weapon_stock_mode_zero_refill(carry,1,1,false,&carry)&&carry.current==0&&carry.refill_clock==299,
          "an independent visit spends the established clock");
}
