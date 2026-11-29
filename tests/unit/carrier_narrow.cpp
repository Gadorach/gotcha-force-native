#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/battle_pair_targeting.hpp"
#include "engine/gameplay/collider_swept_pair.hpp"

namespace {
using namespace gf;
using namespace collider_segment_detail;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"carrier narrow: %s\n",why);std::abort();}
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 bits{};
    const auto result=std::from_chars(token.data(),token.data()+token.size(),bits,16);
    check(result.ec==std::errc{}&&result.ptr==token.data()+token.size(),"hexadecimal source word");
    return bits;
}
Vec vector(){return {bits_to_f32(word()),bits_to_f32(word()),bits_to_f32(word())};}

bool matches(const Vec& got,const Vec& expected){
    for(unsigned i=0;i<3;++i)if(f32_to_bits(got[i])!=f32_to_bits(expected[i]))return false;
    return true;
}
void source(){
    unsigned tested=0,hits=0,spheres=0,winners=0;
    for(unsigned visit=0;visit<7;++visit){
        const auto count=word(),expected=word();
        check(count<=18&&expected<=18,"bounded scan");
        std::array<BattlePairScoredSlot,18> scan{};
        unsigned accepted=0;
        for(unsigned i=0;i<count;++i){
            const auto slot=word(),kind=word(),hit=word(),score=word();
            const f32 core=bits_to_f32(word()),radius=bits_to_f32(word());
            const auto centre=vector();
            const Segment sweep{vector(),vector(),vector(),vector(),vector(),vector()};
            const Segment target{vector(),vector(),vector(),vector(),vector(),vector()};
            const auto axis=vector(),other=vector(),point=vector();
            check(slot<18&&(kind==0||kind==2)&&hit<=1,"bounded original shape/verdict");
            PairPoint result;
            check(kind==0?sphere_pair(sweep,core,centre,radius,&result):capsule_pair(sweep,core,target,radius,&result),
                  "qualified narrow input was refused");
            check(result.hit==bool(hit)&&result.route==(kind==0?PairRoute::SphereProjection:PairRoute::CapsuleClosest),
                  "narrow admission or projection route differs");
            check(matches(result.axis_point,axis)&&matches(result.other_axis_point,other)&&matches(result.point,point),
                  "narrow axis or contact word differs");
            if(result.hit){
                const auto squared=battle_pair_swept_score(centre,sweep.start);
                check(f32_to_bits(squared)==score,"admitted narrow pair rank word differs");
                scan[accepted++]={u8(slot),squared};
            }
            spheres+=unsigned(kind==0);
        }
        std::optional<u8> winner;
        check(battle_pair_nearest_scored(std::span(scan).first(accepted),400000000.f,&winner)&&
              (winner?unsigned(*winner)+1:0)==expected,"running narrow admission before rank changed the winner");
        tested+=count;hits+=accepted;winners+=bool(winner);
    }
    std::cin>>std::ws;
    check(tested==37&&hits==12&&spheres==9&&winners==3&&std::cin.eof()&&!std::cin.bad(),"exact source extent");
    std::puts("Carrier narrow: 37 decisions, 65 axis points, 12 contact points, three winners PASS");
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){source();return 0;}
    check(argc==1,"expected no arguments or a source comparison");
    const Segment sweep{{0,0,0},{10,0,0},{10,0,0},{-10,0,0},{1,0,0},{-1,0,0}};
    PairPoint result;
    check(sphere_pair(sweep,2,{12,0,0},3,&result)&&result.hit&&result.route==PairRoute::SphereCrossing&&
          result.point==Vec{9,0,0},"one core-radius root preempts fallback");
    check(sphere_pair(sweep,2,{5,5,0},3,&result)&&!result.hit&&result.route==PairRoute::SphereProjection,
          "sphere fallback rejects exact tangency");
    const Segment target{{5,5,-10},{5,5,10},{0,0,20},{0,0,-20},{0,0,1},{0,0,-1}};
    check(capsule_pair(sweep,2,target,3,&result)&&result.hit&&result.point==Vec{5,2,0},
          "nonparallel capsule admits exact tangency");
    check(!capsule_pair(sweep,2,sweep,3,&result)&&!capsule_pair(sweep,2,{},3,&result),
          "parallel and degenerate capsules are refused, not reported as misses");
    check(!sphere_pair(sweep,-2,{5,0,0},3,&result),"negative core radius is refused");
}
