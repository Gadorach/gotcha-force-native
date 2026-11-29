#pragma once
#include "engine/gameplay/battle_pair_targeting.hpp"
#include "engine/gameplay/character_carrier_visit.hpp"
#include "engine/gameplay/collider_swept_pair.hpp"
#include "engine/gameplay/native_placement_shape.hpp"

namespace gf {
struct CarrierReceiverPublication {
    CarrierShapeHandle shape;
    bool relation_allowed=false;
    std::optional<NativePlacementGeometry> geometry;
};
struct CarrierSweepHit {
    CarrierShapeHandle shape;
    CarrierVec point{};
    CarrierContactShift correction;
};
struct CarrierSweepSelection {
    NativePlacementGeometry swept;
    u32 broad_mask=0,narrow_mask=0;
    std::optional<CarrierSweepHit> hit;
};

namespace carrier_sweep_detail {
inline std::optional<collider_segment_detail::Segment> segment(const CarrierVec& start,const CarrierVec& end){
    using namespace source_intersection_detail;
    if(!valid(start)||!valid(end)||start==end)return {};
    const auto delta=sub(end,start),reverse=sub(start,end);
    const auto normal=character_carrier_normalize(delta),negative=character_carrier_normalize(reverse);
    if(!normal||!negative)return {};
    return collider_segment_detail::Segment{start,end,delta,reverse,normal->direction,negative->direction};
}
}

// Source-shaped nearest ranking and root correction over a native linear
// broad publication. Only frozen sphere/nonparallel capsule operands in
// caller order; no lock lookup, stage arbitration, HP, contact history or
// recipient lease authority. An unsupported eligible pair refuses instead
// of becoming a geometric miss or silently choosing another receiver.
inline std::optional<CarrierSweepSelection> character_authored_carrier_sweep(
    const CarrierVec& start,const CarrierVec& end,f32 core,std::span<const CarrierReceiverPublication> receivers,
    const BattlePairProfile& profile){
    using namespace collider_segment_detail;
    constexpr unsigned maximum=32;
    if(!battle_pair_profile_valid(profile)||!valid_radius(core)||core<=0||receivers.size()>maximum)return {};
    const auto sweep=carrier_sweep_detail::segment(start,end);
    if(!sweep)return {};
    CarrierSweepSelection out;
    out.swept=native_placement_geometry(start,end,core,0);
    BattlePairFields attack;
    attack.declared=true;attack.position=out.swept.centre;attack.radius=out.swept.broad_radius;
    std::array<BattlePairScoredSlot,maximum> scores{};
    std::array<CarrierVec,maximum> points{};
    unsigned count=0;
    for(unsigned i=0;i<receivers.size();++i){
        const auto& candidate=receivers[i];
        if(!candidate.shape.valid())return {};
        for(unsigned j=0;j<i;++j)if(receivers[j].shape==candidate.shape)return {};
        if(!candidate.relation_allowed)continue;
        if(!candidate.geometry)return {};
        const auto& g=*candidate.geometry;
        if(!valid(g.centre)||!valid_radius(g.radius)||!valid_radius(g.broad_radius)||g.broad_radius<g.radius||
           (g.kind!=NativePlacementShapeKind::Sphere&&g.kind!=NativePlacementShapeKind::Capsule))return {};
        BattlePairFields receiver;
        receiver.declared=true;receiver.position=g.centre;receiver.radius=g.broad_radius;
        bool broad=false;
        if(!battle_pair_sphere_overlap(attack,receiver,profile,&broad,nullptr))return {};
        if(!broad)continue;
        out.broad_mask|=u32(1)<<i;
        PairPoint pair;
        if(g.kind==NativePlacementShapeKind::Sphere){
            if(!sphere_pair(*sweep,core,g.centre,g.radius,&pair))return {};
        }else{
            const auto axis=carrier_sweep_detail::segment(g.endpoints[0],g.endpoints[1]);
            if(!axis||!capsule_pair(*sweep,core,*axis,g.radius,&pair))return {};
        }
        if(!pair.hit)continue;
        out.narrow_mask|=u32(1)<<i;
        scores[count++]={u8(i),battle_pair_swept_score(g.centre,start)};
        points[i]=pair.point;
    }
    std::optional<u8> winner;
    if(!battle_pair_nearest_scored(std::span(scores).first(count),profile.initial_best_squared,&winner))return {};
    if(winner){
        const auto& point=points[*winner];
        out.hit=CarrierSweepHit{receivers[*winner].shape,point,
            character_carrier_contact_shift(point,out.swept.endpoints[1],end,out.swept.centre)};
    }
    return out;
}
}
