#pragma once
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/gameplay/battle_camera_follow.hpp"
#include "engine/gameplay/battle_target_anchor.hpp"
#include "engine/gameplay/source_byte_rng.hpp"
#include "engine/graphics/camera.hpp"

namespace gf {
// Ordinary, unrolled two-body shots only. Coordinate and dimension
// observations belong to a single visit, never to a retained model.
struct BattleDuelFrame {
    using Point=std::array<f32,3>;
    Point root{},other{},aim{};
    BorgCameraBody body{},peer{};
    f32 scale=1,peer_scale=1;
    s16 heading=0;
    BorgMeleeTargetId target{};
    u32 action_born=0;
    bool valid()const{
        return body.valid()&&peer.valid()&&target.seat<6&&target.generation&&target.shape&&
            scale>0&&scale<=100&&peer_scale>0&&peer_scale<=100&&
            source_intersection_detail::valid(root)&&source_intersection_detail::valid(other)&&
            source_intersection_detail::valid(aim);
    }
};

class BattleDuelCamera {
    using Point=BattleDuelFrame::Point;
    BorgMeleeTargetId target_{};
    u32 action_born_=0;
    u16 left_=0;
    s16 yaw_=0;
    Point offset_{};
    std::optional<Camera> active_,selected_;

    // 800105B4 uses the previous published view with both samples at
    // the new focus height. The screen edges are inclusive; depth is open.
    static bool seen(const Camera& camera,Point point,f32 height){
        point[1]=height;
        f32 x,y,scale;
        return camera.project(point.data(),&x,&y,&scale)&&scale>camera.near_plane/camera.far_plane&&
            x>=0&&x<=640&&y>=0&&y<=448;
    }
    static Point focus(const BattleDuelFrame& in){
        const auto half=source_intersection_detail::scale(source_intersection_detail::sub(in.aim,in.root),.5f);
        return {in.root[0]+half[0],std::fma(.7f,in.body.height*in.scale,in.root[1]),in.root[2]+half[2]};
    }
    bool place(const BorgDuelCamera& shot,const BattleDuelFrame& in){
        // 8000D990: horizontal root separation fits the two widths.
        // The vertical fit comes only from the requesting actor's height.
        const auto gap=source_intersection_detail::sub(in.root,in.other);
        const f32 separation=std::sqrt(f32(gap[0]*gap[0]+gap[2]*gap[2]));
        const f32 width=std::fma(1.5f,(in.peer.width*in.peer_scale)*.5f,
                                 std::fma(1.5f,(in.body.width*in.scale)*.5f,separation));
        const f32 horizontal=2.f*((width*.5f)/.8693f);
        const f32 vertical=2.f*((1.5f*(in.body.height*in.scale))/.8693f);
        const f32 radius=std::max(horizontal,vertical)*(1.f/std::fma(.5f,in.scale-1.f,1.f));
        // 8000DF28 fixes the horizontal direction on the first ready
        // visit. Later visits rotate it by zero for this row family.
        auto dir=source_intersection_detail::scale(source_intersection_detail::sub(in.aim,in.root),.5f);
        dir[1]=0;
        if(source_intersection_detail::dot(dir,dir)<=1e-5f*1e-5f)
            source_heading_xz(in.heading,&dir[0],&dir[2]);
        const auto s=source_angle_sin(yaw_),c=source_angle_cos(yaw_);
        Point ray{std::fma(c,dir[0],s*dir[2]),0,std::fma(c,dir[2],-s*dir[0])};
        ray[1]=std::sqrt(source_intersection_detail::dot(ray,ray))*source_angle_tan(shot.pitch);
        if(!battle_camera_follow_detail::normalize(ray))return false;
        offset_=source_intersection_detail::scale(ray,radius);
        return source_intersection_detail::valid(offset_);
    }
    void end(){left_=0;active_.reset();}
public:
    const std::optional<Camera>& selected()const{return selected_;}
    BorgMeleeTargetId target()const{return target_;}
    u16 remaining()const{return left_;}
    void release(){selected_=active_;end();}
    // 80029464 selects a view slot before 80029530 visits the cameras.
    // A newly prepared slot first appears next tick. On normal release
    // 8000D46C skips matrix publication, leaving one final old view.
    void visit(const BorgDuelCamera& shot,const BattleDuelFrame& in,bool request,SourceByteRngState& rng){
        selected_.reset();
        if(!shot.valid()||!in.valid()){end();return;}
        if(request){
            end();
            const auto pick=source_byte_rng_step(rng);
            yaw_=shot.yaw(pick,source_byte_rng_step(rng));
            target_=in.target;action_born_=in.action_born;left_=shot.ticks;
        }
        if(!left_||target_!=in.target||action_born_!=in.action_born){end();return;}
        selected_=active_;
        --left_; // 8000D694 also charges visits spent waiting for range.
        if(!left_){end();return;}
        if(!active_){
            if(borg_melee_distance(in.root,in.aim)>shot.reach*(in.body.width*in.scale))return;
            if(!place(shot,in)){end();return;}
        }
        const auto at=focus(in);
        if(active_&&(!seen(*active_,in.root,at[1])||!seen(*active_,in.aim,at[1]))){end();return;}
        Camera next;
        next.viewport_width=640;next.viewport_height=448;next.projection_aspect=4.f/3.f;
        next.fov_y_degrees=41;next.near_plane=10;next.far_plane=40000;
        for(unsigned k=0;k<3;++k){
            next.target[k]=at[k];
            const auto desired=at[k]+offset_[k];
            next.eye[k]=active_?std::fma(4.f,active_->eye[k],desired)/5.f:desired;
        }
        if(!next.basis(nullptr)){end();return;}
        if(active_)selected_=next;
        active_=next;
    }
};
} // namespace gf
