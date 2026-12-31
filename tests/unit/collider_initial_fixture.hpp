#pragma once
#include "engine/gameplay/collider_initial_shape.hpp"
#include "tests/unit/collider_plane_fixture.hpp"

namespace collider_initial_fixture {
inline gf::ColliderInitialShapeProfile profile(){
    using namespace gf;std::array<u8,208> bytes{};
    const std::array<u32,12> keys{0x47464353,1,208,0,0x8003a4b8,0x8003a8fc,0x8003b170,0x8003c3d8,0x8008a65c,0x8008aa40,0x8008a2bc,0x80089aec};
    for(unsigned i=0;i<keys.size();++i)store_be32(bytes.data()+4*i,keys[i]);
    const auto p=collider_plane_fixture::profile();for(unsigned i=0;i<8;++i)store_be32(bytes.data()+48+4*i,p.words[i]);
    const std::array<f32,24> corners{1,1,-1,1,1,1,-1,1,-1,-1,1,1,1,-1,-1,1,-1,1,-1,-1,-1,-1,-1,1};
    for(unsigned i=0;i<24;++i)store_be_f32(bytes.data()+80+4*i,corners[i]);
    const std::array<u8,24> faces{0,2,3,1,1,3,7,5,2,6,7,3,4,5,7,6,6,2,0,4,5,4,0,1};
    std::copy(faces.begin(),faces.end(),bytes.begin()+176);store_be32(bytes.data()+200,1);
    ColliderInitialShapeProfile out;std::string error;
    if(!out.load({bytes.data(),bytes.size()},&error))throw std::runtime_error(error);
    return out;
}
}
