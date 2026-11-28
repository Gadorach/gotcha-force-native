#pragma once
#include "engine/assets/battle_ground_ik.hpp"
#include "engine/assets/battle_ground_world.hpp"

namespace battle_ground_pose_operands {
inline gf::BattleGroundWorldProfile world_profile(){
    return {{0,0x3f800000,0x38c90fdb,0x41a00000,0x3f4ccccd,0x40000000,0x3e000000,0x40400000,0x3e800000,
             0x3f7fbe77,0x3f800000,0xbf800000},true};
}
inline gf::BattleGroundIkProfile ik_profile(){
    return {0x2edbe6fe,{0,0,1,2,0,3,4,5,0},{120,121,122},
            {0x80045fc8,0x80046090,0x80046158,0x80046220,0x800462e4,0x800463ac},true};
}
} // namespace battle_ground_pose_operands
