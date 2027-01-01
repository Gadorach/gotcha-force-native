#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/core/source_heading.hpp"
#include "engine/gameplay/source_byte_rng.hpp"
#include "engine/graphics/affine.hpp"
#include "engine/graphics/source_basis.hpp"

namespace gf {
// Capsule boost_ring (placed piece) with GG4E08 type 8, row-zero axes,
// random roll and group-24 lifetime. No clocks or RNG in viewport draws.
struct BattleStrikeRing {
    static constexpr u8 queue_mask=0x44;
    static constexpr unsigned capacity=8; // native cosmetic budget
    u32 generation=0;
    u8 owner=0;
    std::optional<u8> move; // no action owns an ordinary air dash
    u16 age=0,end=0;
    Mat4 basis{};
    bool visible()const{return generation&&age<=end;}
    void advance(){
        // 934D4 still publishes the end keys. 935CC hides on the next
        // visit and 935E0 releases the allocation one visit after that.
        if(generation&&++age>end+1)*this={};
    }
    bool start(u8 seat,u32 source,std::optional<u8> action,const BorgStrikeRing& spec,const Mat4& joint,
               s16 heading,SourceByteRngState& rng){
        if(generation||!source||!spec.valid()||!mat4_affine_bounded(joint))return false;
        // 92FD0: origin at the joint, forward from travel yaw, up from
        // joint column one. Preserve the three incoming column lengths.
        using namespace source_basis_detail;
        Vec forward{},scale{};
        source_heading_xz(heading,&forward[0],&forward[2]);
        for(unsigned i=0;i<3;++i){
            scale[i]=length(column(joint,i));
            if(!(scale[i]>0))return false;
        }
        const auto position=column(joint,3);
        auto placed=mat4_translation(position.data());
        bool built=false;
        if(!source_basis_detail::basis(5,forward,column(joint,1),bits_to_f32(0x2edbe6feu),&placed,&built)||!built)
            return false;
        placed=mat4_multiply(placed,mat4_scale(scale.data()));
        const auto roll=source_heading_wrap((source_byte_rng_step(rng)&31)<<11);
        basis=mat4_multiply(placed,mat4_rotation_z(f32(roll)*bits_to_f32(0x38c90fdbu)));
        owner=seat;generation=source;move=action;age=0;end=spec.art.keys.back().age;
        return true;
    }
};
} // namespace gf
