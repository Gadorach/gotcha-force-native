#include "engine/gameplay/borg_projected_slash.hpp"
#include "engine/gameplay/collider_attack_quad.hpp"
#include "tests/unit/collider_plane_fixture.hpp"
#include "tests/unit/projectile_grid_fixture.hpp"
#include <cstdio>
#include <cstdlib>

namespace {
using namespace gf;
using V=std::array<f32,3>;
using Phase=BorgSlashPhase;
using Allocation=BorgSlashAllocation;
using Op=ColliderPlaneLifecycleOperation;
std::string error;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"projected slash: %s (%s)\n",why,error.c_str());std::abort();}
}
void quad(){
    CharacterCollisionDescriptor d;
    d.declared=true;d.shape=3;d.flags2=1;d.end8=-1;d.local_point={0,0,10};
    const float fields[]={2,-4,0,-3,-2,0,0,4,0,-3,2,0,0};
    for(unsigned i=0;i<13;++i)store_be32(d.source.data()+24+4*i,f32_to_bits(fields[i]));
    ColliderAttackQuad q;
    auto wrong=d;wrong.end8=1;
    check(!q.bind(wrong,1,0)&&!q.bind(d,1,1)&&q.bind(d,1,0),"bounded child profile");
    ColliderPlaneLifecycleOwnerFields owner;
    owner.lifecycle_declared=owner.registration.present=owner.registration.declared=true;
    owner.registration.active00=owner.registration.kind83=1;
    CollisionRegistrationPeerFields peer;
    ColliderAttackVisit out;
    ColliderAttackCounters counts;
    Mat4 m;
    auto visit=[&](){return q.visit(collider_plane_fixture::profile(),owner,peer,m,3,&counts,&out,&error);};
    check(!visit()&&!q.shape()&&!counts.serial,"missing peer rolls back geometry and token");
    peer.declared=peer.present=true;
    check(visit()&&out.operation==Op::Initialize&&out.membership.contains(CollisionRegistrationList::L477C)&&
          counts.serial==1&&counts.token26c==1,"one attack token");
    const auto first=*q.shape();
    check(first.center64==V{0,0,10}&&first.previous70==first.center64&&first.radius88==6&&first.broad_radius7c==11&&
          first.vertices==std::array<V,6>{{{-2,0,10},{2,0,10},{-4,0,7},{4,0,7},{-4,0,7},{2,0,10}}}&&
          first.normals[0]==V{0,1,0}&&first.normals[1]==first.normals[0],"triangle order and radius");
    m.at(0,3)=4;owner.freeze281=1;
    check(visit()&&out.operation==Op::Update&&q.shape()->previous104==first.vertices[2]&&
          q.shape()->previous70==first.center64&&q.shape()->previous_normals==first.normals&&
          q.shape()->broad_radius7c==15&&counts.serial==1,"motion expands broad phase");
    m.at(0,3)=7;owner.freeze281=0;owner.registration.disabled276=1;
    check(visit()&&out.operation==Op::Hold&&q.shape()->center64[0]==4&&!out.membership.lists,"hold and filter");
    m.at(0,0)=0;
    check(!visit()&&q.shape()->center64[0]==4,"incomplete normals refuse");
    owner.retire1d8=1;
    check(visit()&&out.operation==Op::RetirementRequired&&!q.shape()&&!visit(),"retire before geometry");
}
void flight(){
    StihGrid floor,wall;
    auto load=[](StihGrid& grid,const std::vector<u8>& b){return grid.load({b.data(),b.size()},&error);};
    check(load(floor,projectile_grid_fixture::grid(0))&&load(wall,projectile_grid_fixture::grid(60,true)),"grid");
    BorgSlashSpec spec{15,16,0,4,15,{0,100,50},30,-2,{.25f,.25f,.25f},0,1,-1};
    BorgSlashSource source{10,0,1,1,1};
    std::array<Mat4,1> joints;
    joints[0].at(0,3)=25;
    BorgProjectedSlash seed;
    auto bad=spec;bad.flags=9;
    check(!seed.spawn(bad,source,joints)&&!seed.spawn(spec,source,{})&&seed.spawn(spec,source,joints)&&
          !seed.spawn(spec,source,joints)&&seed.position()==V{25,100,50},"joint spawn and ownership");
    BorgSlashVisit in;
    in.declared=in.slots.declared=true;in.owner_phase=1;in.owner_model=10;
    in.bounds={{0,499,0,499,500,true},500,true};in.grids={&floor,&floor,&floor};
    BorgSlashRequests out;
    auto s=seed;
    auto visit=[&](){return s.visit(in,&out,&error);};
    check(s.needs_contact(in)&&!visit(),"require actual allocation outcome");
    in.allocation=Allocation::Failed;
    check(visit()&&s.phase()==Phase::Retire&&!out.select_record&&!out.retire_contacts,"allocation failure");
    in.allocation=Allocation::Unobserved;
    check(visit()&&out.retire_contacts&&s.phase()==Phase::Release&&visit()&&out.release&&!visit(),"retire then free");
    s=seed;in.allocation=Allocation::Bound;in.modifiers_b1=1;
    check(!visit()&&!out.select_record&&s.needs_contact(in),"modifier refused without advancing");
    in.modifiers_b1=0;in.slots.declared=false;
    check(!visit()&&s.position()==seed.position(),"missing proximity snapshot");
    in.slots.declared=true;
    check(visit()&&out.select_record==15&&s.selector()==1&&s.position()==V{25,100,78}&&s.speed()==28&&
          s.remaining()==14&&s.visible()&&s.viewer_material(1)==0&&s.viewer_material(0)==1&&
          !s.needs_contact(in)&&!visit(),"immediate active step; one allocation only");
    in.allocation=Allocation::Unobserved;
    const auto active=s;
    for(int n=2;n<=14;++n)check(visit()&&s.remaining()==15-n&&s.speed()==30-2*n&&!out.retire_contacts,"flight");
    in.scene51=3;
    check(visit()&&s.fading()&&s.remaining()==10&&s.velocity()==V{0,0,2}&&s.speed()==0&&s.position()[2]==260&&
          out.retire_contacts&&out.select_record==16&&!s.selector()&&!s.viewer_material(0)&&
          !out.replace_alpha,"fade switch and scene override");
    for(int n=1;n<=10;++n)check(visit()&&!out.retire_contacts&&out.replace_alpha&&
        std::abs(*out.replace_alpha-(1-.1f*n))<1e-6f&&std::abs(s.scale()[0]-(.25f+.00625f*n))<1e-6f&&
        s.position()[2]==260+2*n&&s.visible()==(n!=10),"fade movement, growth and alpha");
    check(s.phase()==Phase::Retire&&visit()&&out.retire_contacts&&visit()&&out.release,"fade cleanup");
    s=active;in.owner_model=11;
    check(visit()&&s.phase()==Phase::Release&&out.retire_contacts,"model mismatch before dispatch");
    s=seed;in.owner_model=10;in.owner_phase=2;
    check(!s.needs_contact(in)&&visit()&&s.phase()==Phase::Release&&out.retire_contacts,"lost owner during spawn");
    s=active;in.owner_phase=0;
    check(visit()&&s.phase()==Phase::Retire&&out.retire_contacts,"inactive owner in active callback");
    s=active;in.owner_phase=1;in.slots.slots[5]={true,true,{25,100,254}};
    check(visit()&&out.retire_contacts&&!out.stage_impact&&s.phase()==Phase::Retire,"inclusive type-7 proximity");
    in.slots.slots={};in.grids[1]=&wall;in.allocation=Allocation::Bound;
    joints[0].at(0,3)=0;joints[0].at(2,3)=25;joints[0].at(0,2)=1;joints[0].at(2,2)=0;
    joints[0].at(0,0)=0;joints[0].at(2,0)=-1;
    s={};
    check(s.spawn(spec,source,joints)&&visit()&&out.stage_impact&&s.position()==V{60,100,25}&&
          !out.retire_contacts&&!s.visible(),"wall hides immediately at clipped point");
    in.allocation=Allocation::Unobserved;
    check(visit()&&out.retire_contacts&&s.phase()==Phase::Release,"wall delays contact retirement");
    s={};joints[0].at(1,3)=1200;in.allocation=Allocation::Bound;
    check(s.spawn(spec,source,joints)&&visit()&&out.retire_contacts&&!out.stage_impact&&
          s.position()[0]==50&&s.phase()==Phase::Retire,"bounds before movement");
}
}
int main(){quad();flight();}
