#pragma once
#include <cmath>
#include "engine/core/types.hpp"

namespace gf {
enum class CharacterSupportStepBand {Within, Drop, Rise};
struct CharacterSupportStep {
    f32 difference=0;
    CharacterSupportStepBand band=CharacterSupportStepBand::Within;
};

// The strict binary32 comparison shared by the static ground step and
// ordinary correction. The caller chooses the source-owned reference Y.
// This does not choose a floor, mutate support or admit a movement state.
inline bool character_support_step(f32 floor,f32 reference_y,f32 max_step,CharacterSupportStep* out){
    if(!out||!std::isfinite(floor)||!std::isfinite(reference_y)||!std::isfinite(max_step)||max_step<0)return false;
    const f32 difference=f32(floor-reference_y);
    if(!std::isfinite(difference))return false;
    const auto band=difference< -max_step?CharacterSupportStepBand::Drop:
        difference>max_step?CharacterSupportStepBand::Rise:CharacterSupportStepBand::Within;
    *out={difference,band};
    return true;
}
} // namespace gf
