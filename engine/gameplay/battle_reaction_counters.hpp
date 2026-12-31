#pragma once
#include <bit>
#include <cmath>
#include "engine/core/types.hpp"

namespace gf {
struct BattleReactionCounters {
    s16 restore6be=0,remaining6c2=0,threshold6c4=0,impact6c6=0,progress6c8=0;
    u8 tier6ca=0,flags6fd=0,inhibit7de=0;
    u32 behaviour5e0=0;
    f32 timer684=0,timer688=0,timer68c=0;
};
struct BattleReactionCounterPlan {
    BattleReactionCounters fields;
    s32 row2_impact=0,receiver_threshold=0;
    bool visited=false,reduced6c6=false,reset6c2=false;
};
// 2E3C4 and 2F304..2F444, ordinary unbuffed fighters. The impact
// adjustment truncates before addition. Wear and tier charge are independent.
inline bool battle_reaction_counters(s16 hp_after,f32 carrier_c4,f32 receiver_b4,u16 impact,u8 wear,u8 charge,
    const BattleReactionCounters& in,BattleReactionCounterPlan* out){
    if(!out||hp_after<0)return false;
    BattleReactionCounterPlan next;next.fields=in;
    if(!hp_after){*out=next;return true;}
    auto& f=next.fields;
    if(!std::isfinite(carrier_c4)||carrier_c4<=0||carrier_c4>16||!std::isfinite(receiver_b4)||receiver_b4<=0||receiver_b4>16||
       f.restore6be<=0||f.remaining6c2<0||f.threshold6c4<0||f.progress6c8<0||f.progress6c8>=100||f.tier6ca>63)return false;
    next.visited=true;
    const auto adjusted=[](s32 value,f32 scale){
        return value+s32(f32(f32(value)*f32(.5f*f32(scale-1.f))));
    };
    next.row2_impact=adjusted(impact,carrier_c4);
    next.receiver_threshold=adjusted(f.threshold6c4,receiver_b4);
    if(!f.inhibit7de&&(!(f.behaviour5e0&0x01000000u)||next.receiver_threshold<=next.row2_impact)){
        f.impact6c6=std::bit_cast<s16>(u16(s32(f.impact6c6)-next.row2_impact));
        next.reduced6c6=true;
    }
    f.timer684=f.timer688=f.timer68c=60;
    if(!(f.flags6fd&0x80u)){
        f.remaining6c2=s16(f.remaining6c2-wear);
        if(f.remaining6c2<=0){
            f.remaining6c2=f.restore6be;f.progress6c8=0;f.tier6ca=0;f.flags6fd|=0xa6u;
            next.reset6c2=true;
        }
    }
    f.progress6c8=s16(f.progress6c8+charge);
    if(f.progress6c8>=100){f.progress6c8=0;if(f.tier6ca<63)++f.tier6ca;}
    *out=next;return true;
}
} // namespace gf
