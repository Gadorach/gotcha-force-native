#pragma once
#include <array>
#include <string>
#include "engine/core/types.hpp"
namespace gf {
// Two logical joints and signed limits/weights in the same row order as
// the shared look math: yaw+, yaw-, pitch-, pitch+, then the four weights.
struct BattlePoseLookSpec {
    u8 joint=0,reference=0;
    std::array<s16,8> row{};
};
inline bool battle_pose_look_valid(const BattlePoseLookSpec& p){
    return p.joint>=2&&p.joint<32&&p.reference>=2&&p.reference<32&&p.joint!=p.reference&&
        p.row[0]>0&&p.row[1]<0&&p.row[2]<0&&p.row[3]>0;
}
struct BattleLookTailProfile {std::array<u32,3> words{};bool loaded=false;f32 decay()const{return bits_to_f32(words[0]);}f32 aim_gain()const{return bits_to_f32(words[1]);}};
inline bool battle_look_tail_profile_valid(const BattleLookTailProfile& p){return p.loaded&&p.words==std::array<u32,3>{0x3f75c28fu,0x3dcccccdu,0x5000u};}
inline bool battle_look_tail_profile_load(ByteView b,BattleLookTailProfile* out,std::string* error){
    if(out)*out={};
    auto fail=[&](){if(error)*error="battle look tail profile: source operands/extent";return false;};
    if(!out||!b.data||b.size!=32||b.be32(0)!=0x47464c54u||b.be32(4)!=1||b.be32(8)!=32||b.be32(12)||b.be32(28))return fail();
    BattleLookTailProfile p;p.loaded=true;for(unsigned i=0;i<3;++i)p.words[i]=b.be32(16+4*i);if(!battle_look_tail_profile_valid(p))return fail();*out=p;if(error)error->clear();return true;
}
} // namespace gf
