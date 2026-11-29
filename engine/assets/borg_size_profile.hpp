#pragma once
#include <array>
#include <cmath>
#include "engine/core/types.hpp"

namespace gf {
struct BorgSizeProfile {
    std::array<f32,32> scales{};
    u8 minimum=0,maximum=0,base=0;
    bool exclude_growth=false,exclude_shrink=false;
};

inline bool borg_size_profile_valid(const BorgSizeProfile& profile){
    if(profile.minimum>profile.base||profile.base>profile.maximum||profile.maximum>=profile.scales.size())
        return false;
    for(unsigned i=profile.minimum;i<=profile.maximum;++i)
        if(!std::isfinite(profile.scales[i])||profile.scales[i]<.05f||profile.scales[i]>16.f)return false;
    return true;
}
} // namespace gf
