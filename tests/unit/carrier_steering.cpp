#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include "engine/gameplay/character_carrier_steering.hpp"

namespace {
using namespace gf;
void check(bool ok,const char* why){
    if(!ok){std::fprintf(stderr,"carrier steering: %s\n",why);std::abort();}
}
u32 word(){
    std::string token;
    check(bool(std::cin>>std::setw(9)>>token)&&token.size()==8,"bounded source word");
    u32 bits{};
    const auto result=std::from_chars(token.data(),token.data()+token.size(),bits,16);
    check(result.ec==std::errc{}&&result.ptr==token.data()+token.size(),"hexadecimal source word");
    return bits;
}
f32 scalar(){
    const f32 out=bits_to_f32(word());
    check(std::isfinite(out)&&std::abs(out)<1e9f,"bounded source scalar");
    return out;
}
CarrierVec vector(){return {scalar(),scalar(),scalar()};}
bool exact(f32 a,f32 b){return f32_to_bits(a)==f32_to_bits(b);}
bool exact(const CarrierVec& a,const CarrierVec& b){
    for(unsigned i=0;i<3;++i)if(!exact(a[i],b[i]))return false;
    return true;
}
f32 error(const CarrierVec& a,const CarrierVec& b){
    f32 bound=0;
    for(unsigned i=0;i<3;++i)bound=std::max(bound,std::abs(a[i]-b[i]));
    return bound;
}

void source(){
    unsigned approx_matches=0,ideal_angles=0;
    f32 worst_norm=0,worst_angle=0,worst_rotation=0;
    for(unsigned i=0;i<91;++i){
        const auto input=vector();
        const auto squared=scalar(),half=scalar(),correction=scalar(),reciprocal=scalar();
        const auto unit=vector();
        const auto scale=scalar();
        const auto expected=vector();
        const auto actual=character_carrier_normalize(input,CarrierNormalizationRefinement{half,correction});
        check(actual&&exact(actual->squared,squared)&&exact(actual->reciprocal,reciprocal)&&exact(actual->direction,unit),
              "post-estimate normalization word differs");
        check(exact(scale==0?actual->direction:character_carrier_velocity(actual->direction,scale),expected),
              "isolated leaf did not produce the live unit or scaled displacement");
        const auto approximation=character_carrier_normalize(input);
        check(bool(approximation),"bounded host approximation refused");
        approx_matches+=exact(unit,approximation->direction);
        worst_norm=std::max(worst_norm,error(unit,approximation->direction));
    }
    for(unsigned i=0;i<11;++i){
        const auto heading=vector(),delta=vector();
        const auto reciprocal=scalar(),length=scalar(),dot=scalar();
        const auto cosine=scalar(),angle=scalar();
        const auto axis=vector(),rotated=vector();
        const auto squared=character_carrier_norm_square(delta);
        check(exact(f32(f64(squared)*reciprocal),length),"source target length after the reciprocal factor");
        const auto actual=character_carrier_steering_inputs(heading,delta,length);
        check(actual&&!actual->fallback_axis&&exact(actual->dot,dot)&&exact(actual->cosine,cosine)&&exact(actual->axis,axis),
              "paired cosine or cross axis differs");
        const auto turn=character_carrier_turn(heading,actual->axis,actual->cosine,3);
        check(turn&&exact(turn->radians,angle),"exact observed steering angle");
        worst_rotation=std::max(worst_rotation,error(turn->direction,rotated));
        const auto ideal=character_carrier_steering_inputs(heading,delta,f32(std::sqrt(f64(squared))));
        check(bool(ideal),"host length approximation refused");
        const auto ideal_turn=character_carrier_turn(heading,ideal->axis,ideal->cosine,3);
        check(bool(ideal_turn),"host length approximation did not turn");
        ideal_angles+=exact(ideal_turn->radians,angle);
        worst_angle=std::max(worst_angle,std::abs(ideal_turn->radians-angle));
    }
    for(const auto& delta:{CarrierVec{0,10,0},CarrierVec{-10,0,0},CarrierVec{}}){
        const auto rotating=word();
        const auto cosine=scalar(),angle=scalar();
        const auto axis=vector(),direction=vector();
        const auto length=scalar();
        const auto heading=vector();
        const auto inputs=character_carrier_steering_inputs(heading,delta,length);
        if(delta==CarrierVec{}){
            check(!rotating&&!inputs&&exact(direction,heading),"coincident target skips rotation");
        }else{
            check(rotating==1&&inputs&&inputs->fallback_axis==(delta[0]<0)&&exact(inputs->axis,axis)&&exact(inputs->cosine,cosine),
                  "detached capped axis or fallback differs");
            const auto turn=character_carrier_turn(heading,inputs->axis,inputs->cosine,3);
            check(turn&&exact(turn->radians,angle)&&error(turn->direction,direction)<=.000002f,"detached three-degree rotation");
        }
    }
    std::cin>>std::ws;
    check(std::cin.eof()&&!std::cin.bad(),"exact input extent");
    check(worst_norm<=.0000002f&&worst_angle<=.00008f&&worst_rotation<=.000002f,"bounded approximation in the live sample");
    std::printf("Carrier steering: 91 normalizations, 11 turn inputs, 3 detached controls PASS\n");
    std::printf("approximation: %u %u %08X %08X %08X\n",approx_matches,ideal_angles,unsigned(f32_to_bits(worst_norm)),
                unsigned(f32_to_bits(worst_angle)),unsigned(f32_to_bits(worst_rotation)));
}
}

int main(int argc,char** argv){
    if(argc==2&&std::string_view(argv[1])=="--source"){source();return 0;}
    check(argc==1,"expected no arguments or a source comparison");
    const auto unit=character_carrier_normalize({3,4,0});
    check(unit&&exact(unit->squared,25)&&error(unit->direction,{.6f,.8f,0})<.000001f,"authored 3/4/5 vector");
    check(!character_carrier_normalize({})&&!character_carrier_normalize({1,0,0},CarrierNormalizationRefinement{-1,2}),
          "invalid normalization operands refused");
}
