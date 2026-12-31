#pragma once
#include "engine/gameplay/character_movement_heading.hpp"

namespace gf {
// 46510, mode 2. Add the rounding bias before the unsigned wrap.
inline u8 battle_reaction_sector(s16 body,s16 bearing){
    return u8(u16(s32(bearing)+32768-body+8192)>>14);
}
inline s16 battle_reaction_snap(s16 bearing,u8 sector){
    return source_heading_wrap(s32(bearing)+32768-s32(sector)*16384);
}
// Normal reaction's four-sector entry. The launch bearing is an inlet, not
// the resulting body direction. No camera, pose clock or travel is advanced.
inline bool battle_reaction_heading_begin(s16 body,s16 bearing,u16 duration,CharacterMovementTurn* out){
    if(!duration)return false;
    constexpr std::array<s16,4> spans{0,-16384,0,16384};
    const auto sector=battle_reaction_sector(body,bearing);
    const auto snapped=battle_reaction_snap(bearing,sector);
    return character_movement_turn_begin({snapped,spans[sector],0},duration,out);
}
}
