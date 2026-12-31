#include "engine/gameplay/collider_attack_sphere.hpp"
#include "tests/unit/collider_plane_fixture.hpp"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace gf;
using Op=ColliderPlaneLifecycleOperation;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"attack sphere: %s\n",why);std::abort();}
}
}
int main(){
    CharacterCollisionDescriptor d;
    d.declared=true;d.flags2=1;d.binding1=4;d.parameter4=1;d.local_point={1,0,0};d.start6=2;d.end8=5;
    store_be32(d.source.data()+24,f32_to_bits(4));
    const auto profile=collider_plane_fixture::profile();
    ColliderAttackSphere sphere;
    ColliderAttackVisit out;
    ColliderAttackCounters counters{65535,0,0,1,0,0,true,true};
    ColliderPlaneLifecycleOwnerFields owner;
    owner.lifecycle_declared=owner.generation_declared=owner.clock_declared=true;
    owner.registration.declared=owner.registration.present=true;
    owner.registration.active00=1;owner.registration.active76c=16;
    owner.generation1cec=3;owner.generation1ced=1;
    Mat4 frame;
    auto run=[&](float clock){
        owner.clock1cdc=clock;
        return sphere.visit(profile,owner,frame,1,&counters,&out,nullptr);
    };
    check(!sphere.bind(d,3,1,1,1),"unqualified repeat");
    auto child=d;child.shape=3;
    check(!sphere.bind(child,3,1,1,0),"child shape refused");
    check(sphere.bind(d,3,1,1,0)&&run(1.99f)&&out.operation==Op::Waiting&&!sphere.shape()&&
          !out.membership.lists&&counters.serial==65535,"wait, no publication");
    owner.registration.timer720=std::numeric_limits<float>::infinity();
    check(!run(2)&&!sphere.shape()&&!counters.initialized1ca&&counters.serial==65535,"rollback on registration failure");
    owner.registration.timer720=1;
    check(run(2)&&out.operation==Op::Initialize&&out.membership.contains(CollisionRegistrationList::L477C)&&
          counters.serial==1&&counters.token26c==1&&counters.field2ad==0&&counters.source404==1&&counters.target40c==1,
          "nonzero token, counters and attack list independent of receiving timer");
    frame.at(0,3)=.5f;
    check(run(3)&&!sphere.segment()&&sphere.shape()->broad_radius7c==4.5f&&
          sphere.shape()->sweep->previous_start_d4[0]==4,"half-unit small travel and radius alias");
    frame.at(0,3)=4.5f;
    check(run(4)&&sphere.segment()&&sphere.segment()->start[0]==1.5f&&sphere.segment()->end[0]==5.5f&&
          sphere.shape()->center64[0]==3.5f&&sphere.shape()->broad_radius7c==6,"moving midpoint and expanded radius");
    frame.at(0,3)=5.5f;owner.freeze281=1;
    check(run(5.99f)&&sphere.segment()->start[0]==5.5f&&sphere.segment()->end[0]==6.5f,"raw trailing endpoint");
    owner.registration.disabled276=1;owner.freeze281=0;
    check(run(6)&&out.operation==Op::Hold&&!out.membership.lists,"hold releases before next expiry check");
    check(run(6)&&out.operation==Op::RetirementRequired&&!sphere.shape()&&!run(7),"one retirement");
    owner.registration.disabled276=0;
    check(sphere.bind(d,3,1,1,0)&&run(9)&&out.operation==Op::Initialize&&counters.serial==1&&
          run(9)&&out.operation==Op::RetirementRequired,"skipped window and shared initialization gate");
    counters.initialized1ca=0;counters.field2ad=1;frame.at(0,0)=0;
    check(sphere.bind(d,3,1,0x20,0)&&run(2)&&out.degenerate&&!out.membership.lists&&
          counters.serial==2&&counters.source404==1&&counters.field2ad==1,"token precedes column filter; no count flag");
    owner.generation1ced=2;owner.clock_declared=false;
    check(run(0)&&out.operation==Op::RetirementRequired,"program interruption precedes clock");
    owner.generation1cec=8;
    check(sphere.bind(d,8,2,1,0)&&run(0)&&out.operation==Op::RetirementRequired,"compare full signed identity");
    owner.generation_declared=false;owner.retire1d8=1;
    check(sphere.bind(d,3,1,1,0)&&run(0)&&out.operation==Op::RetirementRequired,"owner retirement first");
}
