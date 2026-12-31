#pragma once
#include "engine/graphics/source_basis.hpp"

namespace gf {
struct ProjectileSlotSample {
    bool enabled60=false,present68=false;
    std::array<f32,3> position20{};
};
struct ProjectileSlotSnapshot {
    std::array<ProjectileSlotSample,6> slots{};
    u8 selection_eb=0;
    bool declared=false;
};
struct ProjectileProximityPlan {
    std::array<f32,3> position20{};
    f32 weight29c=0;
    u8 examined_mask=0,stop_slot=255;
};
// 83714 reads six type-7 scene objects independently of actor and collider
// registration. Each contribution uses the original position. A later near
// stop preserves the first weight write but discards all accumulated motion.
inline bool projectile_proximity_plan(const ProjectileSlotSnapshot& snapshot,
                                      const std::array<f32,3>& position,f32 weight,ProjectileProximityPlan* out){
    using namespace source_intersection_detail;
    if(!out||!snapshot.declared||!valid(position)||!std::isfinite(weight)||weight<0||weight>100)return false;
    ProjectileProximityPlan next;next.position20=position;next.weight29c=weight;
    Vec sum{};bool nudged=false;
    for(unsigned i=0;i<snapshot.slots.size();++i){
        const auto& slot=snapshot.slots[i];const u8 bit=u8(1u<<i);
        if(!slot.enabled60||(snapshot.selection_eb&&!(snapshot.selection_eb&bit))||!slot.present68)continue;
        if(!valid(slot.position20))return false;
        auto delta=sub(slot.position20,position);
        const f32 distance=source_basis_detail::length(delta);
        if(!std::isfinite(distance))return false;
        next.examined_mask|=bit;
        if(distance<=150.f){next.stop_slot=u8(i);*out=next;return true;}
        if(!nudged){next.weight29c=std::min(f32(weight+3.f),100.f);nudged=true;}
        if(!source_basis_detail::normalize(&delta))return false;
        const auto contribution=scale(delta,next.weight29c);
        for(unsigned j=0;j<3;++j)sum[j]+=contribution[j];
    }
    if(nudged)for(unsigned j=0;j<3;++j)next.position20[j]+=sum[j];
    if(!valid(next.position20))return false;
    *out=next;return true;
}
}
