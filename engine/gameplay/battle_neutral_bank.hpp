#pragma once
#include "engine/gameplay/battle_reaction_playback.hpp"
#include "engine/gameplay/battle_area_amount.hpp"

namespace gf {
// GFNR1: fixed setting/rank experiment. The two sides have independent
// credit/defense rows. HP and Force cells are selected from live mirrors.
struct BattleNeutralRates {
    f32 setting=0,rank=0;
    std::array<f32,32> hp{},force{};
    BattleAreaAmountBank select(u16 current,u16 cap,u16 pool,u16 maximum)const{
        return {setting,rank,hp,force,current,cap,pool,maximum};
    }
};
struct BattleNeutralBank {
    u16 model=0,peer=0;
    s16 wear=0,impact=0,sound=0;
    u8 middle=0,selector=0,primary=0,secondary=0;
    std::array<u8,2> feet{};
    std::array<f32,2> matchup{};
    std::array<BattleNeutralRates,4> rates{};
    std::array<f32,64> tiers{};
    CharacterMovementProfile movement;
    BattleReactionBank reaction;
    std::optional<f32> against(u16 other)const{
        if(other==model)return matchup[0];
        if(other==peer)return matchup[1];
        return {};
    }
};
inline bool battle_neutral_bank_load(ByteView bytes,ByteView model,const CharacterPoseRig& rig,
                                     const CharacterMotionBank& local,const BorgNeutralChain& action,
                                     BattleNeutralBank* out,std::string* error){
    constexpr unsigned prefix=2996;
    auto fail=[&](){if(error)*error="neutral response: invalid GFNR1 bank, rig or common motion";return false;};
    if(!out||!bytes.data||bytes.size<=prefix||bytes.size>(1u<<20)||bytes.be32(0)!=0x47464e52||
       bytes.be32(4)!=1||bytes.be32(8)!=action.motion.model_hash||!action.valid()||
       character_program_model_hash({bytes.data,prefix-4})!=bytes.be32(prefix-4))return fail();
    ByteView common_bytes{bytes.data+prefix,bytes.size-prefix};
    CharacterMotionBank common;
    if(character_program_model_hash(common_bytes)!=bytes.be32(12)||
       !character_motion_bank_load(common_bytes,&common,error))return fail();
    BattleNeutralBank next;
    next.model=bytes.be16(16);next.peer=bytes.be16(18);
    next.wear=s16(bytes.be16(20));next.impact=s16(bytes.be16(22));next.sound=s16(bytes.be16(24));
    next.middle=bytes.data[26];next.feet={bytes.data[27],bytes.data[28]};
    next.selector=bytes.data[29];next.primary=bytes.data[30];next.secondary=bytes.data[31];
    const auto n=rig.binding.bones.size();
    if(next.model>4095||next.peer>4095||next.model==next.peer||next.wear<=0||next.impact<=0||
       next.sound<0||next.middle>=n||next.feet[0]>=n||next.feet[1]>=n||next.feet[0]==next.feet[1]||
       next.selector!=46||next.primary||next.secondary!=62)return fail();
    next.movement=action.movement;
    for(unsigned i=0;i<3;++i)next.movement.limits[i]=bytes.bef32(32+4*i);
    if(!character_movement_profile_valid(next.movement)||next.movement.limits[2]>=0)return fail();
    unsigned cursor=44;
    auto factor=[&](f32& v){
        v=bytes.bef32(cursor);cursor+=4;
        return battle_area_amount_detail::factor(v);
    };
    for(auto& v:next.matchup)if(!factor(v))return fail();
    for(auto& r:next.rates){
        if(!factor(r.setting)||!factor(r.rank))return fail();
        for(auto& v:r.hp)if(!factor(v))return fail();
        for(auto& v:r.force)if(!factor(v))return fail();
    }
    for(auto& v:next.tiers)if(!factor(v)||v>1)return fail();
    if(cursor!=1364)return fail();
    ByteView b{bytes.data+cursor,1628};
    auto& bank=next.reaction;
    for(unsigned i=0;i<16;++i){
        bank.ground[i]=b.bef32(4*i);bank.air[i]=b.bef32(64+4*i);
        if(!(bank.ground[i]>=0&&bank.ground[i]<=200&&bank.air[i]>0&&bank.air[i]<=200))return fail();
    }
    for(unsigned i=0;i<5;++i)
        if(!(b.bef32(128+4*i)>0&&b.bef32(128+4*i)<=1e4f)||
           b.bef32(1296+4*i)!=next.movement.dimensions[i])return fail();
    std::copy_n(b.data+148,8,bank.clear_joints.begin());
    for(auto joint:bank.clear_joints)if(joint!=255&&joint>=n)return fail();
    auto& a=bank.programs;
    a.loaded=a.control_flow=a.request_prefix_only=true;
    a.model_hash=action.motion.model_hash;a.lane_mask=3;a.default_models={0,1};
    auto descriptor=[&](u8 group,u8 choice,const u8* data){
        auto& d=a.descriptors.emplace_back();d.group=group;d.choice=choice;
        std::copy_n(data,20,d.bytes.begin());
    };
    for(unsigned i=0;i<18;++i){
        const auto* c=b.data+156+48*i;
        const auto* tail=b.data+1020+12*i;
        a.programs.push_back({u8(128+i/9),u8(i%9),{c,c+28}});
        auto& stream=a.programs.back().bytes;
        stream.insert(stream.end(),tail,tail+12);
        descriptor(c[1],c[2],c+28);
    }
    descriptor(129,17,b.data+1236);descriptor(129,18,b.data+1256);descriptor(0,0,b.data+1276);
    unsigned at=1316;
    for(u8 i=0;i<6;++i){
        const unsigned length=i<4?28:40;
        a.programs.push_back({130,i,{b.data+at,b.data+at+length}});at+=length;
        descriptor(130,i,b.data+at);at+=20;
    }
    if(at!=b.size||!bank.driver.load_common_reactions(model,rig,a,common,f32(b.bef32(144)/b.bef32(128)),error,&local))
        return fail();
    bank.ordinary_reset=true;
    *out=std::move(next);return true;
}
} // namespace gf
