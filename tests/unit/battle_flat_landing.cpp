#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include "engine/gameplay/battle_flat_landing.hpp"

namespace {
using namespace gf;
using Result=BattleFlatLandingResult;
using Point=std::array<f32,3>;

void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"flat landing: %s\n",why);std::abort();}
}
f32 read_word(){
    std::string token;
    u32 word=0;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded comparison word");
    const auto parse=std::from_chars(token.data(),token.data()+token.size(),word,16);
    check(parse.ec==std::errc{}&&parse.ptr==token.data()+token.size(),"hex comparison word");
    return bits_to_f32(word);
}
Point read_point(){return {read_word(),read_word(),read_word()};}
bool exact(f32 a,f32 b){return f32_to_bits(a)==f32_to_bits(b);}
bool exact(const Point& a,const Point& b){return exact(a[0],b[0])&&exact(a[1],b[1])&&exact(a[2],b[2]);}

void owned(){
    BattleLandingPoseHeights p{10,28,50,6,5,.5f};
    std::array<f32,2> feet{34,35};
    f32 offset=-1;
    check(battle_pose_landing_offset(p,feet,&offset)&&offset==15*.35f,"centre uses its own allowance and weight");
    p.body_probe_y=14;
    check(battle_pose_landing_offset(p,feet,&offset)&&offset==2*.35f,"body probe is relative to the current root");
    feet[1]=8;
    check(battle_pose_landing_offset(p,feet,&offset)&&exact(offset,0),"lower foot can clamp the offset");
    feet[1]=std::numeric_limits<f32>::infinity();
    check(!battle_pose_landing_offset(p,feet,&offset)&&offset==0&&
          !battle_pose_landing_offset(p,{},&offset)&&offset==0,"an invalid or omitted foot sample cannot publish");
    feet[1]=19;
    p.weight=1;
    p.root_y=-10;
    check(battle_pose_landing_offset(p,feet,&offset)&&offset==12*.7f,
          "the same world-joint inputs at a new root change the body-probe offset");
    p.weight=1.25f;
    check(!battle_pose_landing_offset(p,feet,&offset)&&offset==12*.7f,"declared weight is bounded");

    const BattleFlatLandingPlane selected{true,3,{0,1,0}};
    const Point descending{8,11,7};
    Point attempted{4,1,3},out{};
    check(battle_flat_landing_candidate(attempted,descending,2,selected,&out)==Result::Candidate&&out==attempted,
          "descending equality accepts without replacing the root by the floor");
    const auto last=out;
    check(battle_flat_landing_candidate(attempted,descending,std::nextafter(2.f,3.f),selected,&out)==Result::AbovePlane&&
          out==last,"a one-word collider height difference can refuse");
    check(battle_flat_landing_candidate(attempted,{4,0,3},2,selected,&out)==Result::Separating&&out==last,
          "rising equality separately refuses without publishing");
    auto unsupported=selected;
    unsupported.normal={0,.99f,.1f};
    check(battle_flat_landing_candidate(attempted,descending,2,unsupported,&out)==Result::Unsupported&&out==last,
          "slopes cannot become flat candidates");
    for(auto flag:{&BattleFlatLandingPlane::attached,&BattleFlatLandingPlane::callback_pending,
                   &BattleFlatLandingPlane::probe_disabled}){
        unsupported=selected;unsupported.*flag=true;
        check(battle_flat_landing_candidate(attempted,descending,2,unsupported,&out)==Result::Unsupported&&out==last,
              "attached, callback and disabled routes refuse");
    }
    check(battle_flat_landing_candidate(attempted,descending,2,{},&out)==Result::Unsupported&&out==last&&
          battle_flat_landing_candidate(attempted,descending,-1,selected,&out)==Result::Invalid&&out==last,
          "no implicit stage or alternate negative-offset behavior");
    const BattleFlatLandingPlane flat{true,0,{0,1,0}};
    check(battle_flat_landing_candidate({0,0,0},{0,-1e-6f,0},0,flat,&out)==Result::Candidate&&out==Point{},
          "near-zero displacement has no directional test");
    check(battle_flat_landing_candidate({1,0,0},{0,-1e-6f,0},0,flat,&out)==Result::Separating&&out==Point{},
          "a planar displacement can activate the rising check");
    const auto threshold_x=bits_to_f32(0x36a7c5acu),threshold_y=bits_to_f32(0x37114b82u);
    check(battle_flat_landing_candidate({threshold_x,0,0},{0,-threshold_y,0},0,flat,&out)==Result::Candidate&&
          out==Point{threshold_x,0,0},"round each square before summing at exact directional-cutoff equality");
    attempted={12,-20,13};
    check(battle_flat_landing_candidate(attempted,descending,8,flat,&attempted)==Result::Candidate&&
          attempted==Point{12,-8,13},"accepted output preserves planar root and remains below its collider contact");
}
void observed(){
    for(unsigned i=0;i<5;++i){
        const BattleLandingPoseHeights p{read_word(),read_word(),read_word(),read_word(),read_word(),read_word()};
        const std::array<f32,2> feet{read_word(),read_word()};
        const auto expected=read_word();
        f32 actual=-1;
        check(battle_pose_landing_offset(p,feet,&actual)&&exact(actual,expected),
              "observed joint-offset writer");
    }
    unsigned accepted=0,above=0,rising=0;
    for(unsigned i=0;i<21;++i){
        const auto attempted=read_point(),previous=read_point();
        const auto offset=read_word(),height=read_word();
        const BattleFlatLandingPlane floor{true,height,read_point()};
        unsigned expected=0;
        check(bool(std::cin>>expected)&&expected>=1&&expected<=3,"bounded observed branch");
        const auto expected_root=read_point();
        constexpr Point canary{100,500,1000};
        Point out=canary;
        const auto result=battle_flat_landing_candidate(attempted,previous,offset,floor,&out);
        switch(expected){
        case 1:check(result==Result::Candidate&&exact(out,expected_root),"observed accepted root");++accepted;break;
        case 2:check(result==Result::AbovePlane&&out==canary,"observed above-plane rejection");++above;break;
        case 3:check(result==Result::Separating&&out==canary,"observed rising rejection");++rising;break;
        }
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad()&&accepted==12&&above==5&&rising==4,
          "exact end and branch totals of the source packet");
    std::puts("Flat landing: 5 exact offsets, 12 exact roots and 9 untouched refusals PASS");
}
} // namespace

int main(int argc,char** argv){
    owned();
    if(argc==2&&std::string_view(argv[1])=="--source-landing")observed();
    else check(argc==1,"expected no arguments or --source-landing with qualified words");
}
