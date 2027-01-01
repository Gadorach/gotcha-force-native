#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include "engine/gameplay/character_carrier_aim.hpp"
#include "engine/gameplay/character_carrier_warning.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"carrier aim: %s\n",why);std::abort();}
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 bits{};
    const auto result=std::from_chars(token.data(),token.data()+token.size(),bits,16);
    check(result.ec==std::errc{}&&result.ptr==token.data()+token.size(),"hexadecimal source word");
    return bits;
}
bool flag(){const auto value=word();check(value<=1,"bounded source flag");return value!=0;}
CarrierVec vector(){return {bits_to_f32(word()),bits_to_f32(word()),bits_to_f32(word())};}
void source(){
    unsigned clears=0,refreshes=0;
    for(unsigned i=0;i<16;++i){
        const bool present=flag(),owner=flag(),active=flag(),ordinary=flag(),blocked=flag();
        const auto countdown=word(),gate=word(),route=word(),next=word();
        const bool notified=flag(),measured=flag();
        const auto squared=word();
        const f32 radius=bits_to_f32(word());
        const auto centre=vector(),root=vector(),displacement=vector(),endpoint=vector();
        check(countdown>=1&&countdown<=2&&gate<=3&&route<=2&&next>=1&&next<=2,"bounded source cadence and route");
        std::optional<CarrierSphereAimLock> lock;
        if(present)lock=CarrierSphereAimLock{centre,radius,owner,active,ordinary,blocked};
        const auto plan=character_carrier_sphere_aim_visit(lock,root,50.f,u8(countdown),2);
        check(plan&&unsigned(plan->gate)==gate&&unsigned(plan->route)==route&&plan->countdown==next&&
              plan->ordinary_owner_callback==notified,"lock decision, cadence, or callback differs");
        check(bool(plan->squared_centre_distance)==measured&&(!measured||f32_to_bits(*plan->squared_centre_distance)==squared),
              "range check reached or scored a different pair");
        const auto got=character_carrier_endpoint(root,displacement);
        for(unsigned k=0;k<3;++k)check(f32_to_bits(got[k])==f32_to_bits(endpoint[k]),"powered root from the supplied motion differs");
        clears+=present&&plan->gate!=CarrierLockGate::Retained;
        refreshes+=plan->route==CarrierAimRoute::Refresh;
    }
    std::cin>>std::ws;
    check(clears==9&&refreshes==5&&std::cin.eof()&&!std::cin.bad(),"exact source extent");
    std::puts("Carrier aim: 16 controls, nine clears, five refreshes PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){source();return 0;}
    check(argc==1,"expected no arguments or a source comparison");
    for(int angle=-32768;angle<=32767;++angle){
        const auto side=carrier_warning_sector(s16(angle),false);
        const auto flipped=carrier_warning_sector(s16(angle),true);
        const auto magnitude=std::abs(angle);
        check(side==(magnitude<=10240?1:magnitude>22528?4:angle>0?2:8)&&
              flipped==(side==2?8:side==8?2:side),"inclusive sector thresholds and reversed sides");
    }
    const CarrierVec forward{0,0,1},back{0,0,-1};
    check(character_carrier_warning(back,{},back,{0,0,100},32767,false)==1,
          "post-turn displacement takes priority over fallback velocity");
    check(character_carrier_warning({},{},forward,{0,0,100},0,false)==4&&
          character_carrier_warning({},{},{},{0,0,100},0,false)==0,
          "a tiny step uses velocity only if it has a direction");
    check(character_carrier_warning(back,{},forward,{0,0,100},16384,false)==2&&
          character_carrier_warning(back,{},forward,{0,0,100},-16384,false)==8,
          "heading wraps relative to the recipient camera");
    check(character_carrier_warning(back,{},forward,{0,57,100},0,false)==4&&
          character_carrier_warning(back,{},forward,{0,58,100},0,false)==0&&
          character_carrier_warning({0,0,-100},{},forward,{0,0,-10},0,false)==0,
          "3D cone uses the advanced root and rejects an overshoot");
    check(!character_carrier_warning(back,{},forward,{0,NAN,1},0,false),"invalid warning geometry");
    const CarrierVec root{};
    CarrierSphereAimLock sphere{{71,0,0},20,true,true,true,false};
    auto plan=character_carrier_sphere_aim_visit(sphere,root,50,1,2);
    check(plan&&plan->gate==CarrierLockGate::Retained&&plan->ordinary_owner_callback&&plan->countdown==2,"retained and due");
    sphere.centre[0]=70;
    plan=character_carrier_sphere_aim_visit(sphere,root,50,1,2);
    check(plan&&plan->gate==CarrierLockGate::TooClose&&plan->countdown==1,"inclusive inner range boundary");
    sphere.radius=std::numeric_limits<f32>::quiet_NaN();
    check(!character_carrier_sphere_aim_visit(sphere,root,50,1,2),"invalid eligible shape refused");
    sphere.owner_present=false;
    plan=character_carrier_sphere_aim_visit(sphere,root,50,1,2);
    check(plan&&plan->gate==CarrierLockGate::OwnerRejected&&!plan->squared_centre_distance,"invalid owner does not query stale geometry");
    check(!character_carrier_sphere_aim_visit({},root,50,0,2),"unsupported countdown refused");
}
