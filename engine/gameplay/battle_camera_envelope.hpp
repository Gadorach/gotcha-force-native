#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include "engine/core/types.hpp"

namespace gf {

// Camera only. A padded, actor-relative envelope learns larger reaches but does
// not zoom back in when the same rig tucks a wing or changes its facing.
struct BattleCameraEnvelope {
    using Point=std::array<f32,3>;
    f32 radius=0,below=0,above=0;

    bool observe(const Point& root,const Point& low,const Point& high){
        for(unsigned k=0;k<3;++k){
            if(!std::isfinite(root[k])||!std::isfinite(low[k])||!std::isfinite(high[k])||
               std::abs(root[k])>1e5f||low[k]<-1e5f||high[k]>1e5f||low[k]>high[k])return false;
        }
        const auto grow=[](f32& saved,f32 needed,f32 padding){
            if(needed>saved||!saved)saved=32.f*std::ceil((needed+padding)/32.f);
        };
        const f32 reach=std::max({root[0]-low[0],high[0]-root[0],root[2]-low[2],high[2]-root[2],0.f});
        grow(radius,reach,64.f);
        grow(below,std::max(0.f,root[1]-low[1]),48.f);
        grow(above,std::max(0.f,high[1]-root[1]),96.f);
        return true;
    }

    bool bounds(const Point& root,Point* low,Point* high)const{
        if(!radius)return false;
        *low={root[0]-radius,root[1]-below,root[2]-radius};
        *high={root[0]+radius,root[1]+above,root[2]+radius};
        return true;
    }
};

} // namespace gf
