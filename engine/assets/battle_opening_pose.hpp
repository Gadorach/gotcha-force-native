#pragma once
#include <optional>
#include "engine/core/types.hpp"

namespace gf {
inline constexpr u16 kBattleOpeningIdleFrameMax=599;
// Scenario choices, not a package's default orientation or a motion receipt.
struct BattleOpeningPose {
    std::optional<u16> heading{};   // unsigned turn, +Z = 0 and +X = 16384
    std::optional<u16> idle_frame{};
    bool declared()const{return heading.has_value()||idle_frame.has_value();}
    bool operator==(const BattleOpeningPose&)const=default;
};
} // namespace gf
