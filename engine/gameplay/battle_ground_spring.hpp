#pragma once
#include <cmath>
#include <optional>
#include "engine/core/types.hpp"

namespace gf {
// Pose-only math. The caller owns the first-world feet, surface queries,
// eligibility and velocity lifetime; this cannot change actor grounding.
struct BattleGroundSpringContacts {
    std::optional<f32> lift;
    void accept(f32 candidate){
        if(!lift||candidate<*lift)lift=candidate;
    }
};
struct BattleGroundSpringStep {
    f32 lift=0,velocity=0,adjusted_y=0;
};
inline bool battle_ground_spring_step(const BattleGroundSpringContacts& contacts,
                                      f32 prior_velocity,f32 first_y,f32 scale,f32 max_drop,
                                      f32 rejected_drop_factor,f32 inertia,f32 gain,
                                      BattleGroundSpringStep* out){
    if(!out||!std::isfinite(scale)||scale<=0||!std::isfinite(max_drop)||max_drop<0||
       !std::isfinite(prior_velocity)||!std::isfinite(first_y)||
       !std::isfinite(rejected_drop_factor)||!std::isfinite(inertia)||!std::isfinite(gain))return false;
    f32 lift=contacts.lift.value_or(0);
    if(!std::isfinite(lift))return false;
    if(lift< -max_drop)lift=-f32(max_drop*rejected_drop_factor);
    const f32 normalized=f32(lift/scale);
    const f32 fused=std::fma(inertia,prior_velocity,normalized);
    const f32 velocity=f32(fused*gain);
    const f32 adjusted=f32(first_y+velocity);
    if(!std::isfinite(velocity)||!std::isfinite(adjusted))return false;
    *out={lift,velocity,adjusted};
    return true;
}
} // namespace gf
