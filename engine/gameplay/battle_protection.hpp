#pragma once
#include "engine/core/types.hpp"

namespace gf {
// 80055BE8, before the actor's handler. A zero timer on entry does
// not by itself release a separately installed suppression mask.
inline void battle_protection_visit(f32& timer720,u16& status272,f32 delta){
    if(timer720>0){
        timer720=f32(timer720-delta);
        if(timer720<=0){timer720=0;status272=0;}
    }
}

// Ordinary flag-2 receiving path (8008A2BC, L417C) and the live
// opponent selector in 80080F88. Aim and secondary lists stay separate.
inline bool battle_ordinary_protected(f32 timer720,u16 status272){
    return timer720>0||(status272&2u);
}
} // namespace gf
