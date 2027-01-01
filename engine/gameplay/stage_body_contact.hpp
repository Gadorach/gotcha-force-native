#pragma once
// Capsule bd0c600: arena/push/{stage_contact,pushed_sphere}.rs.
// Copyright (c) 2026 Umihara Data Architects, MIT: third_party/capsule/LICENSE.
#include <algorithm>
#include "engine/gameplay/solid_displacement_apply.hpp"
#include "engine/gameplay/stage_segment_query.hpp"

namespace gf {
struct StageBodySphere {
    std::array<f32,3> last{},centre{};
    f32 radius=0;
};
struct StageBodyContact {
    std::array<f32,3> movement{};
    unsigned wall_pushes=0;
    f32 press=0;
    bool wall=false,ceiling=false;
};
namespace stage_body_detail {
using namespace source_intersection_detail;
inline Vec add(const Vec& a,const Vec& b){return {a[0]+b[0],a[1]+b[1],a[2]+b[2]};}
inline Vec normal(const StihTriangle& face){return {face.plane[0],face.plane[1],face.plane[2]};}
inline bool inside(const Vec& v,f32 limit){return std::abs(v[0])<limit&&std::abs(v[2])<limit;}

// A sphere's centre includes earlier pushes, including earlier edges
// of the same triangle. Keep the preceding centre fixed throughout.
struct PushedSphere {
    StageBodySphere sphere;
    StageBodyContact& contact;
    SolidDisplacementActor& owner;
    Vec original;
    PushedSphere(const StageBodySphere& part,StageBodyContact& result,SolidDisplacementActor& actor)
        :sphere(part),contact(result),owner(actor),original(part.centre){
        sphere.centre=add(original,owner.accumulated1cc);
    }
    bool move(const Vec& by,bool ceiling,bool crossing=false){
        if(!solid_displacement_detail::apply(owner,by))return false;
        sphere.centre=add(original,owner.accumulated1cc);
        contact.movement=add(contact.movement,by);
        if(!valid(sphere.centre)||!valid(contact.movement))return false;
        if(ceiling){
            contact.ceiling=true;
            contact.press=std::max(contact.press,-by[1]);
        }else{
            contact.wall=true;
            if(!crossing)++contact.wall_pushes;
        }
        return true;
    }
    bool leave(const StihTriangle& face,bool ceiling){
        const auto n=normal(face);
        const auto& vertices=face.vertices;
        if(!ceiling&&source_paired_dot(sub(sphere.last,vertices[0]),n)<0)return true;
        const auto delta=sub(sphere.centre,vertices[0]);
        const auto distance=source_paired_dot(delta,n);
        if(distance<0||distance>sphere.radius)return true;
        bool contained=false;
        if(!source_triangle_contains(sphere.centre,vertices,n,&contained))return false;
        if(contained){
            // 80035E58 projects onto the plane before adding the radius.
            const auto square=dot(n,n);
            if(!(square>0))return false;
            const auto on_plane=add(sphere.centre,scale(n,-dot(delta,n)/square));
            return move(sub(add(on_plane,scale(n,sphere.radius)),sphere.centre),ceiling);
        }
        const f32 reach=sphere.radius*sphere.radius;
        for(unsigned i=0;i<3;++i){
            const auto& from=vertices[i];const auto& to=vertices[(i+1)%3];
            const auto side=sub(to,from);
            const auto square=dot(side,side);
            if(!(square>0))return false;
            const auto nearest=add(from,scale(side,dot(sub(sphere.centre,from),side)/square));
            if(!valid(nearest))return false;
            if(source_paired_squared_distance(nearest,sphere.centre)>reach)continue;
            // Beyond either end only this edge's first corner is tested.
            const auto point=source_paired_dot(sub(nearest,from),sub(nearest,to))<0?nearest:from;
            const auto away=sub(sphere.centre,point);
            const f32 d2=source_paired_dot(away,away);
            if(d2>reach)continue;
            const auto offset=d2>0?scale(away,sphere.radius/std::sqrt(d2)):Vec{};
            if(!move(sub(add(point,offset),sphere.centre),ceiling))return false;
        }
        return true;
    }
    bool pieces(const StihGrid& grid,bool ceiling){
        // GG4E08 small spheres: integer cell coordinate and half-cell
        // threshold. Repeated references in different cells are significant.
        const auto first=[](f32 value,s32 origin,unsigned count){
            const auto d=s32(value-f32(origin));
            if(value<f32(origin)||unsigned(d/500)>=count)return count;
            return unsigned(std::max(0,d/500-(d%500<250)));
        };
        const auto x0=first(sphere.centre[0],grid.minimum_x(),grid.cells_x());
        const auto z0=first(sphere.centre[2],grid.minimum_z(),grid.cells_z());
        if(x0>=grid.cells_x()||z0>=grid.cells_z())return false;
        for(unsigned x=x0;x<std::min(grid.cells_x(),x0+2);++x)
            for(unsigned z=z0;z<std::min(grid.cells_z(),z0+2);++z)
                for(const auto index:grid.cell(x,z))
                    if(!leave(grid.triangles()[index],ceiling))return false;
        return true;
    }
};
} // namespace stage_body_detail

// Ordinary unit-scale STIH walls, ceilings and the 8003ED44 crossing
// test. The caller owns foot filtering and the final floor correction.
inline bool stage_body_contact(const std::array<const StihGrid*,3>& grids,const StageRayParameters& bounds,
                               f32 limit,const StageBodySphere& sphere,StageBodyContact* out,
                               SolidDisplacementActor* owner=nullptr){
    using namespace stage_body_detail;
    if(!out||!stage_ray_parameters_valid(bounds)||!(limit>=1&&limit<=100000)||
       !(sphere.radius>=.01f&&sphere.radius<250)||!valid(sphere.centre)||!valid(sphere.last))return false;
    for(const auto* grid:grids)
        if(!grid||!grid->loaded()||grid->cell_size_x()!=500||grid->cell_size_z()!=500)return false;
    StageBodyContact result;
    auto actor=owner?*owner:SolidDisplacementActor{};
    if(actor.links1dc||!valid(actor.position)||!valid(actor.accumulated1cc))return false;
    PushedSphere pushed{sphere,result,actor};
    if(!valid(pushed.sphere.centre))return false;
    if(!inside(pushed.sphere.centre,limit)){*out=result;return true;}
    if(!pushed.pieces(*grids[1],false)||!pushed.pieces(*grids[2],true))return false;
    const auto& now=pushed.sphere.centre;
    if(now!=sphere.last&&inside(now,limit)&&inside(sphere.last,limit)){
        StageAllSegmentHit crossing;
        if(!stage_all_segment_query(grids,bounds,sphere.last,now,&crossing,nullptr)||
           crossing.nearest.excluded_bounds)return false;
        if(crossing.grid_code==2||crossing.grid_code==3){
            const auto n=normal(grids[crossing.grid_code-1]->triangles()[crossing.nearest.triangle]);
            const auto back=sub(add(crossing.nearest.point,scale(n,sphere.radius)),now);
            if(source_paired_dot(n,back)>=0&&!pushed.move(back,crossing.grid_code==3,true))return false;
        }
    }
    if(owner)*owner=actor;
    *out=result;return true;
}
} // namespace gf
