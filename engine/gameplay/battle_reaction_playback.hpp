#pragma once
#include "engine/gameplay/battle_airborne_reaction.hpp"
#include "engine/gameplay/battle_landing_recovery.hpp"
#include "engine/gameplay/battle_protection.hpp"
#include "engine/gameplay/battle_reaction_heading.hpp"
#include "engine/gameplay/battle_reaction_selection.hpp"
#include "engine/gameplay/character_motion_driver.hpp"
#include "engine/gameplay/character_movement_motion.hpp"

namespace gf {
struct BattleReactionBank {
    CharacterProgramAsset programs;
    CharacterMotionDriver driver;
    std::array<f32,16> ground{},air{};
    std::array<u8,8> clear_joints{};
    bool ordinary_reset=false; // unlinked, class cleanup callback verified inert
};
struct BattleReactionPrevious {
    u8 group=0,choice=0;
    f32 clock1cfc=0;
};
// 5F188 compares the old lower program and its cumulative clock. A
// request for an early repeat must instead advance the retained lanes.
enum class BattleReactionRequest {Refused,Start,Advance};
inline BattleReactionRequest battle_reaction_request(const BattleReactionPrevious& previous,u8 group,u8 choice){
    if((group!=128&&group!=129)||choice>8)return BattleReactionRequest::Refused;
    if(group!=previous.group||choice!=previous.choice)return BattleReactionRequest::Start;
    if(!std::isfinite(previous.clock1cfc))return BattleReactionRequest::Refused;
    return previous.clock1cfc>(group==128?2.f:5.f)?BattleReactionRequest::Start:BattleReactionRequest::Advance;
}
struct BattleReactionEntry {
    BattleReactionSelection selection;
    BattleContactOriginAngles angles;
    CharacterMotionVector position{};
    s16 body72=0;
    s8 reaction702=0;
    u8 rank71c=0;
    f32 carrier298=0,receiver_c4=0,scale_b4=0,pose_delta1dc8=0;
    std::optional<BattleReactionPrevious> previous;
};
// Completed world publication from before the actor visit. The ordinary
// Ninja class has one middle probe and two feet. Both height writers
// sample this same publication, even if movement changes the root.
struct BattleReactionFlight {
    const CharacterWorldPose* world=nullptr;
    u8 middle=255;
    std::array<u8,2> feet{255,255};
    bool neutral_unlinked=false;
};
struct BattleReactionRecoveryInput {
    bool neutral=false;
    u8 field3f3=255;
    s16 sound=-1;
};
struct BattleReactionLandingCues {
    // 5D388, 5D390 and 5D544. The effect callback samples its parent
    // later; only the sound takes the position at the request.
    std::optional<u8> effect_kind,voice;
    std::optional<s16> sound;
    CharacterMotionVector sound_position{};
};
struct BattleReactionState {
    CharacterMovementMotionState motion;
    CharacterMovementTurn turn;
    s16 goal5ac=0,bearing284=0,timer6b4=0,timer6b6=0;
    u16 suppression272=0;
    f32 timer720=0,rate5f4=1,pose_delta1dc8=1,rate1dcc=1;
    f32 bias1d9c=0,scale_b4=1;
    u8 rank71c=0,group=0,choice=0;
    bool air=false,apply_root=false,idle_requested=false;
    f32 offset6d0=0;
    std::optional<BattleLandingRecoveryState> landing;
};
// 5A378, ordinary unlinked actor without status rate modifiers. The
// decrement precedes the test; the short slow period bypasses both factors.
inline bool battle_reaction_rates(u8* rank,f32 program,f32 pose_factor,f32* movement,f32* pose){
    if(!rank||!movement||!pose||!(program>0&&program<=16)||!(pose_factor>0&&pose_factor<=16)||
       program*pose_factor>16)return false;
    if(*rank)--*rank;
    *movement=*rank ? .03f : 1.f;
    *pose=*rank ? .03f : f32(program*pose_factor);
    return true;
}

// 5C694 first dispatch, then 5C810/5C95C or 5CC00. This owner stops at
// the first unsupported continuation, ledge or recovery timeout.
// It does not consume the class sound request, release other actors' shapes
// or assign a new target. Callers commit those separately after acceptance.
class BattleReactionPlayback {
public:
    const BattleReactionState& state()const{return state_;}
    const CharacterProgramState& animation()const{return vm_.state();}
    bool ready()const{return vm_.ready();}
    bool pose(CharacterLocalPose* out,std::string* error)const{
        const auto& lanes=animation().lanes;
        return ready()&&driver_.compose_local_pose({lanes[0].motion,lanes[1].motion},out,error);
    }
    // 5C080/5C15C, scoped to the ordinary non-type-10 receiver. Only
    // these slots and the separate +1D64 vector lose their look angles.
    bool begin(const BattleReactionBank& bank,const BattleReactionEntry& in,CharacterPoseFrame* frame,std::string* error){
        return !ready()&&enter(bank,in,frame,nullptr,nullptr,error);
    }
    // A second hit after the actor visit can reach 5F188 with the same
    // program. Use this owner's clock and prepared rates; the rank written
    // by the new contact takes effect on the following actor visit.
    template<class Accept>
    bool hit_again(const BattleReactionBank& bank,BattleReactionEntry in,CharacterPoseFrame* frame,
                   const CharacterMovementProfile& profile,const CharacterMovementStaticGround& ground,
                   Accept accept,std::string* error){
        if(!ready()||!frame||state_.air||state_.landing||state_.idle_requested||!driver_.shares_library(bank.driver)||
           !character_movement_profile_valid(profile)||profile.model_hash!=driver_.model_hash()||
           !ground.valid_for(state_.motion)||ground.actor.offset6d0)return false;
        in.previous=BattleReactionPrevious{state_.group,state_.choice,animation().lanes[1].clock};
        in.position=state_.motion.position;in.body72=state_.turn.body72;in.pose_delta1dc8=state_.pose_delta1dc8;
        auto changed=*this;auto candidate=*frame;
        if(!changed.enter(bank,in,&candidate,&profile,&ground,error)||
           !accept(state_.motion.position,changed.state_.motion.position))return false;
        *frame=std::move(candidate);*this=std::move(changed);return true;
    }
private:
    bool enter(const BattleReactionBank& bank,const BattleReactionEntry& in,CharacterPoseFrame* frame,
               const CharacterMovementProfile* profile,const CharacterMovementStaticGround* ground,std::string* error){
        const auto& pick=in.selection;
        const bool air=pick.subtype6fe==5||pick.subtype6fe==6;
        if(!frame||!pick.interrupt||!pick.dispatch_now||pick.selector!=46||pick.primary||pick.secondary!=62||
           (!air&&pick.subtype6fe!=1&&pick.subtype6fe!=2)||!in.previous||!bank.ordinary_reset||
           (pick.counters.behaviour5e0&0x80000040u)||!bank.driver.common_reactions()||
           !bank.driver.matches_program(bank.programs)||frame->extra_angles.size()!=bank.driver.rig()->binding.bones.size()||
           !(in.pose_delta1dc8>0&&in.pose_delta1dc8<=16)||!(in.scale_b4>0&&in.scale_b4<=16)||
           !in.reaction702||in.reaction702==-128||pick.timer6b4!=30||pick.timer6b6!=300)return false;
        BattleReactionPlayback next;
        auto& s=next.state_;
        s.motion.position=in.position;s.air=air;s.scale_b4=in.scale_b4;
        s.timer6b4=pick.timer6b4;s.timer6b6=pick.timer6b6;
        s.timer720=pick.timer720;s.suppression272=pick.suppression272&0x43;
        s.rank71c=in.rank71c;s.pose_delta1dc8=in.pose_delta1dc8;s.bearing284=in.angles.yaw;
        s.motion.flags5e0=pick.counters.behaviour5e0&0x05ff0040u;
        if(air)s.motion.flags5e0|=0x02000000u;
        const bool low=pick.subtype6fe==2||pick.subtype6fe==6;
        const u8 sector=!low&&(pick.counters.flags6fd&0x40)?4:battle_reaction_sector(in.body72,s.bearing284);
        s.group=air?129:128;s.choice=u8(sector+(low?5:0));
        const auto request=battle_reaction_request(*in.previous,s.group,s.choice);
        if(request==BattleReactionRequest::Refused)return false;
        next.driver_=bank.driver;
        std::vector<CharacterProgramOperation> journal;
        if(ready())s.rate5f4=state_.rate5f4;
        if(request==BattleReactionRequest::Advance){
            // 5F204 advances the retained lanes. A prior root-driven slide
            // would need its own position update here. A fresh 4BEB8
            // request instead replaces +1D9B at 4D430 and zeros +1DAC
            // at 4AC9C before 5EC20 clears +1D9B for the new ground hit.
            if(!ready()||air||state_.apply_root||!profile||!ground||s.motion.flags5e0!=animation().actor.behaviour)return false;
            next.vm_=vm_;
            if(!next.vm_.update(3,s.pose_delta1dc8,next.driver_,&journal,error))return false;
        }else if(!next.vm_.load_common_reactions(bank.programs,s.motion.flags5e0,error)||
                  !next.vm_.request(s.group,s.choice,3,-1,s.pose_delta1dc8,next.driver_,&journal,error))return false;
        const auto& actor=next.animation().actor;
        s.rate1dcc=actor.rate1dcc;s.motion.flags5e0=actor.behaviour;
        const s16 snapped=sector==4?in.body72:battle_reaction_snap(s.bearing284,sector);
        const int strength=std::abs(int(in.reaction702));
        if(air){
            const int boosted=strength+((pick.counters.flags6fd&0x80)?2:0);
            if(boosted>127)return false;
            BattleAirborneReaction seed;
            if(!battle_airborne_reaction_seed_from_angles(in.position,in.angles,bank.air[std::min(15,boosted)],&seed))
                return false;
            s.motion.speed44=seed.planar_speed;s.motion.vertical48=seed.vertical_speed;
            s.motion.planar_change4c=-.1f;s.motion.vertical_change50=-1.2f;
            s.motion.travel5ae=s.bearing284;
            const auto duration=next.animation().lanes[1].motion.end_frame;
            if(duration<=0)return false;
            if(sector==4)s.turn={in.body72,0,0};
            else if(!battle_reaction_heading_begin(in.body72,s.bearing284,u16(duration),&s.turn))return false;
            if(actor.control0[1]==1)s.turn.body72=in.body72;
            s.goal5ac=source_heading_wrap(s32(s.turn.body72)+s.turn.delta5aa);
            bool done;
            if(!character_movement_turn_step(s.turn,s.pose_delta1dc8,&s.turn,&done))return false;
        }else{
            if(!(in.carrier298>0&&in.carrier298<=16)||!(in.receiver_c4>0&&in.receiver_c4<=16)||
               actor.control1[1])return false;
            const f32 relative=f32(in.carrier298/in.receiver_c4);
            const f32 base=bank.ground[std::min(15,strength)];
            if(!(base>0&&base<=200)||!(relative>0&&relative<=16))return false;
            s.motion.speed44=f32(relative*base);s.motion.planar_change4c=f32(-s.motion.speed44/20.f);
            s.bias1d9c=relative-1.f;
            s.turn.body72=actor.control1[0]==1?in.body72:snapped;
            s.motion.travel5ae=snapped;
            // A new request zeroed +1DAC. The retained update can instead
            // produce movement here, before the next ordinary actor visit.
            if(request==BattleReactionRequest::Advance&&!next.slide(*this,*profile,*ground,error,true))return false;
        }
        if(!character_movement_motion_valid(s.motion)||!next.tail())return false;
        for(auto joint:bank.clear_joints){
            if(joint==255)break;
            if(joint>=frame->extra_angles.size())return false;
        }
        for(auto joint:bank.clear_joints){
            if(joint==255)break;
            frame->extra_angles[joint]={};
        }
        frame->extra_angles[1]={};frame->bone1_look_angles={};
        *this=std::move(next);return true;
    }
public:
    template<class Accept>
    bool visit(const CharacterMovementProfile& profile,const CharacterMovementStaticGround& ground,
               const CharacterMovementCeiling& ceiling,Accept accept,std::string* error,
               const BattleReactionFlight* flight=nullptr){
        if(!ready()||state_.idle_requested||state_.landing||!character_movement_profile_valid(profile)||
           profile.model_hash!=driver_.model_hash()||!ground.valid_for(state_.motion)||ground.actor.offset6d0||
           (flight&&!state_.air))return false;
        auto next=*this;
        auto& s=next.state_;
        battle_protection_visit(s.timer720,s.suppression272,s.rate1dcc);
        if(!battle_reaction_rates(&s.rank71c,s.rate1dcc,profile.rank[1],&s.rate5f4,&s.pose_delta1dc8))return false;
        if(s.air){
            if(flight&&!height(*flight,profile,s.motion.position[1],s.offset6d0))return false;
            bool done;
            if(!character_movement_turn_step(s.turn,s.pose_delta1dc8,&s.turn,&done)||
               !character_movement_air_step(profile,s.motion,s.rate5f4,1,false,ceiling,&s.motion,error))return false;
        }
        std::vector<CharacterProgramOperation> journal;
        if(!next.vm_.update(3,s.pose_delta1dc8,next.driver_,&journal,error))return false;
        const auto& lanes=next.animation().lanes;
        if(s.air){
            if(lanes[0].descriptor_group!=129||lanes[1].descriptor_group!=129||
               lanes[0].descriptor_choice!=lanes[1].descriptor_choice)return false;
            const bool selected=lanes[1].descriptor_choice!=animation().lanes[1].descriptor_choice;
            if(!flight){
                // Legacy rising control has no accepted pose-height inlet.
                StageGroundSurfaceResult floor;
                if(selected||state_.offset6d0||!ground.surface(s.motion.position,&floor,error)||
                   !floor.inside||!floor.selected||s.motion.position[1]<=floor.height)return false;
            }else{
                // 48648 refreshes +6D0 when the lower descriptor changes.
                if(selected&&!height(*flight,profile,s.motion.position[1],s.offset6d0))return false;
                s.rate1dcc=next.animation().actor.rate1dcc;
                if(!next.probe_landing(state_,ground,error))return false;
            }
        }else if(lanes[1].descriptor_group==0){
            // 48A6C switches +1D9B off. During mode 3 the primary stays
            // at frame zero, while alternate callbacks write buffer 1.
            // Neither produces a primary translation delta for 5ECB0.
            if(lanes[0].descriptor_group||lanes[0].done!=lanes[1].done||lanes[1].motion.frame!=0)return false;
            s.apply_root=false;
            if(lanes[1].done){
                // C90C / CA34 -> 6A474 clears velocity and requests
                // secondary selector 0. Its next visit is caller-owned.
                s.idle_requested=true;s.suppression272=0;s.bias1d9c=0;s.turn.rate7e=0;
                s.motion.flags5e0&=0x00ff0003u;
                s.motion.speed44=s.motion.vertical48=s.motion.planar_change4c=s.motion.vertical_change50=0;
            }else{
                f32 height;
                if(!ground.height(s.motion.position,&height,error)||height!=s.motion.position[1])return false;
            }
        }else if(!next.slide(*this,profile,ground,error))return false;
        if(!next.tail()||!accept(state_.motion.position,s.motion.position))return false;
        *this=std::move(next);return true;
    }
    // Subtypes 10/11, neutral stationary get-up. The caller resolves the
    // original held/direction gates and downstream body motion. Neither
    // a clip change nor a phase change implicitly reopens input.
    template<class Accept>
    bool recover(const BattleReactionRecoveryInput& input,const CharacterMovementProfile& profile,
                 const CharacterMovementStaticGround& ground,Accept accept,BattleReactionLandingCues* out,
                 std::string* error){
        if(!out||!ready()||!state_.landing||state_.idle_requested||!input.neutral||input.field3f3>1||
           !character_movement_profile_valid(profile)||profile.model_hash!=driver_.model_hash()||
           !ground.valid_for(state_.motion)||ground.actor.offset6d0||profile.rank[1]!=1||
           state_.rank71c||state_.landing->root!=state_.motion.position)return false;
        auto next=*this;
        BattleReactionLandingCues cues;
        if(!next.recovery_step(input,profile,ground,cues,error)||!next.tail()||
           !accept(state_.motion.position,next.state_.motion.position))return false;
        *this=std::move(next);*out=cues;return true;
    }
private:
    bool recovery_step(const BattleReactionRecoveryInput& input,const CharacterMovementProfile& profile,
                       CharacterMovementStaticGround ground,BattleReactionLandingCues& cues,std::string* error){
        using Phase=BattleLandingPhase;
        auto& s=state_;auto& m=s.motion;
        const auto prior=*s.landing;
        const auto phase=prior.phase;
        const bool entry=phase==Phase::LandingEntry,drag=phase==Phase::Drag;
        const bool getting_up=phase==Phase::RecoveryEntry||phase==Phase::RecoveryWait;
        battle_protection_visit(s.timer720,s.suppression272,s.rate1dcc);
        if(getting_up)s.timer720=60;
        if(!battle_reaction_rates(&s.rank71c,s.rate1dcc,profile.rank[1],&s.rate5f4,&s.pose_delta1dc8))return false;
        StageGroundSurfaceResult start;
        f32 floor;
        if(!ground.surface(m.position,&start,error)||!start.inside||!start.selected||
           !ground.height(m.position,&floor,error)||floor!=start.height)return false;
        if(entry){
            if(input.sound<0)return false;
            m.position[1]=floor;s.offset6d0=0;s.bias1d9c=0;
            cues.effect_kind=2;cues.sound=input.sound;cues.sound_position=m.position;
        }else if(phase==Phase::Stop){
            s.turn.rate7e=0;
        }else if(phase==Phase::RecoveryEntry){
            cues.voice=7;m.travel5ae=s.turn.body72;
            s.turn.delta5aa=0;s.goal5ac=0;
        }
        const auto& before=animation();
        const auto old=before.lanes[1].motion;
        const auto side=before.actor.control1[0];
        if(side>1)return false;
        std::vector<CharacterProgramOperation> journal;
        BattleLandingProgramEvents events;
        if(entry||phase==Phase::Stop||phase==Phase::RecoveryEntry){
            s.group=130;s.choice=u8(side+(entry?2:phase==Phase::Stop?0:4));
            if(!vm_.request_reaction_landing(s.choice,s.pose_delta1dc8,driver_,&journal,error))return false;
        }else{
            if(!vm_.update(3,s.pose_delta1dc8,driver_,&journal,error))return false;
            const auto& lanes=animation().lanes;
            if(lanes[0].done!=lanes[1].done||lanes[0].descriptor_group!=lanes[1].descriptor_group)return false;
            events.ended=lanes[1].done;
            events.idle_lane_opened=!prior.idle_lane_live&&!lanes[1].descriptor_group;
            events.ground_pose_selected=prior.pose==BattleLandingPoseMode::Landing&&
                                        !animation().actor.lane1_descriptor[0];
        }
        BattleLandingRecoveryState step;
        if(battle_landing_recovery_transition(prior,{true,floor,start.normal},events,&step)!=
           BattleLandingRecoveryResult::Proposal||step.pose_rate!=animation().actor.rate1dcc)return false;
        s.rate1dcc=step.pose_rate;m.flags5e0=animation().actor.behaviour;
        m.speed44=step.planar_speed;m.vertical48=step.vertical_speed;
        m.planar_change4c=step.planar_delta;m.vertical_change50=step.vertical_delta;
        // During drag the common clip can write the root before the
        // separate planar movement. Requests and completed waits do not.
        if(drag&&!events.ended){
            const auto& current=animation().lanes[1].motion;
            CharacterMotionRootObservation a,b;
            const auto multiplier=driver_.common_multiplier();
            if(!multiplier||!driver_.successor(old,current)||!driver_.root_observation(old,&a)||
               !driver_.root_observation(current,&b))return false;
            CharacterMotionRootFields fields;
            fields.delta5f4=s.rate5f4;fields.scale_b4=s.scale_b4;fields.yaw5ae=m.travel5ae;
            fields.apply_position1d9b=animation().actor.lane1_descriptor[2];
            fields.multipliers1dd4=std::span<const f32>(&*multiplier,1);
            CharacterMotionRootState root,moved;root.position=m.position;
            if(!character_motion_root_step(a,b,CharacterMotionEvaluation::Advance,fields,root,&moved,error))return false;
            m.position=moved.position;
        }
        if(!getting_up){
            ground.actor.current24=m.position[1];ground.actor.previous30=floor;
            if(!character_movement_ground_step(profile,m,s.rate5f4,ground,&m,error))return false;
        }
        StageGroundSurfaceResult last;
        if(!ground.surface(m.position,&last,error)||!last.inside||!last.selected||
           last.height!=floor||last.normal!=start.normal||m.position[1]!=floor)return false;
        if(step.phase==Phase::Complete){
            s.suppression272=0;
            if(input.field3f3)s.timer720=0;
            s.idle_requested=true;m.flags5e0&=0x00ff0003u;
        }
        step.root=m.position;*s.landing=step;
        return true;
    }
    bool height(const BattleReactionFlight& in,const CharacterMovementProfile& profile,f32 root_y,f32& offset)const{
        const auto& bones=driver_.rig()->binding.bones;
        if(!in.neutral_unlinked||!in.world||in.world->matrices.size()!=bones.size()||
           in.world->joint_offsets.size()!=bones.size()||in.middle>=bones.size()||
           in.feet[0]>=bones.size()||in.feet[1]>=bones.size()||in.feet[0]==in.feet[1]||
           !(state_.motion.flags5e0&0x40u)||animation().actor.pose_height.mode71d)return false;
        const auto& m=in.world->matrices;
        for(unsigned i:{0u,1u,unsigned(in.middle),unsigned(in.feet[0]),unsigned(in.feet[1])})
            if(in.world->joint_offsets[i]!=bones[i].joint_offset||!character_pose_detail::matrix(m[i]))return false;
        for(unsigned axis=0;axis<3;++axis)if(m[0].at(axis,3)!=state_.motion.position[axis])return false;
        const std::array<f32,2> feet{m[in.feet[0]].at(1,3),m[in.feet[1]].at(1,3)};
        return battle_pose_landing_offset({root_y,m[1].at(1,3),m[in.middle].at(1,3),
            f32(profile.dimensions[0]*state_.scale_b4),f32(profile.dimensions[1]*state_.scale_b4),
            animation().actor.pose_height.multiplier6d8},feet,&offset);
    }
    // 5CDA0 → 677B0. Only horizontal contacts and the null callback
    // path. +6B4 is tested before the common tail decrements it.
    bool probe_landing(const BattleReactionState& prior,CharacterMovementStaticGround ground,std::string* error){
        auto& s=state_;
        auto& m=s.motion;
        ground.actor.previous30=prior.motion.position[1];ground.actor.previous6d4=prior.offset6d0;
        ground.actor.current24=m.position[1];ground.actor.offset6d0=s.offset6d0;
        StageGroundSurfaceResult floor;
        if(!ground.surface(m.position,&floor,error)||!floor.inside||!floor.selected)return false;
        // 67800..67810 returns above the selected floor before using its
        // normal. A slope far below the flight is not a landing candidate.
        if(!battle_flat_landing_detail::height(floor.height))return false;
        if(f32(m.position[1]+s.offset6d0)>floor.height)return true;
        CharacterMotionVector point;
        const auto result=battle_flat_landing_candidate(m.position,prior.motion.position,s.offset6d0,
                                                        {true,floor.height,floor.normal},&point);
        using Result=BattleFlatLandingResult;
        if(result==Result::AbovePlane||result==Result::Separating)return true;
        if(result!=Result::Candidate)return false;
        m.position=point;
        if(s.timer6b4){m.vertical48=f32(m.vertical48*-.4f);return true;}
        m.vertical48=m.vertical_change50=0;
        auto& landing=s.landing.emplace();
        landing.root=point;landing.collider_offset=s.offset6d0;landing.planar_speed=m.speed44;
        landing.planar_delta=m.planar_change4c;landing.pose_rate=s.rate1dcc;
        s.air=false;
        return true;
    }
    bool slide(const BattleReactionPlayback& before,const CharacterMovementProfile& profile,
               const CharacterMovementStaticGround& ground,std::string* error,bool repeat=false){
        auto& s=state_;
        const auto& old=before.animation().lanes[1].motion;
        const auto& current=animation().lanes[1].motion;
        CharacterMotionRootObservation a,b;
        if(!driver_.successor(old,current)||!driver_.root_observation(old,&a)||!driver_.root_observation(current,&b))return false;
        CharacterMotionRootFields fields;
        fields.bias1d9c=s.bias1d9c;fields.delta5f4=s.rate5f4;fields.scale_b4=s.scale_b4;
        fields.yaw5ae=s.motion.travel5ae;fields.suppress_selector1db2=1;fields.apply_position1d9b=s.apply_root;
        const auto multiplier=driver_.common_multiplier();
        if(repeat){
            // The retained advancement is before 5EC20. At this point
            // 5C080 has already reset the bias and selector inhibition.
            if(!multiplier||s.apply_root)return false;
            fields.bias1d9c=0;fields.suppress_selector1db2=0;
            fields.multipliers1dd4=std::span<const f32>(&*multiplier,1);
        }
        CharacterMotionRootState root;root.position=s.motion.position;
        CharacterMotionRootState moved;
        if(!character_motion_root_step(a,b,CharacterMotionEvaluation::Advance,fields,root,&moved,error))return false;
        s.motion.position=moved.position;
        if(!s.apply_root){
            if(moved.speed1dac>0){
                auto input=s.motion;input.travel5ae=s.bearing284;
                const auto heading=s.motion.travel5ae;
                if(!character_movement_ground_step(profile,input,s.rate5f4,ground,&s.motion,error))return false;
                s.motion.travel5ae=heading;
            }
            if(moved.speed1dac>s.motion.speed44)s.apply_root=true;
        }
        f32 height;
        if(!ground.height(s.motion.position,&height,error)||height!=before.state_.motion.position[1])return false;
        s.motion.position[1]=height;return true;
    }
    bool tail(){
        auto& s=state_;
        if(s.timer6b4)--s.timer6b4;
        if((s.motion.flags5e0&0x02000000u)&&s.timer6b6>0&&--s.timer6b6<=60)return false;
        if(s.timer720>0)s.timer720=60;
        return true;
    }
    CharacterProgramVm vm_;
    CharacterMotionDriver driver_;
    BattleReactionState state_;
};
} // namespace gf
