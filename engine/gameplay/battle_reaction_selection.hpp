#pragma once
#include <optional>
#include "engine/gameplay/battle_reaction_counters.hpp"

namespace gf {
// Scheduled after pair processing. Supply the final fields for one active,
// unlinked survivor, with the two scene override bytes and +599 clear.
// The paired selector is resolved by content. Only class +4 == 0 and
// class +3 == 0 are covered, including the ordinary blocked reset route.
struct BattleReactionSelectionInput {
    bool ordinary_pass=false,default_block_reset=false;
    u8 class4=255,class3=255,flags1da=0,seat_bit3e5=0,scene_mask_d2=0;
    u8 subtype6fe=0,prior_flags6ff=0,prior_subtype700=0;
    u16 suppression272=0;
    f32 timer720=0,scale_b4=0;
    s16 hp1c6=0,threshold7d6=0,remaining7dc=0;
    BattleReactionCounters counters;
    // Actual contact +2A4 and the actor's +920 at selection time.
    f32 contact_y=0,reference_y=0;
    u8 selector=255,primary=255,secondary=255;
};
struct BattleReactionSelection {
    BattleReactionCounters counters;
    s16 remaining7dc=0;
    u16 suppression272=0;
    f32 timer720=0;
    u8 field6cb=0,subtype6fe=0,prior_flags6ff=0,prior_subtype700=0;
    bool reset_impact=false,reset_block=false,interrupt=false,dispatch_now=false,stop_channels=false;
    u8 selector=255,primary=255,secondary=255;
    s16 timer6b4=0,timer6b6=0;
    std::optional<u8> request680d4;
};
// 2C538..2C6D4 -> 5C290 -> 5C4A4 -> 5F00C. Stop at the
// selector writes and requests. Dispatching 5C694 requires separate
// class cleanup, animation and movement owners.
inline bool battle_reaction_select(const BattleReactionSelectionInput& in,BattleReactionSelection* out){
    if(!out||!in.ordinary_pass||in.hp1c6<=0||in.class4||in.class3||!in.seat_bit3e5||
       (in.seat_bit3e5&(in.seat_bit3e5-1))||in.seat_bit3e5>32||
       (in.flags1da!=1&&in.flags1da!=3)||!(in.scale_b4>0&&in.scale_b4<=16)||
       !std::isfinite(in.timer720)||!std::isfinite(in.counters.timer68c))return false;
    BattleReactionSelection next;
    next.counters=in.counters;next.remaining7dc=in.remaining7dc;
    next.suppression272=in.suppression272;next.timer720=in.timer720;
    next.subtype6fe=in.subtype6fe;next.prior_flags6ff=in.prior_flags6ff;
    next.prior_subtype700=in.prior_subtype700;
    // +6CB is cleared before testing HP. Both reset leaves truncate
    // the adjustment before the signed halfword store.
    auto reset=[&](s16 base){
        const auto delta=s32(f32(f32(base)*f32(.5f*f32(in.scale_b4-1.f))));
        return std::bit_cast<s16>(u16(s32(base)+delta));
    };
    auto& f=next.counters;
    const bool blocked=in.flags1da&2;
    if(blocked){
        if(in.remaining7dc>0){*out=next;return true;}
        if(!in.default_block_reset)return false;
        next.reset_block=true;next.remaining7dc=reset(in.threshold7d6);
    }else{
        if(f.impact6c6>0&&(f.flags6fd&0x82)!=0x82){
            next.request680d4=0;*out=next;return true;
        }
        next.reset_impact=true;f.impact6c6=reset(f.threshold6c4);
    }
    if(!f.flags6fd){*out=next;return true;}
    if(in.selector!=46||in.primary>=128||in.secondary>=128||
       (f.behaviour5e0&0x05000000u)==0x05000000u)return false;
    if(f.flags6fd&0x80){next.timer720=60;next.suppression272|=0x43;}
    next.prior_subtype700=in.subtype6fe;
    u8 index=0;
    if(f.flags6fd&0x40){
        if(f.timer68c>0&&in.subtype6fe==1&&(in.prior_flags6ff&0x40)){
            index=6;f.flags6fd&=u8(~0x40);
        }
    }else{
        if(!(f.flags6fd&4)){
            if(f.flags6fd&8)index=1;
            else{
                if(!std::isfinite(in.contact_y)||!std::isfinite(in.reference_y))return false;
                if(in.contact_y<in.reference_y)index=1;
            }
        }
        if(!(f.flags6fd&0x10)&&(f.flags6fd&0x20))index|=2;
    }
    if((f.flags6fd&2)||(f.behaviour5e0&0x02000040u))index|=4;
    next.subtype6fe=u8(index+1);next.prior_flags6ff=f.flags6fd;
    if(index&4)f.behaviour5e0|=0x02000000u;
    next.stop_channels=!(f.behaviour5e0&0x01000000u);
    next.interrupt=true;next.selector=in.selector;next.primary=in.primary;next.secondary=in.secondary;
    next.timer6b6=300;next.timer6b4=30;next.request680d4=blocked?0:1;
    f.behaviour5e0|=0x01000000u;
    next.dispatch_now=!(in.seat_bit3e5&in.scene_mask_d2);
    *out=next;return true;
}
} // namespace gf
