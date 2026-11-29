#pragma once

#include <cmath>
#include "engine/core/types.hpp"

namespace gf {

// Meter timing and an explicitly authored vertical lift. No pose, collision,
// source actor selector, or automatic attack is implied by this capability.
struct BorgFlyToggle {
    u16 capacity=0,refill=0,handoff=0,burn=0;
    u8 windup=0,recovery=0;
    f32 lift=0;
};

inline bool borg_fly_toggle_valid(const BorgFlyToggle& p){
    return p.capacity&&p.capacity<=10000&&p.refill&&p.refill<=p.capacity&&
        p.handoff&&p.handoff<=p.capacity&&p.burn&&p.burn<=p.capacity&&
        p.windup&&p.windup<=60&&p.recovery&&p.recovery<=120&&
        std::isfinite(p.lift)&&p.lift>=.5f&&p.lift<=8.f;
}

} // namespace gf
