#pragma once
#include "engine/gameplay/character_carrier_flight.hpp"
#include "engine/graphics/source_intersection.hpp"

namespace gf {
struct CarrierSphereAimLock {
    CarrierVec centre{};
    f32 radius=0;
    bool owner_present=false,owner_active=false,ordinary_owner=false,ordinary_state_blocked=false;
};
enum class CarrierLockGate:u8 {NoLock,OwnerRejected,TooClose,Retained};
enum class CarrierAimRoute:u8 {UnlockedStraight,LockedStraight,Refresh};
struct CarrierAimPlan {
    CarrierLockGate gate=CarrierLockGate::NoLock;
    CarrierAimRoute route=CarrierAimRoute::UnlockedStraight;
    u8 countdown=0;
    std::optional<f32> squared_centre_distance;
    bool ordinary_owner_callback=false;
};

// Read-only policy for the sampled sphere-lock path. The caller owns live
// target/shape lookup, clearing a shape handle without clearing its owner,
// and any scheduled steering or owner callback. No reacquisition here.
inline std::optional<CarrierAimPlan> character_carrier_sphere_aim_visit(
    const std::optional<CarrierSphereAimLock>& lock,const CarrierVec& root,
    f32 stop_distance,u8 countdown,u8 period){
    using source_intersection_detail::valid;
    if(!valid(root)||!std::isfinite(stop_distance)||stop_distance<0||stop_distance>1e7f||
       !countdown||countdown>period||period>127)return {};
    CarrierAimPlan out;
    out.countdown=countdown;
    if(!lock)return out;
    if(!lock->owner_present||!lock->owner_active||(lock->ordinary_owner&&lock->ordinary_state_blocked)){
        out.gate=CarrierLockGate::OwnerRejected;return out;
    }
    if(!valid(lock->centre)||!std::isfinite(lock->radius)||lock->radius<0||lock->radius>1e7f)return {};
    out.squared_centre_distance=source_paired_squared_distance(lock->centre,root);
    const f32 distance=f32(std::sqrt(f64(*out.squared_centre_distance)));
    const f32 clearance=f32(f64(distance)-lock->radius);
    if(clearance<=stop_distance){out.gate=CarrierLockGate::TooClose;return out;}
    out.gate=CarrierLockGate::Retained;
    if(countdown>1){out.countdown=countdown-1;out.route=CarrierAimRoute::LockedStraight;}
    else{
        out.countdown=period;out.route=CarrierAimRoute::Refresh;
        out.ordinary_owner_callback=lock->ordinary_owner;
    }
    return out;
}
}
