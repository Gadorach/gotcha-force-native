#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <string>
#include <vector>
#include "engine/core/types.hpp"
namespace gf {
enum class CharacterCollisionTable {Body,Attack};
enum class CharacterColliderShape : u8 {Sphere=0,Box=1,Capsule=2,Quad=3,Cylinder=4,FlatCapsule=5,Unknown=0xff};
struct CharacterCollisionDescriptor {
    std::array<u8,80> source{};u8 shape=0,binding1=0;u16 flags2=0,parameter4=0,field0a=0;s16 start6=0,end8=0;std::array<f32,3> local_point{};bool declared=false;
    // Typed geometry decoded from the same 80-byte record. The raw source bytes
    // and legacy scalar view remain available so existing retail paths are not
    // reinterpreted, while authored actions can consume the semantic volume.
    CharacterColliderShape geometry=CharacterColliderShape::Unknown;
    f32 radius=0, half_height=0;
    std::array<f32,3> half_size{}, capsule_half_length{};
    std::array<std::array<f32,3>,4> quad_corners{};
    f32 scalar(unsigned offset)const{return offset<=76&&!(offset&3)?ByteView{source.data(),source.size()}.bef32(offset):0.f;}
    // Source record flags (the low word is the collision group's effect mask).
    bool strikes()const{return (flags2&0x0001u)!=0;}
    bool can_be_struck()const{return (flags2&0x0002u)!=0;}
    bool pushes_units()const{return (flags2&0x0004u)!=0;}
    bool is_kept_out()const{return (flags2&0x0008u)!=0;}
    bool stands()const{return (flags2&0x0010u)!=0;}
    bool carries_units()const{return (flags2&0x0020u)!=0;}
    bool guards()const{return (flags2&0x0040u)!=0;}
    bool strikes_units()const{return (flags2&0x0080u)!=0;}
    bool is_followed()const{return (flags2&0x0200u)!=0;}
    bool can_be_aimed_at()const{return (flags2&0x0400u)!=0;}
    bool strikes_marked()const{return (flags2&0x4000u)!=0;}
    bool strikes_only_units()const{return (flags2&0x0081u)==0x0080u;}
    // The high bit of the binding byte means the volume follows the unit
    // instead of a joint.
    bool free_joint()const{return (binding1&0x80u)!=0;}
    u8 joint()const{return u8(binding1&0x7fu);}
    // -1 stays until the swing stops; below -1 leaves with the sequence.
    bool stays_until_swing_stops()const{return end8==-1;}
    bool leaves_with_sequence()const{return end8<-1;}
};
inline bool character_collision_descriptor(ByteView b,CharacterCollisionDescriptor* out,std::string* error){
    if(out)*out={};
    auto fail=[&](const char* why){if(error)*error=std::string("character collision descriptor: ")+why;return false;};
    if(!out||!b.contains(0,80)||b.size!=80)return fail("exact source record required");
    CharacterCollisionDescriptor d;d.shape=b.data[0];d.binding1=b.data[1];d.flags2=b.be16(2);d.parameter4=b.be16(4);d.start6=std::bit_cast<s16>(b.be16(6));d.end8=std::bit_cast<s16>(b.be16(8));d.field0a=b.be16(10);if(d.shape>=6)return fail("source dispatch type outside six captured handlers");
    for(unsigned i=0;i<3;++i){d.local_point[i]=b.bef32(12+4*i);if(!std::isfinite(d.local_point[i])||std::abs(d.local_point[i])>1e7f)return fail("local point numeric domain");}
    const auto number=[&](unsigned offset,const char* why,f32* value){
        const f32 v=b.bef32(offset);if(!std::isfinite(v)||std::abs(v)>1e7f){return fail(why);}*value=v;return true;
    };
    d.geometry=CharacterColliderShape(d.shape);
    switch(d.geometry){
    case CharacterColliderShape::Sphere:
        if(!number(0x18,"sphere radius domain",&d.radius))return false;
        break;
    case CharacterColliderShape::Box:
        for(unsigned i=0;i<3;++i){
            if(!number(0x18+4*i,"box half-size domain",&d.half_size[i]))return false;
        }
        break;
    case CharacterColliderShape::Capsule:
        for(unsigned i=0;i<3;++i){
            if(!number(0x18+4*i,"capsule half-length domain",&d.capsule_half_length[i]))return false;
        }
        if(!number(0x24,"capsule radius domain",&d.radius))return false;
        break;
    case CharacterColliderShape::Quad:
        if(!number(0x18,"quad radius domain",&d.radius))return false;
        for(unsigned i=0;i<4;++i)for(unsigned k=0;k<3;++k){
            if(!number(0x1c+12*i+4*k,"quad corner domain",&d.quad_corners[i][k]))return false;
        }
        break;
    case CharacterColliderShape::Cylinder:
        if(!number(0x18,"cylinder half-height domain",&d.half_height))return false;
        if(!number(0x1c,"cylinder radius domain",&d.radius))return false;
        break;
    case CharacterColliderShape::FlatCapsule:
        if(!number(0x1c,"flat capsule half-height domain",&d.half_height))return false;
        if(!number(0x24,"flat capsule radius domain",&d.radius))return false;
        break;
    default:return fail("source dispatch type outside six captured handlers");
    }
    std::copy_n(b.data,80,d.source.begin());d.declared=true;*out=d;if(error)error->clear();return true;
}
//Shared signed body-header reader. Construction binds source offsets and does
//not interpret shape geometry or copy an unrelated attack-program table.
inline bool character_collision_body_ids(ByteView bytes,std::vector<u8>* out,std::string* error){
    if(out)out->clear();
    if(!out||!bytes.contains(0,32)){if(error)*error="character collision body: header extent";return false;}
    std::vector<u8> ids;for(unsigned i=0;i<32;++i){const u8 id=bytes.data[i];if(id&0x80u)break;if(id>=32||!bytes.contains(0x20+80u*id,80)){if(error)*error="character collision body: source row extent";return false;}ids.push_back(id);}
    *out=std::move(ids);if(error)error->clear();return true;
}
//Normal character slot2:8AB30/8AC80 use signed header IDs and80-byte descriptors.
//Unused descriptors/tails remain RAW; only an explicitly requested descriptor is
//validated as a numeric shape input. No collider allocation/lifetime/actor ACK.
class CharacterCollisionBank {
public:
    bool load(ByteView bytes,std::string* error){
        *this={};auto fail=[&](const char* why){if(error)*error=std::string("character collision bank: ")+why;return false;};
        if(!bytes.data||bytes.size!=7840)return fail("exact normal slot2 extent required");
        auto list=[&](unsigned at,unsigned limit,unsigned entries,std::vector<u8>* out){for(unsigned i=0;i<limit;++i){const u8 id=bytes.data[at+i];if(id&0x80u)break;if(id>=entries)return false;out->push_back(id);}return true;};
        CharacterCollisionBank next;if(!character_collision_body_ids(bytes,&next.body_,error))return false;
        for(unsigned group=0;group<32;++group)if(!list(0xa20+4*group,4,64,&next.attacks_[group]))return fail("attack signed ID outside64 descriptors");
        std::copy_n(bytes.data,bytes.size,next.source_.begin());next.loaded_=true;*this=std::move(next);if(error)error->clear();return true;
    }
    bool ready()const{return loaded_;}std::span<const u8> body_ids()const{return body_;}std::span<const u8> attack_ids(unsigned group)const{return loaded_&&group<32?std::span<const u8>(attacks_[group]):std::span<const u8>{};}
    ByteView source_record(CharacterCollisionTable table,unsigned index)const{if(!loaded_||(table!=CharacterCollisionTable::Body&&table!=CharacterCollisionTable::Attack)||index>=(table==CharacterCollisionTable::Body?32u:64u))return {};return {source_.data()+(table==CharacterCollisionTable::Body?0x20u:0xaa0u)+80*index,80};}
    bool descriptor(CharacterCollisionTable table,unsigned index,CharacterCollisionDescriptor* out,std::string* error)const{
        return character_collision_descriptor(source_record(table,index),out,error);
    }
private:std::array<u8,7840> source_{};std::vector<u8> body_;std::array<std::vector<u8>,32> attacks_;bool loaded_=false;
};
struct ColliderGeometryProfile {std::array<u32,8> words{};bool loaded=false;f32 value(unsigned i)const{return i<8?bits_to_f32(words[i]):0.f;}};
inline constexpr ColliderGeometryProfile kColliderGeometry{{0,0x3f800000u,0x42480000u,0x3c8efa35u,0x42652ee1u,0x3fc90fdbu,0x3f060a92u,0x3c23d70au},true};
inline bool collider_geometry_profile_valid(const ColliderGeometryProfile& p){return p.loaded&&p.words==kColliderGeometry.words;}
inline bool collider_geometry_profile_load(ByteView b,ColliderGeometryProfile* out,std::string* error){
    if(out)*out={};
    auto fail=[&](){if(error)*error="collider geometry profile: extent/source operands";return false;};if(!out||!b.data||b.size!=48||b.be32(0)!=0x47464359u||b.be32(4)!=1||b.be32(8)!=48||b.be32(12))return fail();ColliderGeometryProfile p;p.loaded=true;for(unsigned i=0;i<8;++i)p.words[i]=b.be32(16+4*i);if(!collider_geometry_profile_valid(p))return fail();*out=p;if(error)error->clear();return true;
}
} // namespace gf
