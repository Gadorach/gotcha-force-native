#pragma once
#include "engine/gameplay/collider_attack_quad.hpp"

namespace gf {
struct ColliderQuadContact {
    enum class Route:u8 {Miss,Face,Edge};
    Route route=Route::Miss;
    u8 index=0;
    ColliderAttackQuadFields::Vec point{};
};

// Ordinary narrow phase only, after relationship and broad tests. 30490
// swaps the shape-3 attack behind the receiver for both categories 24 and 26.
// The flags-1 attack excludes the directional (+2 & 0x40) variant.
class ColliderQuadPair {
    using Vec=ColliderAttackQuadFields::Vec;
    using Segment=collider_segment_detail::Segment;
public:
    // 3A2B8 adjusts the scratch vertices, then rebuilds both normals.
    // The registered geometry, its history and broad centre stay untouched.
    bool prepare(const ColliderAttackQuadFields& quad,u16 flags2,const Vec& displacement1cc){
        using namespace collider_segment_detail;
        ready_=false;
        if(flags2!=1||!valid_radius(quad.radius88)||!valid(displacement1cc)||
           quad.vertices[2]!=quad.vertices[4]||quad.vertices[1]!=quad.vertices[5])return false;
        radius_=quad.radius88;
        for(unsigned i=0;i<6;++i){
            if(!valid(quad.vertices[i]))return false;
            vertices_[i]=add(displacement1cc,quad.vertices[i]);
            if(!valid(vertices_[i]))return false;
        }
        for(unsigned i=0;i<2;++i){
            const auto* v=vertices_.data()+3*i;
            normals_[i]=cross(sub(v[1],v[0]),sub(v[2],v[1]));
            if(!source_basis_detail::normalize(&normals_[i]))return false;
        }
        ready_=true;return true;
    }

    // 30C30: inclusive face slab; only the perimeter uses strict distance.
    // 3A0C8 leaves the sphere centre unchanged.
    bool sphere(const Vec& center,f32 radius,ColliderQuadContact* out)const{
        using namespace collider_segment_detail;
        if(out)*out={};
        if(!ready_||!out||!valid(center)||!valid_radius(radius))return false;
        for(u8 i=0;i<2;++i){
            const auto& normal=normals_[i];
            const f32 height=source_paired_dot(sub(center,vertices_[2]),normal);
            if(std::abs(height)>f32(radius+radius_))continue;
            const auto point=sub(center,scale(normal,height));
            bool inside=false;
            if(!contains(i,point,&inside))return false;
            if(inside)return face(i,point,height,out);
        }
        f32 best=80000;
        Vec nearest{};u8 index=0;
        for(u8 i=0;i<4;++i){
            const auto& a=vertices_[order[i]];const auto& b=vertices_[order[i+1]];
            auto axis=sub(b,a);
            if(!source_basis_detail::normalize(&axis))return false;
            const bool past=source_paired_dot(sub(center,b),axis)>0;
            const f32 along=source_paired_dot(sub(center,a),axis);
            if(past&&along<0)return true;
            const auto candidate=along<0?a:past?b:add(a,scale(axis,along));
            if(!valid(candidate))return false;
            const f32 distance=length(sub(center,candidate));
            if(distance<best){best=distance;nearest=candidate;index=i;}
        }
        if(best==80000||best>=f32(radius+radius_))return true;
        return edge(index,nearest,center,out);
    }

    // 31F30. 3A260 translates only the two capsule endpoints. Keep the
    // original directions and normals for the later 38C00 projections.
    bool capsule(Segment body,f32 radius,const Vec& displacement1cc,ColliderQuadContact* out)const{
        using namespace collider_segment_detail;
        if(out)*out={};
        if(!ready_||!out||!valid_segment(body)||!valid_radius(radius)||!valid(displacement1cc))return false;
        body.start=add(displacement1cc,body.start);body.end=add(displacement1cc,body.end);
        if(!valid_segment(body))return false;
        for(u8 i=0;i<2;++i){
            SourceSegmentPlaneHit plane;
            if(!source_segment_plane(body.start,body.end,normals_[i],vertices_[2],&plane))return false;
            if(!plane.side)continue;
            bool inside=false;
            if(!contains(i,plane.point,&inside))return false;
            if(inside)return face(i,plane.point,source_paired_dot(sub(body.start,vertices_[2]),normals_[i]),out);
        }
        f32 best=f32(radius+radius_);
        Vec nearest{},other{};u8 index=0;
        for(u8 i=0;i<4;++i){
            Segment side;Vec a{},b{};bool nudged=false;
            if(!segment(vertices_[order[i]],vertices_[order[i+1]],&side)||
               !closest_directed(side,body,&a,&b,&nudged))return false;
            const f32 distance=f32(std::sqrt(f64(source_paired_squared_distance(b,a))));
            if(distance<best){best=distance;nearest=a;other=b;index=i;}
        }
        if(best>=f32(radius+radius_))return true;
        return edge(index,nearest,other,out);
    }
private:
    bool contains(u8 i,const Vec& point,bool* inside)const{
        const auto* v=vertices_.data()+3*i;
        return source_triangle_contains(point,{v[0],v[1],v[2]},normals_[i],inside);
    }
    bool face(u8 i,const Vec& point,f32 height,ColliderQuadContact* out)const{
        using namespace collider_segment_detail;
        const auto hit=add(point,scale(normals_[i],height>=0?radius_:-radius_));
        if(!valid(hit))return false;
        *out={ColliderQuadContact::Route::Face,i,hit};return true;
    }
    bool edge(u8 i,const Vec& point,const Vec& toward,ColliderQuadContact* out)const{
        using namespace collider_segment_detail;
        auto direction=sub(toward,point);
        if(dot(direction,direction)>0&&!source_basis_detail::normalize(&direction))return false;
        const auto hit=add(point,scale(direction,radius_));
        if(!valid(hit))return false;
        *out={ColliderQuadContact::Route::Edge,i,hit};return true;
    }
    static constexpr std::array<u8,5> order{0,1,3,2,0};
    std::array<Vec,6> vertices_{};
    std::array<Vec,2> normals_{};
    f32 radius_=0;
    bool ready_=false;
};
} // namespace gf
