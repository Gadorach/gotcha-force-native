#pragma once
#include <optional>
#include <span>
#include "engine/core/source_heading.hpp"
#include "engine/gameplay/projectile_proximity.hpp"
#include "engine/gameplay/stage_projectile_segment.hpp"

namespace gf {
// Type 10, zero launch offset angle, ordinary (flags=1) rows only.
// The owner of the child pool supplies the joint at the event, then one
// visit per scheduled callback. No allegiance or target selection here.
struct BorgSlashSpec {
    u8 record=0,fade_record=0;
    s16 joint=0,contact_group=0,lifetime=0;
    std::array<f32,3> offset{};
    f32 speed=0,delta=0;
    std::array<f32,3> scale{};
    s16 roll=0;
    u16 flags=0;
    s16 sound=-1;
};
struct BorgSlashSource {
    s16 model=0,heading=0;
    u8 team=0;
    f32 scale=0,collision_scale=0;
};
enum class BorgSlashAllocation:u8 {Unobserved,Failed,Bound};
struct BorgSlashVisit {
    s16 owner_model=0;
    s8 owner_phase=0;
    u8 scene51=0,modifiers_b1=0;
    bool declared=false;
    BorgSlashAllocation allocation=BorgSlashAllocation::Unobserved;
    ProjectileSlotSnapshot slots;
    StageProjectileBounds bounds;
    std::array<const StihGrid*,3> grids{};
};
struct BorgSlashRequests {
    bool retire_contacts=false,release=false,stage_impact=false;
    std::optional<u8> select_record;
    std::optional<f32> replace_alpha;
};
enum class BorgSlashPhase:u8 {Initialize,Active,Retire,Release,Free};
class BorgProjectedSlash {
    using Vec=std::array<f32,3>;
public:
    bool spawn(const BorgSlashSpec& row,const BorgSlashSource& owner,std::span<const Mat4> joints){
        if(phase_!=BorgSlashPhase::Free||row.joint<0||unsigned(row.joint)>=joints.size()||
           row.contact_group<=0||row.contact_group>=32||row.lifetime<=0||row.flags!=1||row.sound!=-1||
           !source_intersection_detail::valid(row.offset)||!positive(row.speed)||!std::isfinite(row.delta)||
           row.delta>0||row.delta< -1e4f||!positive(owner.scale)||!positive(owner.collision_scale)||owner.team>=128)return false;
        for(auto s:row.scale)if(!positive(s))return false;
        const auto& joint=joints[row.joint];
        for(auto x:joint.m)if(!source_basis_detail::number(x))return false;
        if(joint.m[12]||joint.m[13]||joint.m[14]||joint.m[15]!=1)return false;
        BorgProjectedSlash next;
        next.spec_=row;next.source_=owner;
        mat4_transform_point(joint,row.offset.data(),next.position_.data());
        next.velocity_=source_basis_detail::column(joint,2);
        auto direction=next.velocity_;
        if(!source_basis_detail::normalize(&direction))return false;
        const auto vertical=direction[1];direction[1]=0;
        s16 pitch;
        if(!source_heading_s16(vertical,source_basis_detail::length(direction),&pitch))return false;
        next.pitch_=source_heading_wrap(-pitch);
        next.scale_=source_intersection_detail::scale(row.scale,owner.scale);
        if(!next.valid())return false;
        next.phase_=BorgSlashPhase::Initialize;*this=next;return true;
    }
    // 84000 can change the phase BEFORE dispatch. Only supply an allocation
    // outcome on a visit that actually reaches 8AC80.
    bool needs_contact(const BorgSlashVisit& in)const{
        return phase_==BorgSlashPhase::Initialize&&in.declared&&in.owner_phase<2&&in.owner_model==source_.model;
    }
    bool visit(const BorgSlashVisit& in,BorgSlashRequests* out,std::string* error){
        if(out)*out={};
        if(!out||phase_==BorgSlashPhase::Free||!in.declared||
           (needs_contact(in)?(in.allocation!=BorgSlashAllocation::Bound&&in.allocation!=BorgSlashAllocation::Failed):
                              in.allocation!=BorgSlashAllocation::Unobserved))return false;
        auto next=*this;BorgSlashRequests requests;
        if(!next.step(in,requests,error)||!next.valid())return false;
        *this=next;*out=requests;return true;
    }
    BorgSlashPhase phase()const{return phase_;}
    bool fading()const{return fading_;}
    bool visible()const{return phase_==BorgSlashPhase::Active;}
    s16 contact_group()const{return spec_.contact_group;}
    f32 collision_scale()const{return source_.collision_scale;}
    u8 record()const{return fading_?spec_.fade_record:spec_.record;}
    u8 selector()const{return selector_;}
    // Keep the original owner selector distinct from the local versus view.
    // The scene override is sampled on record selection, including fade entry.
    u8 viewer_material(u8 team)const{return force_zero_||team==source_.team?0:1;}
    s16 remaining()const{return remaining_;}
    f32 alpha()const{return alpha_;}
    f32 speed()const{return speed_;}
    const Vec& position()const{return position_;}
    const Vec& velocity()const{return velocity_;}
    const Vec& scale()const{return scale_;}
    // 47F60 flags 30. Additional Z/Y in 9A634 remain zero for these rows.
    // The class-4 contact also references this matrix, even on stage stop.
    Mat4 frame()const{
        const f32 radians=bits_to_f32(0x38c90fdbu);
        auto m=mat4_multiply(mat4_translation(position_.data()),mat4_rotation_y(source_.heading*radians));
        m=mat4_multiply(m,mat4_rotation_x(pitch_*radians));
        m=mat4_multiply(m,mat4_rotation_z(spec_.roll*radians));
        return mat4_multiply(m,mat4_scale(scale_.data()));
    }
private:
    static bool positive(f32 x){return x>0&&x<=1e4f;}
    bool valid()const{
        return source_intersection_detail::valid(position_)&&source_intersection_detail::valid(velocity_)&&
               source_intersection_detail::valid(scale_)&&scale_[0]>0&&scale_[1]>0&&scale_[2]>0;
    }
    bool step(const BorgSlashVisit& in,BorgSlashRequests& out,std::string* error){
        using Phase=BorgSlashPhase;
        if(phase_<Phase::Retire&&(in.owner_phase>=2||in.owner_model!=source_.model)){
            phase_=Phase::Retire;fading_=false;out.retire_contacts=true;
        }
        if(phase_==Phase::Retire){phase_=Phase::Release;out.retire_contacts=true;return true;}
        if(phase_==Phase::Release){phase_=Phase::Free;out.release=true;return true;}
        const auto select=[&](){
            force_zero_=in.scene51==3;
            selector_=force_zero_?0:source_.team;out.select_record=record();
        };
        const auto previous=position_; // 8991C/89A28 before the callback
        if(phase_==Phase::Initialize){
            if(in.allocation==BorgSlashAllocation::Failed){phase_=Phase::Retire;return true;}
            if(!source_basis_detail::normalize(&velocity_))return false;
            speed_=spec_.speed;velocity_=source_intersection_detail::scale(velocity_,speed_);
            remaining_=spec_.lifetime;phase_=Phase::Active;select();
        }
        if(in.owner_phase!=1){phase_=Phase::Retire;out.retire_contacts=true;return true;}
        bool outside;
        if(!stage_projectile_outside(in.bounds,position_,&outside))return false;
        if(outside){phase_=Phase::Retire;out.retire_contacts=true;return true;}
        const auto move=[&](){for(unsigned k=0;k<3;++k)position_[k]+=velocity_[k];};
        if(fading_){
            move();
            for(unsigned k=0;k<3;++k)scale_[k]+=growth_[k];
            alpha_=std::max(0.f,alpha_-.1f);out.replace_alpha=alpha_;
            if(!--remaining_){phase_=Phase::Retire;fading_=false;}
            return true;
        }
        if(in.modifiers_b1&15)return false; // 833EC/83524 modified paths unqualified
        if(!--remaining_){
            out.retire_contacts=true;fading_=true;remaining_=10;alpha_=1;select();
        }
        // The expiry visit still executes the movement and stage tail. When
        // speed reaches zero the old vector survives for the subsequent fade.
        if(speed_>0){
            speed_=std::max(0.f,speed_+spec_.delta);
            if(speed_>0){
                if(!source_basis_detail::normalize(&velocity_))return false;
                velocity_=source_intersection_detail::scale(velocity_,speed_);move();
            }
        }
        growth_=source_intersection_detail::scale(scale_,.025f);
        ProjectileProximityPlan proximity;
        if(!projectile_proximity_plan(in.slots,position_,weight_,&proximity))return false;
        position_=proximity.position20;weight_=proximity.weight29c;
        if(proximity.stop_slot<6){phase_=Phase::Retire;out.retire_contacts=true;return true;}
        StageProjectileSegment contact;
        if(!stage_projectile_segment(in.grids,in.bounds.horizontal,position_,previous,&contact,error))return false;
        if(contact.surface.grid_code){
            position_=contact.position;out.stage_impact=true;phase_=Phase::Retire;
            // 9A51C hides now. 9A5D8 requests contact removal next visit.
        }
        return true;
    }
    BorgSlashSpec spec_;
    BorgSlashSource source_;
    BorgSlashPhase phase_=BorgSlashPhase::Free;
    Vec position_{},velocity_{},scale_{},growth_{};
    f32 speed_=0,weight_=0,alpha_=1;
    s16 pitch_=0,remaining_=0;
    u8 selector_=0;
    bool fading_=false,force_zero_=false;
};
}
