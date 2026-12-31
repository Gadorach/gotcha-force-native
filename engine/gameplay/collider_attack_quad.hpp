#pragma once
#include "engine/gameplay/collider_attack_sphere.hpp"

namespace gf {
// Shape 3: two independently oriented triangles. +88 is scaled by
// the carrier's C0; it does not inherit the drawing matrix's scale.
struct ColliderAttackQuadFields {
    using Vec=std::array<f32,3>;
    Vec center64{},previous70{},previous104{};
    std::array<Vec,6> vertices{};
    std::array<Vec,2> normals{},previous_normals{};
    f32 radius88=0,broad_radius7c=0;
};

// 8AC80 non-repeating child contact, start 0/end -1 only. The caller
// supplies the live +114 matrix, secondary owner and shared counter state.
class ColliderAttackQuad {
public:
    bool bind(const CharacterCollisionDescriptor& d,u16 reaction_flags,u8 repeat){
        *this={};
        if(!d.declared||d.shape!=3||d.flags2!=1||d.binding1||d.parameter4>255||
           d.start6||d.end8!=-1||repeat||!source_intersection_detail::valid(d.local_point))return false;
        descriptor_=d;count_=(reaction_flags&0x20)==0;
        return true;
    }
    bool visit(const ColliderGeometryProfile& profile,const ColliderPlaneLifecycleOwnerFields& owner,
               const CollisionRegistrationPeerFields& peer,const Mat4& frame,f32 c0,
               ColliderAttackCounters* counters,ColliderAttackVisit* out,std::string* error){
        using Op=ColliderPlaneLifecycleOperation;
        if(out)*out={};
        const auto& r=owner.registration;
        if(!descriptor_.declared||!out||!counters||!owner.lifecycle_declared||!r.present||!r.declared||!r.kind83)return false;
        if(owner.retire1d8||!r.active00){*this={};out->operation=Op::RetirementRequired;return true;}
        auto next=*this;
        auto effects=*counters;
        ColliderAttackVisit result;
        if(phase_==2){
            result.operation=Op::Hold;
            if(!owner.freeze281)next.phase_=1;
        }else{
            if(!next.build(frame,c0))return false;
            if(!phase_)effects.initialize(count_);
            result.operation=phase_?Op::Update:Op::Initialize;
            next.phase_=owner.freeze281?2:1;
        }
        if(!collider_frame_degenerate(profile,frame,&result.degenerate))return false;
        if(!result.degenerate){
            CollisionRegistrationInput input;
            input.owner=r;input.peer=peer;input.descriptor_flags2=descriptor_.flags2;
            input.presence_declared=input.descriptor_declared=true;
            if(!collision_registration_plan(input,&result.membership,error))return false;
        }
        *this=next;*counters=effects;*out=result;return true;
    }
    const ColliderAttackQuadFields* shape()const{return phase_?&shape_:nullptr;}
    u16 reaction_index()const{return descriptor_.parameter4;}
private:
    // 3BD88 / 3C080. Refuse partial normals: the original early returns
    // retain other fields which this complete-geometry path cannot publish.
    bool build(const Mat4& frame,f32 c0){
        using namespace source_intersection_detail;
        const auto& d=descriptor_;
        const f32 radius=d.scalar(24);
        if(!collider_plane_detail::matrix(frame)||!(c0>=0&&c0<=1e4f)||!(radius>=0&&radius<=1e7f))return false;
        auto& q=shape_;
        const auto save=[&](){q.previous70=q.center64;q.previous_normals=q.normals;q.previous104=q.vertices[2];};
        if(phase_)save();
        q.center64=collider_plane_detail::point(frame,d.local_point);
        if(!valid(q.center64))return false;
        q.radius88=f32(radius*c0);
        std::array<Vec,4> points;
        f32 maximum=0;
        for(unsigned j=0;j<4;++j){
            auto local=d.local_point;
            for(unsigned k=0;k<3;++k)local[k]+=d.scalar(28+12*j+4*k);
            if(!valid(local))return false;
            points[j]=collider_plane_detail::point(frame,local);
            if(!valid(points[j]))return false;
            maximum=std::max(maximum,source_paired_squared_distance(q.center64,points[j]));
        }
        const f32 travel=phase_?f32(std::sqrt(f64(source_paired_squared_distance(q.center64,q.previous70)))):0;
        q.broad_radius7c=f32(q.radius88+f32(f32(std::sqrt(f64(maximum)))+travel));
        if(!collider_plane_detail::number(q.broad_radius7c))return false;
        q.vertices={points[1],points[3],points[0],points[2],points[0],points[3]};
        for(unsigned j=0;j<2;++j){
            const auto* v=q.vertices.data()+3*j;
            q.normals[j]=cross(sub(v[1],v[0]),sub(v[2],v[1]));
            if(!source_basis_detail::normalize(&q.normals[j]))return false;
        }
        if(!phase_)save();
        return true;
    }
    CharacterCollisionDescriptor descriptor_;
    ColliderAttackQuadFields shape_;
    bool count_=false;
    u8 phase_=0;
};
}
