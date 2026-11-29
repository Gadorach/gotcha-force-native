#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include "engine/gameplay/borg_size_lease.hpp"
#include "engine/gameplay/character_support_step.hpp"

namespace {
using namespace gf;
using Admission=BorgSizeContactAdmission;
using Contact=BorgSizeContactResult;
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
template<class T> T number(){
    s32 value{};
    check(bool(std::cin>>value)&&value>=std::numeric_limits<T>::min()&&value<=std::numeric_limits<T>::max(),
          "bounded decimal source field");
    return T(value);
}
BorgSizeProfile table(){
    BorgSizeProfile p;
    for(auto& value:p.scales)value=bits_to_f32(word());
    return p;
}
BorgSizeLease lease(const BorgSizeProfile& p){
    auto result=BorgSizeLease::start(p);
    check(result.has_value(),"valid size profile");
    return *result;
}
void same(f32 value,const char* why){check(f32_to_bits(value)==word(),why);}
void end_packet(){
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact end of source size samples");
}
void queue(BorgSizeLease& body,s16 steps){
    check(body.queue_contact(Admission::Fresh,0,steps)==Contact::Queued,"fresh zero-HP contact");
}
void ticks(BorgSizeLease& body,unsigned count){
    check(count<=940,"size clock comparison bound");
    for(unsigned i=0;i<count;++i)body.visit_size_clock();
}
void observed(bool ledge=false,bool siblings=false){
    auto p=table();
    p.minimum=8;p.maximum=31;p.base=16;
    const unsigned arms=ledge?2:3,visits=ledge?100:63;
    constexpr std::array<s16,4> signed_steps{1,-1,2,-2};
    for(unsigned key=0;key<(siblings?4u:1u);++key)
    for(unsigned arm=0;arm<arms;++arm){
        auto body=lease(p);
        unsigned crossings=0;
        for(unsigned i=0;i<visits;++i){
            const auto delta=number<s16>();
            check(delta==0||delta==signed_steps[key],"live cast uses its declared signed size step");
            const auto refresh=body.applied_scale();
            body.visit_size_clock();
            if(delta)queue(body,delta);
            check(body.consume_contacts()==(delta?std::optional<s16>{delta}:std::nullopt),"one live scene batch");
            check(body.remaining_visits()==number<u16>(),"live size clock");
            same(body.target_scale(),"live target scale");
            same(body.applied_scale(),"live applied scale");
            same(body.applied_scale(),"live collider scale");
            const auto limit=character_scaled_support_limit(40.f,refresh);
            check(limit.has_value(),"bounded normal support dimension");
            same(*limit,"step limit uses the entering scale");
            same(f32(22.f*body.applied_scale()),"sphere core uses the current scale");
            if(ledge){
                const auto mark=number<u8>();
                check(mark<=1,"bounded crossing marker");
                if(mark){
                    const auto from=bits_to_f32(word()),to=bits_to_f32(word()),root=bits_to_f32(word());
                    CharacterSupportStep step;
                    check(from==50&&to==5&&character_support_step(to,from,*limit,&step),"the two natural floor planes");
                    const bool drop=step.band==CharacterSupportStepBand::Drop;
                    check(root==(drop?from:to)&&drop==(arm==0),"the live cast reverses the native endpoint verdict");
                    ++crossings;
                }
            }
        }
        check(crossings==unsigned(ledge),"one crossing on each live ledge route only");
    }
    end_packet();
    std::puts(siblings?"Live size siblings: 756 signed lease, dimension and core visits PASS":
              ledge?"Live cast ledge: 200 dimension and core pairs, two crossing verdicts PASS":
                    "Live size consumers: 189 step limits and 189 sphere core radii PASS");
}
void detached(){
    const auto source=table();
    for(unsigned i=0;i<20;++i){
        auto p=source;
        p.minimum=number<u8>();p.maximum=number<u8>();p.base=number<u8>();
        const auto excluded=number<u8>();
        check(excluded<=1,"bounded receiver exclusion");
        p.exclude_growth=p.exclude_shrink=bool(excluded);
        auto body=lease(p);
        const auto steps=number<s16>();
        const auto result=body.queue_contact(Admission::Fresh,0,steps);
        check(result==(excluded?Contact::Excluded:Contact::Queued),"detached receiver mask");
        const auto batch=body.consume_contacts();
        check(bool(batch)==!excluded&&batch.value_or(0)==number<s16>(),"detached batch");
        check(body.raw_index()==number<s16>()&&body.lookup_index()==number<u8>(),"detached raw and table index");
        check(body.temporary_offset()==number<s16>()&&body.remaining_visits()==number<u16>(),"detached lease");
        same(body.applied_scale(),"detached scene does not ramp");
        same(body.target_scale(),"detached target");
        body.visit_size_clock();
        same(body.applied_scale(),"detached first size tick");
        if(batch)ticks(body,898);
        check(body.remaining_visits()==(batch?1:0),"detached last active tick");
        same(body.applied_scale(),"detached settled size");
        body.visit_size_clock();
        check(body.remaining_visits()==0&&body.raw_index()==p.base&&body.temporary_offset()==0,"detached expiry");
        same(body.applied_scale(),"detached return ramp starts on expiry");
        ticks(body,40);
        same(body.applied_scale(),"detached restored scale");
    }
    for(unsigned i=0;i<10;++i){
        auto p=source;
        p.minimum=8;p.maximum=31;p.base=16;
        auto body=lease(p);
        const auto first=number<s16>(),second=number<s16>();
        const auto gap=number<u8>();
        check(gap==0||gap==3,"detached repeat gap");
        queue(body,first);
        if(gap){
            check(body.consume_contacts()==first,"detached first scene");
            ticks(body,gap);
        }
        if(second)queue(body,second);
        else check(body.queue_contact(Admission::Retained,0,first)==Contact::NotFresh,"retained token does not requeue");
        check(body.remaining_visits()==number<u16>(),"detached timer before second scene");
        const auto batch=body.consume_contacts();
        const auto expected_calls=number<u8>();
        check(unsigned(batch.has_value())==expected_calls&&batch.value_or(0)==number<s16>(),"detached final scene batch");
        check(body.temporary_offset()==number<s16>()&&body.raw_index()==number<s16>()&&
              body.remaining_visits()==number<u16>(),"detached stack, cancellation or refresh");
        same(body.applied_scale(),"detached final scene does not ramp");
        same(body.target_scale(),"detached final target");
        body.visit_size_clock();
        check(body.remaining_visits()==number<u16>(),"detached final next timer");
        same(body.applied_scale(),"detached final next scale");
        ticks(body,body.remaining_visits()+40);
        check(body.remaining_visits()==0&&body.raw_index()==p.base&&body.temporary_offset()==0,"detached repeat expiry");
        same(body.applied_scale(),"detached final restored scale");
    }
    end_packet();
    std::puts("Size lease: 20 detached single contacts and 10 repeat cases PASS");
}
void authored(){
    BorgSizeProfile p;
    p.minimum=0;p.maximum=2;p.base=1;
    p.scales[0]=.7f;p.scales[1]=1.f;p.scales[2]=1.4f;
    p.exclude_shrink=true;
    auto body=lease(p),peer=lease(p);
    check(body.queue_contact(Admission::Rejected,0,1)==Contact::NotFresh&&
          body.queue_contact(Admission::Retained,0,1)==Contact::NotFresh&&
          body.queue_contact(Admission::Fresh,1,1)==Contact::Invalid&&
          body.queue_contact(Admission::Fresh,0,0)==Contact::Invalid&&
          body.queue_contact(Admission::Fresh,0,3)==Contact::Invalid&&
          body.queue_contact(Admission::Fresh,0,-1)==Contact::Excluded&&
          !body.consume_contacts()&&!body.remaining_visits(),"unsupported contacts do not write a batch");
    for(unsigned i=0;i<63;++i)queue(body,2);
    check(body.queue_contact(Admission::Fresh,0,2)==Contact::QueueFull&&body.pending_steps()==126&&
          body.raw_index()==1&&body.applied_scale()==1.f,"overflow refuses without changing a queued batch or size");
    check(body.consume_contacts()==126&&body.raw_index()==63&&body.lookup_index()==2&&
          body.target_scale()==1.4f&&body.applied_scale()==1.f,"raw and lookup clamping are separate");
    body.visit_size_clock();
    queue(body,1);
    check(body.consume_contacts()==1&&body.remaining_visits()==899,"saturation cannot refresh the timer");
    check(!peer.pending_steps()&&!peer.remaining_visits()&&peer.target_scale()==1.f&&peer.applied_scale()==1.f,
          "another recipient does not inherit the first recipient's lease");
    p.minimum=2;
    check(!BorgSizeLease::start(p),"invalid index range refused");
    p.minimum=0;
    p.scales[0]=std::numeric_limits<f32>::quiet_NaN();
    check(!BorgSizeLease::start(p),"invalid reachable scale refused");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--live-size"){observed();return 0;}
    if(argc==2&&std::string_view(argv[1])=="--live-size-ledge"){observed(true);return 0;}
    if(argc==2&&std::string_view(argv[1])=="--live-size-siblings"){observed(false,true);return 0;}
    if(argc==2&&std::string_view(argv[1])=="--detached-size"){detached();return 0;}
    check(argc==1,"expected no arguments or a source comparison");
    authored();
}
