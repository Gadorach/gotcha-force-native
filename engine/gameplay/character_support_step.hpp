#pragma once
#include <cmath>
#include <optional>
#include "engine/core/types.hpp"

namespace gf {
enum class CharacterSupportStepBand {Within, Drop, Rise};
struct CharacterSupportStep {
    f32 difference=0;
    CharacterSupportStepBand band=CharacterSupportStepBand::Within;
};

// This is a dimension refresh, not a size tick or a floor query. The
// caller supplies the applied scale sampled at the beginning of its visit.
inline std::optional<f32> character_scaled_support_limit(f32 coefficient,f32 entering_scale){
    if(!std::isfinite(coefficient)||coefficient<0||coefficient>300||!std::isfinite(entering_scale)||
       entering_scale<.05f||entering_scale>16.f)return {};
    const f32 limit=f32(coefficient*entering_scale);
    return limit<=300?std::optional{limit}:std::nullopt;
}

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
