#pragma once
// Capsule bd0c600: input/stick_push.rs, rules/battle.toml and
// actions/dash{,_hold,_end,_rest}.toml. Copyright (c) 2026 Umihara
// Data Architects, MIT: third_party/capsule/LICENSE.
#include "engine/gameplay/borg_ground_walk.hpp"

namespace gf {
struct BorgStepWay {
    int side=0,ahead=0; // positive left, positive forward
    explicit operator bool()const{return side||ahead;}
    bool operator==(const BorgStepWay&)const=default;
    // 80066AC0 mode 2 uses the full octant saved at admission.
    s16 air_heading(s16 view)const{
        const int offset=side?side*(2-ahead)*8192:ahead<0?32768:0;
        return source_heading_wrap(int(view)+offset);
    }
};

struct BorgStickPush {
    bool left=false,reached=false,held=false;
    BorgStepWay start{},way{};
    unsigned ticks=0;

    static BorgStepWay direction(f32 x,f32 ahead){
        if(!x&&!ahead)return {};
        const auto octant=int(std::round(std::atan2(-x,ahead)*(4.f/3.141592654f)));
        constexpr BorgStepWay ways[]={{0,1},{1,1},{1,0},{1,-1},{0,-1},{-1,-1},{-1,0},{-1,1}};
        return ways[(octant+8)%8];
    }
    void advance(f32 x,f32 ahead){
        const auto length=std::hypot(x,ahead);
        const auto current=direction(x,ahead);
        if(!left&&length>=.2777778f){
            left=true;start=current;ticks=start.side?3:2;
        }
        if(!reached&&length>=.7222222f){
            reached=true;
            way={current.side==start.side?current.side:0,current.ahead==start.ahead?current.ahead:0};
            ticks=20;
        }
        const bool was_held=held;
        held=length>.4166667f;
        if(was_held&&!held)left=reached=false;
        if(ticks&&!--ticks)start=way={};
    }
    void spend(){way={};}
};

// Only the constant-speed, non-sliding plan. The sampled root speeds
// for dash_end and dash_rest are supplied by ground-dash-timing.
struct BorgStepState {
    BorgStepWay way{};
    s16 lead=0,heading=0,facing=0;
    bool straight=false;

    void begin(BorgStepWay push,s16 view,s16 body){
        way=push.side?BorgStepWay{push.side,0}:push;
        const int turn=way.side?way.side*16384:way.ahead<0?32768:0;
        const int angle=source_heading_wrap(int(view)+turn-body);
        lead=std::abs(angle)<12288?0:std::abs(angle)<28672?(angle>0?16384:-16384):-32768;
        straight=false;facing=body;
    }
    bool is_held(BorgStepWay current)const{
        return way.side?way.side==current.side:way.ahead==current.ahead;
    }
    void steer(const BorgStepDash& spec,s16 view,std::optional<f32> distance,bool entry,bool moving){
        if(!entry&&way.ahead==1&&distance&&*distance<spec.near_distance)straight=true;
        if(!straight){
            const auto angle=!distance||*distance>=spec.far_distance?spec.far_angle:
                *distance>=spec.near_distance?spec.angle:spec.angle-5.f;
            const int bend=int((90.f-angle)*(65536.f/360.f));
            heading=source_heading_wrap(int(view)+(way.side?way.side*bend:way.ahead<0?32768:0));
        }
        if(moving){
            CharacterMovementTurn body;
            body.body72=facing;
            borg_steer_heading(body,source_heading_wrap(int(heading)-lead),spec.turn_share);
            facing=body.body72;
        }
    }
};
} // namespace gf
