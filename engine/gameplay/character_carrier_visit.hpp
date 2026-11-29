#pragma once
#include "engine/gameplay/character_carrier_aim.hpp"
#include "engine/gameplay/character_carrier_steering.hpp"

namespace gf {
struct CarrierShapeHandle {
    u8 recipient=255,shape=255;
    bool operator==(const CarrierShapeHandle&)const=default;
    bool valid()const{return recipient!=255&&shape!=255;}
};
struct AuthoredCarrierFlight {
    f32 launch_speed=0,max_speed=0,gain=0,stop_clearance=0,turn_degrees=0;
    u16 life=0;
    u8 refresh_period=0;
};
struct CarrierFlightState {
    CarrierVec root{},velocity{};
    f32 speed=0;
    u16 remaining=0;
    u8 countdown=0;
    std::optional<CarrierShapeHandle> shape_lock;
};
struct CarrierLaunchLock {
    CarrierShapeHandle shape;
    CarrierVec cached_centre{};
};
struct CarrierAimPublication {
    CarrierShapeHandle shape;
    CarrierSphereAimLock sphere;
};
struct CarrierPoweredStep {
    CarrierFlightState next;
    CarrierAimPlan aim;
    std::optional<f32> turn_radians;
};

inline bool character_authored_carrier_valid(const AuthoredCarrierFlight& p){
    return p.launch_speed>0&&p.launch_speed<=p.max_speed&&bool(character_carrier_ramp(p.launch_speed,p.max_speed,p.gain))&&
           std::isfinite(p.stop_clearance)&&p.stop_clearance>=0&&p.stop_clearance<=1e7f&&
           std::isfinite(p.turn_degrees)&&p.turn_degrees>=0&&p.turn_degrees<=180&&p.life&&
           p.refresh_period&&p.refresh_period<=127;
}

// This is a composed authored path, using approximate normalization. Lookup,
// socket freshness, stock, world/object admission and publication are owned
// by the caller. A successful birth does not run a powered visit.
inline std::optional<CarrierFlightState> character_authored_carrier_birth_at(
    const AuthoredCarrierFlight& p,const CarrierVec& root,
    const CarrierVec& fallback_axis,const std::optional<CarrierLaunchLock>& lock){
    using namespace source_intersection_detail;
    if(!character_authored_carrier_valid(p)||!valid(root))return {};
    auto direction=fallback_axis;
    if(lock){
        if(!lock->shape.valid()||!valid(lock->cached_centre))return {};
        const auto aimed=character_carrier_normalize(sub(lock->cached_centre,root));
        if(!aimed)return {};
        direction=aimed->direction;
    }
    const auto normalized=character_carrier_normalize(direction);
    if(!normalized)return {};
    return CarrierFlightState{root,character_carrier_velocity(normalized->direction,p.launch_speed),
                              p.launch_speed,p.life,p.refresh_period,lock?std::optional{lock->shape}:std::nullopt};
}

inline std::optional<CarrierFlightState> character_authored_carrier_birth(
    const AuthoredCarrierFlight& p,const CarrierJointMatrix& socket,const CarrierVec& local,
    const CarrierVec& fallback_axis,const std::optional<CarrierLaunchLock>& lock){
    if(!source_intersection_detail::valid(local)||
       std::ranges::any_of(socket,[](f32 x){return !std::isfinite(x)||std::abs(x)>1e7f;}))return {};
    return character_authored_carrier_birth_at(p,character_carrier_socket_point(socket,local),fallback_axis,lock);
}

// The held shape must have an explicit publication for this visit. An absent
// or different publication refuses the step; a declared rejection clears the
// shape. Later lookups do not reseed a cleared shape. This does not own the
// owner pointer, receiver admission, lifetime retirement or stage queries.
inline std::optional<CarrierPoweredStep> character_authored_carrier_step(
    const AuthoredCarrierFlight& p,const CarrierFlightState& state,const std::optional<CarrierAimPublication>& publication){
    using namespace source_intersection_detail;
    if(!character_authored_carrier_valid(p)||!state.remaining||state.remaining>p.life||
       !(state.speed>0)||state.speed>p.max_speed)return {};
    std::optional<CarrierSphereAimLock> inlet;
    if(state.shape_lock){
        if(!state.shape_lock->valid()||!publication||publication->shape!=*state.shape_lock)return {};
        inlet=publication->sphere;
    }
    const auto speed=character_carrier_ramp(state.speed,p.max_speed,p.gain);
    const auto old=character_carrier_normalize(state.velocity);
    const auto aim=character_carrier_sphere_aim_visit(inlet,state.root,p.stop_clearance,state.countdown,p.refresh_period);
    if(!speed||!old||!aim)return {};
    const auto ramped=character_carrier_velocity(old->direction,*speed);
    const auto straight=character_carrier_normalize(ramped);
    if(!straight)return {};
    CarrierPoweredStep out{state,*aim,{}};
    auto& next=out.next;
    next.speed=*speed;next.countdown=aim->countdown;
    if(aim->gate!=CarrierLockGate::Retained)next.shape_lock.reset();
    next.velocity=character_carrier_velocity(straight->direction,*speed);
    if(aim->route==CarrierAimRoute::Refresh){
        const auto heading=character_carrier_normalize(next.velocity);
        const auto delta=sub(inlet->centre,state.root);
        const auto length=f32(std::sqrt(f64(character_carrier_norm_square(delta))));
        if(!heading)return {};
        const auto turn_input=character_carrier_steering_inputs(heading->direction,delta,length);
        if(!turn_input)return {};
        const auto turn=character_carrier_turn(heading->direction,turn_input->axis,turn_input->cosine,p.turn_degrees);
        if(!turn)return {};
        const auto final=character_carrier_normalize(turn->direction);
        if(!final)return {};
        out.turn_radians=turn->radians;
        next.velocity=character_carrier_velocity(final->direction,*speed);
    }
    next.root=character_carrier_endpoint(state.root,next.velocity);
    if(!valid(next.root)||next.root==state.root)return {};
    --next.remaining;
    return out;
}
}
