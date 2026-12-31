#pragma once
#include "engine/gameplay/stage_projectile_segment.hpp"
#include "tests/unit/challenge_battle_spawn_fixture.hpp"

namespace projectile_grid_fixture {
inline std::vector<gf::u8> grid(gf::f32 y,bool wall=false){
    using namespace gf;
    using challenge_battle_spawn_fixture::p32;
    std::vector<u8> b(108);
    p32(b,0,0x53544948);p32(b,4,u32(b.size()));p32(b,8,500);p32(b,12,500);p32(b,16,1);p32(b,20,1);
    p32(b,32,32);p32(b,36,44);p32(b,40,36);p32(b,44,0);p32(b,48,0xffffffffu);
    const f32 fields[]={0,y,0,0,y,500,500,y,0,0,1,0,-y};
    const f32 wall_fields[]={y,0,0,y,500,0,y,0,500,1,0,0,-y};
    for(unsigned i=0;i<13;++i)p32(b,56+i*4,f32_to_bits(wall?wall_fields[i]:fields[i]));
    return b;
}
}
