#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"

namespace gf {

struct BattleMvpAreaReceiverPoints {
    std::array<f32,3> first{},last{};
};

struct BattleMvpAreaReceiverShape {
    std::array<f64,3> first{},axis{},middle{};
    f64 length_squared=0,radius=0,broad_radius=0;

    bool broad_overlap(const std::array<f32,3>& centre,f32 radius_of_area)const{
        f64 squared=0;
        for(unsigned i=0;i<3;++i){
            const f64 d=centre[i]-middle[i];squared+=d*d;
        }
        const f64 reach=broad_radius+radius_of_area;
        return squared<=reach*reach;
    }
    bool overlaps(const std::array<f32,3>& centre,f32 radius_of_area)const{
        if(!broad_overlap(centre,radius_of_area))return false;
        std::array<f64,3> d{};
        f64 dot=0;
        for(unsigned i=0;i<3;++i){
            d[i]=centre[i]-first[i];dot+=d[i]*axis[i];
        }
        const f64 t=length_squared?std::clamp(dot/length_squared,0.,1.):0.;
        f64 squared=0;
        for(unsigned i=0;i<3;++i){
            const f64 delta=d[i]-t*axis[i];squared+=delta*delta;
        }
        const f64 reach=radius+radius_of_area;
        return squared<=reach*reach;
    }
    // A moving sphere against this visit's posed sphere. Tangency counts;
    // presentation padding is not part of the narrow query.
    bool sphere_entry(const std::array<f32,3>& start,const std::array<f32,3>& delta,f32 moving_radius,f32* entry)const{
        if(length_squared||!entry)return false;
        const f64 reach=radius+moving_radius;
        f64 a=0,b=0,c=-reach*reach;
        for(unsigned i=0;i<3;++i){
            const f64 d=start[i]-first[i],v=delta[i];
            a+=v*v;b+=v*d;c+=d*d;
        }
        if(c<=0){*entry=0;return true;}
        if(a<=0||b>=0)return false;
        const f64 discriminant=b*b-a*c;
        if(discriminant<0)return false;
        const f64 first_touch=c/(-b+std::sqrt(discriminant));
        if(first_touch>1)return false;
        *entry=f32(first_touch);return true;
    }
};

inline std::optional<BattleMvpAreaReceiverShape> battle_mvp_area_receiver_shape(
    const BorgAreaReceiver& spec,const BattleMvpAreaReceiverPoints& points,f32 scale=1.f){
    if(!borg_area_receiver_valid(spec))return {};
    BattleMvpAreaReceiverShape shape;
    const bool capsule=spec.kind==BorgAreaReceiverKind::Capsule;
    if(scale!=1.f&&(capsule||!std::isfinite(scale)||scale<.05f||scale>16.f))return {};
    const auto finite=[](f32 n){return std::isfinite(n)&&std::abs(n)<=1'000'000.f;};
    for(unsigned i=0;i<3;++i){
        if(!finite(points.first[i])||(capsule&&!finite(points.last[i])))return {};
        shape.first[i]=points.first[i];
        if(capsule)shape.axis[i]=f64(points.last[i])-shape.first[i];
        shape.middle[i]=shape.first[i]+shape.axis[i]*.5;
        shape.length_squared+=shape.axis[i]*shape.axis[i];
    }
    if(capsule&&!shape.length_squared)return {};
    shape.radius=f32(spec.radius*scale);
    shape.broad_radius=shape.radius+spec.broad_padding+.5*std::sqrt(shape.length_squared);
    return shape;
}
} // namespace gf
