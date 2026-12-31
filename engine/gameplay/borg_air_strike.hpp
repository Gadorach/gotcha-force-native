#pragma once
#include "engine/gameplay/borg_shot_aim.hpp"
#include "engine/gameplay/battle_target_anchor.hpp"
#include "engine/gameplay/character_movement_motion.hpp"

namespace gf {
// Unit-rate upright adapter. The upper program clock and the number
// of movement visits are independent during both alignment and flight.
struct BorgAirStrikeState {
    enum class Phase:u8 {Align,Approach,Strike};
    using Point=BorgJointAimState::Point;
    Phase phase=Phase::Align;
    u16 remaining=0;
    BorgJointAimState aim{};
    Point glide{};
    f32 planar=0,vertical=0;
    bool near=false;

    void begin(const BorgAirStrike& spec){
        *this={};remaining=spec.aim_ticks;
    }
    u16 next_frame(const BorgAirStrike& spec,u16 blend,u16 frame)const{
        // 80149318 visits only a blending clip. 80149484 holds on
        // the positive upper mark once the transition has completed.
        if(phase==Phase::Align&&frame>=blend)return frame;
        if(phase==Phase::Approach&&frame>=spec.hold)return frame;
        return frame+1;
    }
    bool steer(const BorgAirStrike& spec,const Point& root,const Point* joint,const Point* target,bool turn){
        const s16 previous=aim.yaw;
        if(!aim.advance({spec.joint,spec.turn,1},true,root,joint,target))return false;
        if(!turn)aim.yaw=previous;
        return true;
    }
    std::optional<Point> travel(const BorgAirStrike& spec,f32 range,u16 next,const Point& root,
                                const CharacterMovementCeiling& ceiling){
        if(phase==Phase::Align){
            for(auto& component:glide)component*=spec.glide;
            return Point{root[0]+glide[0],root[1]+glide[1],root[2]+glide[2]};
        }
        // 80149484 travels along the desired bearing (+5AC). After the
        // approach, 801495BC uses the last turned heading (+5AE).
        const bool approach=phase==Phase::Approach;
        if(approach||next==spec.renew){
            f32 sine,cosine;source_heading_xz(aim.pitch,&sine,&cosine);
            const auto speed=spec.speed(range);
            planar=speed*cosine;vertical=-speed*sine;
        }
        if(!approach){planar*=spec.damping;vertical*=spec.damping;}
        CharacterMovementMotionState motion{root,planar,vertical};
        motion.travel5ae=approach?aim.bearing:aim.yaw;
        if(!approach&&next>=spec.fall)motion.vertical_change50=-spec.gravity;
        if(!character_movement_air_integrate(motion,1,1,1,-spec.fall_limit,ceiling,&motion,nullptr)||
           !character_movement_motion_valid(motion))return {};
        planar=motion.speed44;vertical=motion.vertical48;
        return motion.position;
    }
    void advance(const BorgAirStrike& spec){
        if(phase==Phase::Align){
            if(!--remaining||aim.yaw_aligned){phase=Phase::Approach;remaining=spec.travel;}
        }else if(phase==Phase::Approach){
            if(!--remaining||near){
                phase=Phase::Strike;remaining=0;
                planar*=spec.share;vertical*=spec.share;
            }
        }
    }
};
} // namespace gf
