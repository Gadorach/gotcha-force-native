#pragma once
#include "engine/graphics/camera.hpp"
#include "engine/graphics/lighting.hpp"
namespace gf {
// Mode 2, identity texture SRT. The first active infinite light determines
// the S row. Its direction and the normal use the same camera rotation.
struct ViewHighlight {
    std::array<f32,3> row{};
    bool lit=false;
    bool operator==(const ViewHighlight&)const=default;

    static ViewHighlight prepare(const SceneLighting* lights,const Camera::Basis& basis){
        ViewHighlight result;
        if(!lights)return result;
        for(const auto& light:lights->lights){
            if((light.flags&32u)||(light.flags&3u)!=1)continue;
            f32 axis[3];
            for(unsigned k=0;k<3;++k)axis[k]=light.interest[k]-light.position[k];
            if(!lighting_detail::normalize(axis))axis[2]=1;
            result.row={lighting_detail::dot(basis.right,axis),lighting_detail::dot(basis.up,axis),
                        -lighting_detail::dot(basis.forward,axis)-1.f};
            if(!lighting_detail::normalize(result.row.data()))return {};
            for(auto& value:result.row)value*=-.5f;
            result.lit=true;
            break;
        }
        return result;
    }

    bool coordinates(const f32 normal[3],const Camera::Basis& basis,f32 uv[2])const{
        // No directional light: GX halves the constant STQ=(1,1,0).
        if(!lit){uv[0]=uv[1]=.5f;return true;}
        f32 n[]={lighting_detail::dot(basis.right,normal),lighting_detail::dot(basis.up,normal),
                 -lighting_detail::dot(basis.forward,normal)};
        if(!lighting_detail::normalize(n))return false;
        uv[0]=.5f+lighting_detail::dot(row.data(),n);
        uv[1]=0; // the identity matrix's second row has zero X scale and offset
        return true;
    }
};

// Original8023EED0 normalizes the normal through the view-normal palette;
//8023EBE8 applies the reflection post matrix. Identity TObj subset only.
inline bool view_normal_reflection_uv(const f32 normal[3],const Camera::Basis& basis,f32 out[2]){
    if(!normal||!out)return false;
    f64 length=0;for(unsigned i=0;i<3;++i){if(!std::isfinite(normal[i])||!std::isfinite(basis.right[i])||!std::isfinite(basis.up[i]))return false;length+=f64(normal[i])*normal[i];}
    if(!std::isfinite(length)||length<1e-24)return false;
    length=std::sqrt(length);f64 x=0,y=0;
    for(unsigned i=0;i<3;++i){x+=normal[i]/length*basis.right[i];y+=normal[i]/length*basis.up[i];}
    const f32 u=f32(.5*x+.5),v=f32(-.5*y+.5);
    if(!std::isfinite(u)||!std::isfinite(v))return false;
    out[0]=u;out[1]=v;return true;
}
inline bool view_normal_reflection_uv(const f32 normal[3],const Camera& camera,f32 out[2]){
    Camera::Basis basis;return camera.basis(&basis)&&view_normal_reflection_uv(normal,basis,out);
}
} // namespace gf
