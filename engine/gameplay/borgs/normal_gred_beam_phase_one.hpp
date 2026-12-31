#pragma once
#include "engine/gameplay/borgs/normal_gred_beam_flight.hpp"
#include "engine/gameplay/projectile_proximity.hpp"
#include "engine/gameplay/stage_projectile_segment.hpp"

namespace gf {
using GRedBeamSlotSample=ProjectileSlotSample;
using GRedBeamSlotSnapshot=ProjectileSlotSnapshot;
using GRedBeamProximityPlan=ProjectileProximityPlan;
inline bool normal_gred_beam_proximity_plan(NormalGRedNeutralBSource source,const GRedBeamSlotSnapshot& snapshot,
                                            const std::array<f32,3>& position,f32 weight,GRedBeamProximityPlan* out){
    return source.reviewed()&&projectile_proximity_plan(snapshot,position,weight,out);
}

struct GRedBeamPhaseOneInputs {
    GRedBeamFlightSample flight;
    GRedBeamSlotSnapshot slots;
    std::array<f32,3> previous2c{};
    f32 weight29c=0;
    s16 lifetime1c=0;
    u8 flags1d9=0;
    bool null_target_c8=false,previous_declared=false;
};
struct GRedBeamPhaseOnePlan {
    GRedBeamFlightSample flight;
    GRedBeamProximityPlan proximity;
    StageProjectileSegment stage;
    GRedBeamActivePlan active;
    bool stage_visited=false,bounds_visited=false;
};
// Detached untargeted phase-1 proposal, AFTER the separate credit guard.
// The null-C8 aim visit does not change motion; skip modifier/scale tails
// and all callbacks. Previous +2C and slot fields must be declared.
inline bool normal_gred_beam_phase_one_plan(NormalGRedNeutralBSource source,const GRedBeamPhaseOneInputs& in,
                                            const std::array<const StihGrid*,3>& grids,const StageProjectileBounds& bounds,
                                            GRedBeamPhaseOnePlan* out,std::string* error){
    using S=GRedBeamStopSample;
    auto fail=[&](const char* why){if(error)*error=std::string("G-Red beam phase one: ")+why;return false;};
    if(!out||!in.previous_declared||!source_intersection_detail::valid(in.previous2c)||
       in.lifetime1c<0||in.lifetime1c>300)return fail("declared previous position and lifetime required");
    GRedBeamPhaseOnePlan next;
    if(!normal_gred_beam_flight_prefix(source,in.null_target_c8,in.flight,&next.flight)||
       !normal_gred_beam_proximity_plan(source,in.slots,next.flight.position20,in.weight29c,&next.proximity))
        return fail("untargeted motion or six-slot snapshot refused");
    next.flight.position20=next.proximity.position20;
    GRedBeamActiveInputs gates{in.lifetime1c,in.flags1d9};
    gates.proximity=next.proximity.stop_slot<6?S::Stop:S::Clear;
    if(gates.proximity==S::Clear&&!(in.flags1d9&0xa2u)){
        if(!stage_projectile_segment(grids,bounds.horizontal,next.flight.position20,in.previous2c,&next.stage,error))return false;
        next.stage_visited=true;
        gates.stage=next.stage.surface.grid_code?S::Stop:S::Clear;
        if(gates.stage==S::Stop){
            next.flight.position20=next.stage.position;
            next.flight.distance180=gred_beam_flight_detail::distance(next.flight.position20,next.flight.origin174);
        }else{
            bool outside=false;
            if(!stage_projectile_outside(bounds,next.flight.position20,&outside))return fail("stage bounds unavailable");
            next.bounds_visited=true;gates.bounds=outside?S::Stop:S::Clear;
        }
    }
    if(!gred_beam_flight_detail::valid(next.flight)||!normal_gred_beam_active_plan(source,gates,&next.active))
        return fail("numeric result or branch order refused");
    *out=next;if(error)error->clear();return true;
}
}
