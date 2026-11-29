#pragma once
#include "engine/gameplay/character_movement_heading.hpp"

namespace gf {
// Normal reaction's four-sector entry. The launch bearing is an inlet, not
// the resulting body direction. No camera, pose clock or travel is advanced.
inline bool battle_reaction_heading_begin(s16 body,s16 bearing,u16 duration,CharacterMovementTurn* out){
    if(!duration)return false;
    constexpr std::array<s16,4> spans{0,-16384,0,16384};
    const auto relative=source_heading_wrap(s32(bearing)+32768-body);
    const auto sector=u16(s32(relative)+8192)>>14;
    const auto snapped=source_heading_wrap(s32(body)+relative-sector*16384);
    return character_movement_turn_begin({snapped,spans[sector],0},duration,out);
}
}
