#pragma once
#include "engine/gameplay/borg_trailing_chain.hpp"
#include "engine/gameplay/borg_ground_pose.hpp"
#include "engine/gameplay/battle_actor_look_tail.hpp"
#include "engine/gameplay/native_battle_mvp.hpp"
#include "engine/gameplay/native_borg_motion_map.hpp"
#include "engine/gameplay/character_model_scene.hpp"
#include "engine/gameplay/character_motion_direction.hpp"
#include "engine/gameplay/attachment_model_scene.hpp"
#include "engine/gameplay/animated_model_scene.hpp"
#include <map>
namespace gf {
struct BorgGroundPosePublication {
    f32 inlet=0,velocity=0;
    bool operator==(const BorgGroundPosePublication&)const=default;
};
struct BorgPoseLookPublication {
    u32 tick=0;
    std::array<s16,2> inlet{},applied{},completed{};
    std::optional<BattleMvpVec> target;
    u8 target_seat=255;
    bool reset=false,aimed=false,tail_reset=false;
    bool operator==(const BorgPoseLookPublication&)const=default;
};
struct ProvisionalBorgJumpClips {BattleMvpMotionChoice takeoff,air,land;};
struct ProvisionalBorgDashClips {BattleMvpMotionChoice forward,left,backward,right;};
struct ProvisionalBorgAirDashClips {BattleMvpMotionChoice windup,burst,recovery;std::array<u16,3> starts{};};
struct ProvisionalBorgGlideClips {BattleMvpMotionChoice entry,held;};
class NativeGRedGroundDashDemo;
struct NativeBorgSourceMeter {s16 value=0,limit=0;};
struct NativeBorgSourceReadout {
    NativeBorgSourceMeter meter;
    NativeBorgMotionKind kind=NativeBorgMotionKind::Ground;
    BattleMvpAction action=BattleMvpAction::Idle;
    bool ascent=false;
    std::optional<u8> dash_release_ticks; //0 means ready, absent outside continuing active dash
    std::optional<u8> ledge_timer_ticks; //0 means expired on a ledge fall/landing, absent outside its window
    bool ledge_drift_active=false; //Only an accepted ledge-fall update with a direct drift heading.
    bool recovery_drift_active=false; //Only either accepted recovery floor-contact update with sealed drift.
    std::optional<std::array<u32,2>> recovery_seam; //Only an accepted recovery contact that changes triangle.
    bool recovery_push_complete=false; //Accepted steep push that finishes the lower recovery lane.
    bool recovery_push_exit_drift=false; //Accepted first falling update with drift after that completing push.
    bool plain_windup_relaunch_ready=false; //Accepted plain handoff window, not a receipt for the next action.
    std::optional<bool> relaunch_floor_damped; //Accepted airborne snap; true only for the negative-speed tail.
    bool dash_interrupted_takeoff=false; //First accepted takeoff after interrupting an existing dash.
    bool landing_dash_started=false; //Accepted phase-12 dash replacing an entered landing.
    bool direct_expiry_relaunch=false; //Accepted plain relaunch directly from a zero-timer walking push.
    bool direct_expiry_relaunch_ready=false; //The accepted expiry push permits asking for soft-Up relaunch next.
    bool windup_from_relaunch_snap=false; //Accepted wind-up floor entry from the preceding airborne relaunch snap.
    bool floor_windup_relaunch_ready=false; //Accepted completed timed floor wind-up; next input may request neutral relaunch.
    bool direct_timed_relaunch=false; //Accepted rising relaunch directly from a still-positive walking push.
    bool direct_timed_relaunch_up=false; //The same timed handoff with the accepted soft Up turn.
    bool relaunch_from_active_snap=false; //Accepted plain relaunch from an already paid active-dash floor snap.
    bool timed_release_push=false; //Accepted inter-gate push in ordinary falling after a timed walking-ledge relaunch tap.
    bool second_timed_release_push=false; //Accepted same-face successor to that timed push.
    bool direct_expiring_relaunch=false; //Accepted plain soft-Up relaunch while the clock goes from one to zero.
    bool direct_expiring_relaunch_ready=false; //The accepted timer-one walking push permits asking for that entry.
    bool direct_expiring_entry_push=false; //Accepted projected soft-Up entry from the timer-one walking push.
    bool expiring_walk_air_dash=false; //Accepted stationary wind-up as the walking-push timer reaches zero.
    bool expiring_walk_air_dash_relaunch=false; //Accepted relaunch instead of active dash after the qualified expiry-step wind-up.
    bool expiring_walk_air_dash_snap=false; //Accepted same-height snap on the expiry-step wind-up entry.
    bool third_timed_release_push=false; //Accepted final successor to the two timed pushes on face 2021.
    bool down_timed_release_push=false; //Accepted 2 -> 1 Down-drift push onto face 2011.
};
class NativeBorgSourcePoseScope {
    friend class NativeGRedGroundDashDemo;
    friend class NativeBattleMvpBorg;
    NativeBorgSourcePoseScope(const NativeBorgMotionReceipt& receipt,NativeBorgSourceReadout readout,
                             std::weak_ptr<const CharacterModelBinding> binding,CharacterLocalPose local)
        :receipt_(receipt),readout_(readout),binding_(std::move(binding)),local_(std::move(local)){}
    NativeBorgSourcePoseScope(const NativeBorgSourcePoseScope&)=delete;
    NativeBorgSourcePoseScope& operator=(const NativeBorgSourcePoseScope&)=delete;
    NativeBorgMotionReceipt receipt_;
    NativeBorgSourceReadout readout_;
    std::weak_ptr<const CharacterModelBinding> binding_;
    CharacterLocalPose local_;
public:
    std::optional<NativeBorgSourceReadout> readout(const NativeBattleMvp& world)const{
        const auto meter=readout_.meter;
        if(!world.motion_receipt_current(receipt_)||meter.limit<=0||meter.value<0||meter.value>meter.limit)return {};
        return readout_;
    }
    std::optional<NativeBorgSourceMeter> meter(const NativeBattleMvp& world)const{
        const auto frame=readout(world);
        return frame?std::optional{frame->meter}:std::nullopt;
    }
};
struct NativeBorgAnimationSeed {
    CharacterPoseRig rig;CharacterLocalPose local;std::weak_ptr<const CharacterModelBinding> binding;
    u32 tick=0,stage_hash=0,floor_hash=0;BattleMvpVec position{};BattlePoint facing{};
    std::weak_ptr<const NativeBorgMotionScope> world_scope;
};
struct NativeBorgSourcePose {
    std::weak_ptr<const CharacterModelBinding> binding;NativeBorgMotionReceipt receipt;
    std::weak_ptr<const NativeBorgSourcePoseScope> frame_scope;
};
// Diagnostic copy from an accepted normal G-Red movement frame. It is not
// the source combat actor's world, a muzzle receipt, or permission to fire.
struct NativeGRedPracticeWorldMatrices {u32 tick=0;Mat4 key0,key7;};
inline bool native_borg_placement_launch_from_pose(const CharacterPoseRig& rig,const CharacterWorldPose& world,
                                                   const BorgBattlePlacementLaunch& spec,BattleMvpPlacementLaunch* out){
    if(!out||!rig.loaded||!rig.binding.loaded||!borg_placement_launch_valid(spec)||world.matrices.size()!=rig.binding.bones.size()||
       world.joint_offsets.size()!=world.matrices.size())return false;
    const auto matches=[&](unsigned bone){
        return rig.binding.has_identity(bone)&&world.joint_offsets[bone]==rig.binding.bones[bone].joint_offset&&
            character_pose_detail::matrix(world.matrices[bone]);
    };
    if(!matches(spec.point_bone)||!matches(spec.direction_bone))return false;
    BattleMvpPlacementLaunch next;
    mat4_transform_point(world.matrices[spec.point_bone],spec.local_point.data(),next.point.data());
    // Apply signed local Y to +Z, then transform as a vector. The direction
    // bone's translation must never contribute to velocity.
    const auto yaw=mat4_rotation_y(f32(spec.yaw)*bits_to_f32(0x38c90fdbu));
    const BattleMvpVec local{yaw.at(0,2),yaw.at(1,2),yaw.at(2,2)};
    mat4_transform_direction(world.matrices[spec.direction_bone],local.data(),next.direction.data());
    const auto length=std::hypot(next.direction[0],next.direction[1],next.direction[2]);
    if(!std::isfinite(length)||length<=1e-6f||
       !std::all_of(next.point.begin(),next.point.end(),[](f32 v){return std::isfinite(v)&&std::abs(v)<=1e5f;}))
        return false;
    for(auto& axis:next.direction)axis/=length;
    *out=next;
    return true;
}

//Presentation for a native MVP gameplay actor, using the shared bone sampler,
//pose evaluation, skinning and renderer. No source constructor/callback receipt.
class NativeBattleMvpBorg {
    friend class BattleReservePreparation;
public:
    static bool reserve_body_profile(const BorgGameplayProfile& p){
        // Whole-seat effect and sound owners are not reserved here.
        return p.variant=="normal"&&p.movement==BorgBattleMovement::Grounded&&!p.damage_kind&&!p.static_body()&&
                !p.cruise&&!p.flight_ticks&&!p.ground_pose&&!p.ground_drop_limit&&!p.scaled_ground_drop_limit&&
                !p.pose_look&&!p.pose_look_anchor&&!p.target_anchor&&
                 !p.area_reaction_landing&&p.area_receivers.empty()&&!p.push_weight&&!p.stage_body&&
               p.projectiles.empty()&&p.emitters.empty()&&p.anchor_sets.empty()&&p.impact_record_bank.empty()&&
               std::all_of(p.movement_sound.begin(),p.movement_sound.end(),[](const auto& path){return path.empty();})&&
               std::all_of(p.moves.begin(),p.moves.end(),[](const auto& move){
                   return borg_battle_direct_melee(move)&&move.melee->volumes.empty()&&move.slash_arcs.empty()&&move.action_sound.empty()&&
                          move.contact_impacts[0].empty()&&move.contact_impacts[1].empty()&&
                          std::none_of(move.contact_sounds.begin(),move.contact_sounds.end(),[](const auto& cue){return bool(cue);});
               });
    }
    bool load(u16 model,ByteView hsd,ByteView prefix,ByteView pose,ByteView motions,std::string* error){
        package_profile_.reset();provisional_walk_=provisional_jump_=provisional_dash_=provisional_air_dash_=provisional_glide_=provisional_cruise_=false;
        part_records_.clear();animated_parts_.clear();static_parts_.clear();active_parts_={};mount_turns_={};
        ready_=presentation_ready_=source_pose_active_=false;source_frame_scope_.reset();model_id_=0;world_={};displayed_={};blend_from_={};blend_remaining_={};
        const u32 expected=model==0x615?0xe2b4439au:model==10?0xeab3632au:0;
        if(!expected||!scene_.load(hsd,prefix,pose,error))return false;
        const auto identity=scene_.instance_binding();
        if(!identity||identity->model_hash!=expected){if(error)*error="native MVP: only original normal G-Red/Sasuke models are supported";return false;}
        if(!character_motion_bank_load(motions,&bank_,error))return false;
        map_=native_borg_motion_map(model);
        for(unsigned i=0;i<=unsigned(NativeBorgMotion::AirDash);++i){
            if(!map_.user_classified&&i>unsigned(NativeBorgMotion::LegacyJump))continue;
            auto choice=map_.clips[i];if(bank_.groups[choice.group].empty())choice={0,0};
            CharacterMotionSelection selected;if(!character_motion_select(bank_,choice.group,choice.choice,&selected,error)||!hsd_bone_motion_load(selected.archive,scene_.rig().binding,&clips_[i],error))return false;
            if((i==1||map_.user_classified)&&selected.fallback){if(error)*error="native MVP: requested classified/locomotion clip is absent";return false;}
            stride_[i]=120;
            if(i==1){
                HsdBoneMotionSample begin,end;
                if(!hsd_bone_motion_sample(clips_[i],0,&begin,error)||!hsd_bone_motion_sample(clips_[i],u32(clips_[i].end_frame),&end,error))return false;
                if(!begin.bones.empty()&&!end.bones.empty()){
                    const auto& a=begin.bones[0];const auto& b=end.bones[0];const f32 dx=b.value[5]-a.value[5],dz=b.value[7]-a.value[7],distance=std::hypot(dx,dz);
                    if((a.present&b.present&0xa0)&&distance>=20&&distance<=1000)stride_[i]=distance;
                }
            }
        }
        std::array<bool,32> upper{};const auto& rig=scene_.rig();for(unsigned i=rig.cuts[0];i<rig.cuts[1];++i)upper[rig.order[i]]=true;
        torso_=kHsdNoBone;
        for(unsigned i=0;i<rig.binding.bones.size();++i)if(upper[i]){
            const auto parent=rig.binding.bones[i].parent;if(parent!=kHsdNoBone&&!upper[parent]){if(torso_!=kHsdNoBone){if(error)*error="native MVP: ambiguous upper-body root";return false;}torso_=u8(i);}
        }
        if(torso_==kHsdNoBone){if(error)*error="native MVP: upper-body root missing";return false;}
        model_id_=model;ready_=true;last_tick_=std::numeric_limits<u32>::max();return true;
    }
    bool load_package(std::shared_ptr<const BorgGameplayProfile> profile,ByteView hsd,ByteView prefix,ByteView pose,
                      ByteView motions,std::string* error){
        chain_driver_={};neutral_response_.reset();
        package_profile_.reset();provisional_walk_=provisional_jump_=provisional_dash_=provisional_air_dash_=provisional_glide_=provisional_cruise_=false;part_records_.clear();animated_parts_.clear();static_parts_.clear();active_parts_={};mount_turns_={};
        auto fail=[&](std::string why){ready_=false;if(error)*error=std::move(why);return false;};
        if(!profile||!borg_gameplay_profile_valid(*profile))return fail("Borg gameplay: missing or invalid definition");
        const auto movement=profile->movement;
        if(movement==BorgBattleMovement::NormalGRed){
            if(!load(0x0615,hsd,prefix,pose,motions,error))return false;
        }else{
            reset_control_test_pose();ready_=false;model_id_=0;world_={};displayed_={};
            bool body;
            const auto material=profile->body_diffuse_overwrite_pair?
                HsdStaticMaterialPolicy::DiffuseOverwritePair:
                profile->body_immutable_highlight?HsdStaticMaterialPolicy::ImmutableHighlight:
                HsdStaticMaterialPolicy::Legacy;
            if(profile->body_mounts.empty()){
                body=profile->record_zero_body?scene_.load_record_zero(hsd,prefix,pose,error,material):
                                              scene_.load(hsd,prefix,pose,error,material);
            }else{
                HsdRecordAnimationBank bank;
                body=bank.load(hsd,error,true,material)&&scene_.load_assembled_record_zero(bank,prefix,pose,profile->body_mounts,error);
            }
            if(!body)return false;
            if(profile->air_dash_blend&&scene_.rig().lane_mask!=1&&scene_.rig().lane_mask!=3)
                return fail("Borg gameplay: air dash blends require a whole body or two primary lanes");
            if(!profile->zero_reflections.empty()&&!scene_.bind_zero_reflections(profile->zero_reflections,error))return false;
            if(profile->trailing_chain&&!borg_trailing_chain_binds(*profile->trailing_chain,scene_.rig().binding))
                return fail("Borg gameplay: trailing-chain must bind one exact terminal rig branch");
            if(profile->static_body()){
                if(motions.size)return fail("Borg gameplay: static body cannot bind a motion bank");
            }else if(!character_motion_bank_load(motions,&bank_,error))return false;
            if(const auto& chain=profile->neutral_chain;chain){
                if(profile->neutral_contacts&&!profile->neutral_contacts->valid(*chain,scene_.rig().binding.bones.size()))
                    return fail("neutral contacts: descriptor outside rig");
                std::array<CharacterMotionClipBinding,2> clips;
                for(unsigned i=0;i<2;++i){
                    const auto& descriptor=chain->motion.descriptors[i].bytes;
                    auto& clip=clips[i];clip.group=descriptor[4];clip.index=descriptor[5];
                    if(!load_package_clip({clip.group,clip.index},&clip.clip,error)||
                       unsigned(chain->slashes[i].joint)>=scene_.rig().binding.bones.size()||
                       clip.clip.public_bone_count!=scene_.rig().binding.bones.size())
                        return fail("neutral chain: exact full pose and slash joint required");
                    for(const auto& event:chain->sequence.steps[i].events)
                        if(load_be16(chain->motion.programs[i].bytes.data()+event.wait+2)>clip.clip.end_frame)
                            return fail("neutral chain: event outside clip");
                }
                CharacterLocalPose initial;
                BorgMeleeChain probe;
                if(!character_pose_initial_local(scene_.rig(),&initial,error)||
                   !chain_driver_.load_frozen_target_transitions(hsd,scene_.rig(),chain->motion,clips,initial,error)||
                   !probe.bind(chain->sequence,chain->motion,chain_driver_,0,{},error))return false;
            }
            if(profile->cruise_entry&&!load_package_clip(*profile->cruise_entry,&package_locomotion_[2],error))return false;
            for(unsigned i=0;i<((profile->static_body()||profile->cruise_entry)?0u:
                              movement==BorgBattleMovement::Stationary?1u:profile->dash_disabled?3u:4u);++i)
                if(!load_package_clip(profile->locomotion[i],&package_locomotion_[i],error,
                       ((i==0&&profile->idle_authored_loop)||(i==1&&profile->walk_authored_loop))?
                            HsdBoneMotionLoadMode::NativeLocomotionLoop:HsdBoneMotionLoadMode::Strict))return false;
            if(profile->walk_cycle&&package_locomotion_[1].end_frame!=f32(profile->walk_cycle->end))
                return fail("Borg gameplay: walk cycle must match the bound walk clip end");
            if(profile->walk_stop&&package_locomotion_[0].end_frame!=f32(profile->walk_stop->end))
                return fail("Borg gameplay: walk stop must match the bound idle clip end");
            if(profile->walk_brake&&profile->walk_brake->separate){
                const auto& part=*profile->walk_brake->separate;
                if(!load_package_clip(part.clip,&package_brake_,error))return false;
                if(package_brake_.end_frame!=f32(part.end))
                    return fail("Borg gameplay: walk brake must match the separate clip end");
            }
            if(profile->idle_wrap_end_exclusive){
                const f32 end=package_locomotion_[0].end_frame;
                if(!std::isfinite(end)||end<1||end!=std::floor(end))
                    return fail("Borg gameplay: end-exclusive idle needs a positive integral end sample");
            }
            if(const auto& scale=profile->idle_joint_translation_scale;scale){
                const auto& rig=scene_.rig();
                const auto& idle=package_locomotion_[0];
                if(!rig.binding.has_identity(scale->joint)||scale->joint>=idle.bones.size())
                    return fail("Borg gameplay: idle translation joint outside the exact rig");
                const auto at=std::find(rig.order.begin(),rig.order.end(),scale->joint)-rig.order.begin();
                bool active=false;
                for(unsigned lane=0;lane<4;++lane)
                    if((rig.lane_mask&(1u<<lane))&&at>=rig.cuts[lane]&&at<rig.cuts[lane+1])active=true;
                unsigned keyed=0;
                for(const auto& track:idle.bones[scale->joint].tracks)
                    if(track.channel>=5&&track.channel<=7)keyed|=1u<<track.channel;
                if(!active||keyed!=kCharacterKeyedXyz)
                    return fail("Borg gameplay: idle translation joint needs active keyed XYZ");
            }
            for(unsigned i=0;i<profile->directional_dash.size();++i)
                if(const auto& clip=profile->directional_dash[i];clip&&!load_package_clip(*clip,&package_locomotion_[4+i],error))return false;
            for(unsigned i=0;i<profile->ground_dash.size();++i)
                if(const auto& timing=profile->ground_dash[i];timing&&
                   (timing->end_frame()>package_locomotion_[3+i].end_frame||
                    (profile->step_dash&&timing->end_frame()!=package_locomotion_[3+i].end_frame)))
                    return fail("Borg gameplay: ground dash timing incompatible with clip end");
            if(profile->air_dash_clip&&(!load_package_clip(*profile->air_dash_clip,&package_locomotion_[7],error)||
               package_locomotion_[7].end_frame<f32(profile->air_dash_start)))return fail("Borg gameplay: air dash clip or start refused");
            if(const auto& drive=profile->air_dash_drive;drive){
                const auto end=package_locomotion_[7].end_frame;
                if(profile->air_dash_start>=end||(drive->hold_frame?*drive->hold_frame>end:drive->loop_start>=end))
                    return fail("Borg gameplay: air dash playback outside the exact clip");
            }
            if(const auto& windup=profile->air_dash_windup;windup&&!load_package_clip(windup->clip,&package_locomotion_[10],error))
                return false;
            if(const auto& recovery=profile->air_dash_recovery;recovery){
                if(!load_package_clip(recovery->clip,&package_locomotion_[11],error))return false;
                if(package_locomotion_[11].end_frame!=recovery->end_frame)
                    return fail("Borg gameplay: air dash recovery needs the exact clip end");
            }
            if(const auto& follow=profile->air_dash_recovery_followup;follow&&
               package_locomotion_[2].end_frame!=follow->end_frame)
                return fail("Borg gameplay: air dash recovery followup needs the exact air clip end");
            if(const auto& clips=profile->ground_jump_clips;clips){
                for(unsigned i=0;i<clips->size();++i)
                    if(!load_package_clip((*clips)[i],&package_locomotion_[12+i],error))return false;
            }
            if(const auto& c=profile->metered_lift_clips;c){
                if(!load_package_clip(c->takeoff,&package_locomotion_[8],error)||
                   !load_package_clip(c->rise,&package_locomotion_[12],error)||
                   !load_package_clip(c->fall,&package_locomotion_[13],error)||
                   package_locomotion_[8].end_frame!=c->takeoff_end||package_locomotion_[13].end_frame!=c->fall_end)
                    return fail("Borg gameplay: metered lift needs exact takeoff and fall clips");
            }
            if(const auto& r=profile->metered_relaunch_clips;r&&
               (!load_package_clip(r->opening,&package_locomotion_[14],error)||package_locomotion_[14].end_frame!=r->end))
                return fail("Borg gameplay: metered relaunch opening clip or end refused");
            if((profile->takeoff_clip&&!load_package_clip(*profile->takeoff_clip,&package_locomotion_[8],error))||
               (profile->landing_clip&&!load_package_clip(*profile->landing_clip,&package_locomotion_[9],error)))return false;
            if(profile->landing_end&&package_locomotion_[9].end_frame!=profile->landing_end)
                return fail("Borg gameplay: landing sequence differs from its clip end");
            if(const auto& recovery=profile->area_reaction_recovery;recovery)
                for(unsigned i=0;i<package_recovery_clips_.size();++i){
                    const auto& window=recovery->windows[i];
                    if(!load_package_clip(window.clip,&package_recovery_clips_[i],error))return false;
                    if(window.last>package_recovery_clips_[i].end_frame)
                        return fail("Borg gameplay: area reaction recovery window exceeds the exact clip");
                }
            // The authored movement component uses discrete raw clips; it
            // neither inherits a retail lane map nor looks up a retail ID.
            torso_=kHsdNoBone;
            const auto& rig=scene_.rig();
            for(unsigned j=rig.cuts[0];j<rig.cuts[1];++j){
                const auto bone=rig.order[j],parent=rig.binding.bones[bone].parent;
                if(parent!=kHsdNoBone&&std::find(rig.order.begin()+rig.cuts[0],rig.order.begin()+rig.cuts[1],parent)==rig.order.begin()+rig.cuts[1]){
                    if(torso_!=kHsdNoBone){torso_=kHsdNoBone;break;}
                    torso_=bone;
                }
            }
        }
        ready_=false; // only the complete package can publish, even after the legacy body bind
        if(profile->target_anchor&&!scene_.rig().binding.has_identity(profile->target_anchor->bone))
            return fail("Borg gameplay: target anchor outside the bound rig");
        if(profile->ground_pose&&!borg_ground_legs_bind(profile->ground_legs,scene_.rig()))
            return fail("Borg gameplay: ground legs must bind exact terminal rig chains under bone one");
        if(const auto& look=profile->pose_look;look){
            const auto& rig=scene_.rig();
            if(!rig.binding.has_identity(look->joint)||!rig.binding.has_identity(look->reference)||
               look->joint==torso_)
                return fail("Borg gameplay: look joints need an exact rig and a separate driven joint");
        }
        if(const auto& landing=profile->area_reaction_landing;landing){
            const auto& binding=scene_.rig().binding;
            for(const auto bone:{u8(1),landing->body_probe,landing->feet[0],landing->feet[1]})
                if(!binding.has_identity(bone))return fail("Borg gameplay: area reaction landing joint outside the bound rig");
        }
        for(const auto& receiver:profile->area_receivers)
            if(!receiver.collider_root_y&&receiver.bone>=scene_.rig().binding.bones.size())
                return fail("Borg gameplay: area receiver bone outside the bound rig");
        for(const auto& shape:profile->push_volumes)
            if(!scene_.rig().binding.has_identity(shape.bone))
                return fail("Borg gameplay: push volume outside the bound rig");
        for(const auto& shape:profile->wall_spheres)
            if(!shape.collider_root_y&&!scene_.rig().binding.has_identity(shape.bone))
                return fail("Borg gameplay: wall sphere outside the bound rig");
        if(std::any_of(profile->moves.begin(),profile->moves.end(),[](const auto& move){return !move.static_pose;})&&
           (!(scene_.rig().lane_mask&1u)||scene_.rig().cuts[0]==scene_.rig().cuts[1]))
            return fail("Borg gameplay: action clips require a bound upper lane");
        if(profile->moves.size()>package_moves_.size())return fail("Borg gameplay: action clip budget");
        if(!profile->part_slots.empty()){
            AttachmentModelBank parts;
            HsdRecordAnimationBank animations;
            const bool prepared=!profile->part_materials.empty()||!profile->static_part_hierarchies.empty();
            if(prepared&&(hsd.size>(4u<<20)||!animations.load(hsd,error,true)))return false;
            const auto under_budget=[&](){return animated_parts_.size()+part_records_.size()+static_parts_.size()<kBorgBattlePartRecords;};
            const auto bind=[&](u8 slot,u16 record){
                if(!record)return true;
                if(std::find(profile->static_part_hierarchies.begin(),profile->static_part_hierarchies.end(),record)!=profile->static_part_hierarchies.end()){
                    if(static_parts_.contains(record))return true;
                    if(!under_budget())return false;
                    auto& part=static_parts_[record];
                    if(!part.load_compact_static(animations,record,error)||!part.request(0,0,error))return false;
                    part.set_enabled(true);return true;
                }
                const auto material=std::find_if(profile->part_materials.begin(),profile->part_materials.end(),
                    [record](const auto& m){return m.record==record;});
                if(material!=profile->part_materials.end()){
                    const auto key=std::pair{slot,record};
                    if(animated_parts_.contains(key))return true;
                    if(!under_budget())return false;
                    auto& part=animated_parts_[key];part.clip=*material;
                    const u16 period=material->playback==BorgPartMaterialPlayback::Loop&&!material->first?material->last+1:0;
                    if(!part.scene.load_compact_textures(animations,record,2,0,material->clip,error,period)||
                       !part.scene.supports_material_window(material->last))return false;
                    part.scene.set_enabled(true);
                    return true;
                }
                if(part_records_.contains(record))return true;
                if(!parts.ready()&&!(prepared?parts.load_prepared(animations,error):parts.load(hsd,error)))return false;
                return under_budget()&&part_records_[record].load_shared(parts,record,error);
            };
            const auto& bones=scene_.rig().binding.bones;
            const auto mount_bound=[&](const BorgBattlePartSlot& slot,u8 bone){
                return bone<bones.size()&&(slot.basis<BorgPartBasis::ParentAligned||bones[bone].parent<bones.size());
            };
            for(u8 i=0;i<profile->part_slots.size();++i){
                const auto& slot=profile->part_slots[i];
                if(!mount_bound(slot,slot.bone)||!bind(i,slot.record))
                    return fail("Borg gameplay: unbound bone or unavailable rigid part-record for "+slot.id);
            }
            for(const auto& move:profile->moves)for(const auto& swap:move.part_swaps){
                if(swap.bone&&!mount_bound(profile->part_slots[swap.slot],*swap.bone))
                    return fail("Borg gameplay: unbound part-swap bone for "+move.id);
                if(!bind(swap.slot,swap.record))return fail("Borg gameplay: unavailable part-swap record or material clip for "+move.id);
            }
        }
        if(profile->air_dash_ring&&!scene_.rig().binding.has_identity(profile->air_dash_ring->joint))
            return fail("Borg gameplay: unbound air dash ring joint");
        for(unsigned i=0;i<profile->moves.size();++i){
            const auto& move=profile->moves[i];
            if(const auto aim=move.joint_aim();aim&&!scene_.rig().binding.has_identity(aim->joint))
                return fail("Borg gameplay: unbound aim joint for "+move.id);
            if(move.air_strike&&!scene_.rig().binding.has_identity(move.air_strike->joint))
                return fail("Borg gameplay: unbound flight pitch joint for "+move.id);
            if(move.strike_ring&&!scene_.rig().binding.has_identity(move.strike_ring->joint))
                return fail("Borg gameplay: unbound strike ring joint for "+move.id);
            const auto bound=[&](const BorgBattleMelee& window){
                for(const auto& v:window.volumes)
                    if(!scene_.rig().binding.has_identity(v.shape.bone))return false;
                return true;
            };
            if((move.melee&&!bound(*move.melee))||!std::all_of(move.extra_melee.begin(),move.extra_melee.end(),bound))
                return fail("Borg gameplay: unbound swing bone for "+move.id);
            for(const auto& arc:move.slash_arcs)
                if(!scene_.rig().binding.has_identity(arc.joint))return fail("Borg gameplay: unbound trail bone for "+move.id);
            if(move.field&&move.field->socket&&move.field->socket->bone>=scene_.rig().binding.bones.size())
                return fail("Borg gameplay: unbound field-socket bone for "+move.id);
            // An action with the authored loop bit samples one bounded
            // window; unlike locomotion it never wraps on the native clock.
            const auto action_mode=move.pose_authored_loop_window?HsdBoneMotionLoadMode::NativeActionLoopWindow:HsdBoneMotionLoadMode::Strict;
            const unsigned freeze=move.walk_aim?move.walk_aim->upper_blend:move.both_blend;
            const auto required_end=move.turning_volley?unsigned(move.turning_volley->shot_end):
                move.pose_start+(move.pose_followup?unsigned(move.pose_followup->frame-1):
                move.pose_authored_loop_window?unsigned(move.duration-1):move.last_marker()-std::min(move.last_marker(),freeze));
            if(!move.static_pose&&(!load_package_clip(move.clip,&package_moves_[i],error,action_mode)||
               (move.pose_segments.empty()&&package_moves_[i].end_frame<f32(required_end))))
                 return fail("Borg gameplay: unavailable action clip or active frame outside clip for "+move.id);
            package_segments_[i].clear();
            if(move.driven_strike()&&package_moves_[i].end_frame!=move.duration-1)
                return fail("Borg gameplay: driven strike differs from its clip end for "+move.id);
            if(move.step_strike&&package_moves_[i].end_frame!=move.duration-2)
                return fail("Borg gameplay: step strike differs from its clip end for "+move.id);
            for(const auto& segment:move.pose_segments){
                HsdBoneMotionClip clip;
                if(!load_package_clip(segment.clip,&clip,error,action_mode)||
                   f32(segment.start_frame)>clip.end_frame)
                    return fail("Borg gameplay: unavailable pose-segment clip or start frame for "+move.id);
                package_segments_[i].push_back(std::move(clip));
            }
            if(move.rush&&move.rush->tail&&package_segments_[i].back().end_frame!=move.rush->tail->end_frame)
                return fail("Borg gameplay: rush rest end differs from its clip for "+move.id);
            if(move.air_strike&&package_segments_[i].front().end_frame!=
               move.pose_segments.back().start-move.pose_segments.front().blend-1)
                return fail("Borg gameplay: air strike transition differs from its clip end for "+move.id);
            if(move.shot_phases)for(unsigned k=0;k<3;++k)
                if(package_segments_[i][k].end_frame!=move.shot_phases->ends[k])
                    return fail("Borg gameplay: shot phase end differs from its clip for "+move.id);
            if(const auto& sounds=profile->neutral_motion_sounds;sounds&&sounds->move==move.id&&
               package_moves_[i].end_frame!=sounds->end_frame)return fail("motion sound clock differs from action clip");
            if(freeze){
                const auto& rig=scene_.rig();
                if(rig.lane_mask!=3||rig.cuts[1]==rig.cuts[2]||rig.cuts[2]!=rig.binding.bones.size()||torso_==kHsdNoBone)
                    return fail("Borg gameplay: split action requires two bound lanes and one upper root");
                if(move.walk_aim)for(unsigned j=0;j<3;++j){
                    auto& clip=package_aim_clips_[i][j];
                    if(!load_package_clip(move.walk_aim->clips[j],&clip,error)||clip.end_frame!=package_moves_[i].end_frame)
                        return fail("Borg gameplay: walking aim clip or end frame mismatch");
                }
            }
            if(const auto& v=move.turning_volley;v&&
               (!load_package_clip(v->windup,&package_followups_[i],error)||
                package_followups_[i].end_frame!=v->windup_end||package_moves_[i].end_frame!=v->shot_end))
                return fail("Borg gameplay: turning-volley clip clocks disagree for "+move.id);
            if(const auto& follow=move.pose_followup;follow&&
               (!load_package_clip(follow->clip,&package_followups_[i],error)||
                package_followups_[i].end_frame<f32(follow->start+move.duration-1-follow->frame)))
                return fail("Borg gameplay: unavailable exact follow-up clip or incomplete follow-up window for "+move.id);
            for(const auto& spin:move.part_spins)
                if(spin.bone>=scene_.rig().binding.bones.size())
                    return fail("Borg gameplay: unbound part-spin bone for "+move.id);
            for(const auto& scroll:move.part_scrolls)
                if(!scene_.supports_texture_scroll(scroll.bone,scroll.axis))
                    return fail("Borg gameplay: part-scroll needs explicit repeating texture coordinates for "+move.id);
            auto& parts=package_parts_[i];
            parts.clear();
            for(const auto& part:move.part_motions){
                HsdBoneMotionClip clip;
                if(part.bone>=scene_.rig().binding.bones.size()||!load_package_clip(part.clip,&clip,error)||
                   clip.bones[part.bone].tracks.empty()||clip.end_frame<f32(u32(part.first)+part.count-1))
                    return fail("Borg gameplay: unavailable decorative clip or bone for "+move.id);
                parts.push_back(std::move(clip));
            }
        }
        for(const auto& shot:profile->projectiles){
            if(shot.socket&&shot.socket->bone>=scene_.rig().binding.bones.size())
                return fail("Borg gameplay: unbound origin bone for "+shot.id);
            for(const auto& p:{shot.placement_launch,shot.placement_launch_even})
                if(p&&(!scene_.rig().binding.has_identity(p->point_bone)||!scene_.rig().binding.has_identity(p->direction_bone)))
                    return fail("Borg gameplay: unbound placement point or direction bone for "+shot.id);
        }
        for(const auto& fx:profile->movement_fx)
            if(fx.bone>=scene_.rig().binding.bones.size())
                return fail("Borg gameplay: unbound movement effect bone for "+fx.id);
        scene_.set_ground_offset(profile->pose_ground_offset);
        package_profile_=std::move(profile);ready_=true;return true;
    }
    // Explicit no-combat walk lab. Uses the same pose and body renderer as
    // Battle Test, but accepts no gameplay definition or source actor.
    bool load_provisional_walk(ByteView model,ByteView prefix,ByteView motions,
                               const std::array<BattleMvpMotionChoice,2>& roles,std::string* error,
                               const ProvisionalBorgJumpClips* jump=nullptr,std::span<const CharacterPreviewMount> mounts={},
                               const ProvisionalBorgDashClips* dash=nullptr,const ProvisionalBorgAirDashClips* air_dash=nullptr,
                               const ProvisionalBorgGlideClips* glide=nullptr,bool cruise=false,
                               const BattleMvpMotionChoice* cruise_entry=nullptr){
        NativeBattleMvpBorg next;
        HsdRecordAnimationBank bank;
        std::vector<u8> pose;
        if(!bank.load(model,error,true,HsdStaticMaterialPolicy::BodyInspection)||
           !character_pose_whole_body_profile(model,prefix,&pose,error)||
           !next.scene_.load_preview_with_record_bank(bank,prefix,{pose.data(),pose.size()},error,
                                                        CharacterModelScene::Inspection::ProvisionalWalk,mounts))return false;
        if((cruise&&(bool(motions.size)!=bool(cruise_entry)||jump||dash||air_dash||glide))||(!cruise&&cruise_entry)){
            if(error)*error="cruise lab: exact body and motion policy required";
            return false;
        }
        if(cruise&&!cruise_entry){
            next.provisional_walk_=next.provisional_cruise_=next.ready_=true;
            next.reset_control_test_pose();*this=std::move(next);return true;
        }
        if(!character_motion_bank_load(motions,&next.bank_,error))return false;
        auto bind=[&](NativeBorgMotion role,BattleMvpMotionChoice key,
                      HsdBoneMotionLoadMode mode=HsdBoneMotionLoadMode::InspectAuthoredLoop){
            CharacterMotionSelection selected;
            if(!character_motion_select(next.bank_,key.group,key.choice,&selected,error)||selected.fallback){
                if(error&&selected.fallback)*error="movement lab: exact mapped clips required";
                return false;
            }
            if(!hsd_bone_motion_load(selected.archive,next.scene_.rig().binding,&next.clips_[unsigned(role)],error,mode))return false;
            next.stride_[unsigned(role)]=120; // native presentation cadence, not retail scale
            return true;
        };
        if(cruise_entry){
            if(!bind(NativeBorgMotion::LabCruise,*cruise_entry,HsdBoneMotionLoadMode::Strict))return false;
            next.provisional_walk_=next.provisional_cruise_=next.provisional_animated_cruise_=next.ready_=true;
            next.reset_control_test_pose();*this=std::move(next);return true;
        }
        if(!bind(NativeBorgMotion::Idle,roles[0])||!bind(NativeBorgMotion::Walk,roles[1]))return false;
        if(jump&&(!bind(NativeBorgMotion::Takeoff,jump->takeoff)||!bind(NativeBorgMotion::Fall,jump->air)||
                  !bind(NativeBorgMotion::Land,jump->land)))return false;
        if(dash&&(!bind(NativeBorgMotion::DashForward,dash->forward)||!bind(NativeBorgMotion::DashLeft,dash->left)||
                  !bind(NativeBorgMotion::DashBackward,dash->backward)||!bind(NativeBorgMotion::DashRight,dash->right)))return false;
        if(air_dash&&(!jump||!bind(NativeBorgMotion::LabAirWindup,air_dash->windup)||
                      !bind(NativeBorgMotion::AirDash,air_dash->burst)||!bind(NativeBorgMotion::LabAirRecovery,air_dash->recovery)))return false;
        if(air_dash){
            constexpr std::array phase{NativeBorgMotion::LabAirWindup,NativeBorgMotion::AirDash,NativeBorgMotion::LabAirRecovery};
            for(unsigned i=0;i<phase.size();++i){
                const auto role=unsigned(phase[i]), start=unsigned(air_dash->starts[i]);
                if(start>600||f32(start)>next.clips_[role].end_frame){
                    if(error)*error="air dash lab: declared start outside exact clip";
                    return false;
                }
                next.lab_start_frames_[role]=u16(start);
            }
        }
        if(glide&&(!jump||air_dash||!bind(NativeBorgMotion::LabGlideEntry,glide->entry)||!bind(NativeBorgMotion::LabGlide,glide->held)))return false;
        next.provisional_jump_=jump!=nullptr;
        next.provisional_dash_=dash!=nullptr;
        next.provisional_air_dash_=air_dash!=nullptr;
        next.provisional_glide_=glide!=nullptr;
        next.provisional_walk_=next.ready_=true;next.reset_control_test_pose();
        *this=std::move(next);return true;
    }
    bool update(const BattleMvpActor& actor,u32 tick,std::string* error,const IBattleMvpTerrain* terrain=nullptr){
        if(package_profile_&&(package_profile_->ground_pose||package_profile_->pose_look)){
            if(error)*error="Borg gameplay: grounded/look pose requires a round-bound view";
            return false;
        }
        return update_bound_pose(actor,tick,error,terrain);
    }
private:
    bool update_bound_pose(const BattleMvpActor& actor,u32 tick,std::string* error,const IBattleMvpTerrain* terrain,
                           std::optional<BattleAreaPoseLease> retention={},bool look_tail_reset=false,bool area_flight=false){
        package_pose_held_=false;
        if(!ready_||actor.model!=model_id_||actor.source_ground_motion){presentation_ready_=false;if(error)*error="native Borg: accepted source pose required for source movement";return false;}
        if(package_profile_&&package_profile_->movement!=BorgBattleMovement::NormalGRed)
            return update_package(actor,tick,error,terrain,retention,look_tail_reset,area_flight);
        if(provisional_cruise_&&(actor.grounded||actor.attack_ticks||actor.dash_ticks)){
            presentation_ready_=false;if(error)*error="cruise lab requires an airborne no-combat pose";return false;
        }
        if(provisional_cruise_&&!provisional_animated_cruise_){
            presentation_ready_=false;
            CharacterLocalPose local;CharacterPoseFrame frame;
            const auto root=mat4_multiply(mat4_translation(actor.position.data()),mat4_rotation_y(std::atan2(actor.facing.x,actor.facing.z)));
            if(!character_pose_initial_local(scene_.rig(),&local,error)||!character_pose_initial_frame(scene_.rig(),root,&frame,error)||
               !character_pose_direct_world(scene_.rig(),local,frame,&world_,error)||!scene_.set_world_pose(world_,{},error))return false;
            base_=unsigned(actor.package_boosting?NativeBorgMotion::LabBoost:NativeBorgMotion::LabCruise);
            presentation_ready_=true;return true;
        }
        if(provisional_walk_&&((!actor.grounded&&!provisional_jump_&&!provisional_cruise_)||actor.attack_ticks||
           (actor.dash_ticks&&(actor.dash_airborne?(!provisional_air_dash_||actor.grounded):(!provisional_dash_||!actor.grounded)))||
           ((actor.lab_air_windup_ticks||actor.lab_air_recovery_ticks)&&(!provisional_air_dash_||actor.grounded))||
           (actor.lab_gliding&&(!provisional_glide_||actor.grounded)))){
            presentation_ready_=false;if(error)*error="movement lab: state outside admitted movement roles";return false;
        }
        const auto motion=provisional_cruise_?NativeBorgMotion::LabCruise:
            provisional_air_dash_&&actor.lab_air_windup_ticks?NativeBorgMotion::LabAirWindup:
            provisional_air_dash_&&actor.lab_air_recovery_ticks?NativeBorgMotion::LabAirRecovery:
            provisional_air_dash_&&actor.dash_ticks&&actor.dash_airborne?NativeBorgMotion::AirDash:
            provisional_dash_&&actor.dash_ticks?native_borg_ground_dash_motion(actor.dash_motion):
            provisional_glide_&&actor.lab_gliding?(actor.lab_glide_entry_ticks?NativeBorgMotion::LabGlideEntry:NativeBorgMotion::LabGlide):
            provisional_jump_&&!actor.grounded?
            (actor.takeoff_ticks?NativeBorgMotion::Takeoff:NativeBorgMotion::Fall):
            provisional_jump_&&actor.landing_ticks?NativeBorgMotion::Land:native_borg_select_motion(actor,map_);
        const unsigned base=unsigned(motion);
        const unsigned upper=actor.attack_ticks?2:base;
        if(presentation_ready_&&scene_.ready()&&tick==last_tick_&&base==base_&&upper==upper_&&actor.position==last_position_&&actor.facing==last_facing_&&actor.upper_body_yaw==last_aim_yaw_&&actor.reaction_yaw==last_reaction_yaw_&&actor.reaction_pitch==last_reaction_pitch_)return true;
        presentation_ready_=false;
        const bool reset=last_tick_==std::numeric_limits<u32>::max()||tick<last_tick_;
        const u32 elapsed=reset?0:tick-last_tick_;
        if(reset||base!=base_)clock_=0;else clock_+=elapsed;
        if(reset||upper!=upper_)attack_clock_=0;else attack_clock_+=elapsed;
        const bool locomotion=base==1;
        f64 body_time=locomotion?actor.travel_distance/stride_[base]*(u32(clips_[base].end_frame)+1):clock_;
        const auto start_frame=lab_start_frames_[base];
        const auto phase_time=[&](unsigned ticks,unsigned duration){
            return start_frame+native_borg_phase_time(ticks,duration,clips_[base].end_frame-start_frame);
        };
        if(actor.dash_ticks&&(map_.user_classified||provisional_dash_||provisional_air_dash_))body_time=phase_time(actor.dash_ticks,actor.dash_duration);
        else if(motion==NativeBorgMotion::LabAirWindup)body_time=phase_time(actor.lab_air_windup_ticks,BattleMvpActor::lab_air_windup);
        else if(motion==NativeBorgMotion::LabAirRecovery)body_time=phase_time(actor.lab_air_recovery_ticks,BattleMvpActor::lab_air_recovery);
        else if(motion==NativeBorgMotion::LabGlideEntry)body_time=native_borg_phase_time(actor.lab_glide_entry_ticks,BattleMvpActor::lab_glide_entry,clips_[base].end_frame);
        else if(motion==NativeBorgMotion::Land)body_time=native_borg_phase_time(actor.landing_ticks,BattleMvpActor::landing_duration,clips_[base].end_frame);
        else if(motion==NativeBorgMotion::Takeoff)body_time=native_borg_phase_time(actor.takeoff_ticks,BattleMvpActor::takeoff_duration,clips_[base].end_frame);
        HsdBoneMotionSample body_a,body_b,upper_a,upper_b;f32 body_fraction=0,upper_fraction=0;
        if(!sample(base,body_time,native_borg_motion_loops(motion),&body_a,&body_b,&body_fraction,error))return false;
        if(upper!=base&&!sample(upper,attack_clock_,false,&upper_a,&upper_b,&upper_fraction,error))return false;
        std::array<CharacterPoseLane,4> lanes;
        for(unsigned lane=0;lane<4;++lane){
            const bool attack=lane==0&&upper!=base;const auto* a=attack?&upper_a:&body_a;const auto* b=attack?&upper_b:&body_b;const f32 fraction=attack?upper_fraction:body_fraction;
            lanes[lane].current=fraction>0?b:a;if(fraction>0){lanes[lane].previous=a;lanes[lane].previous_weight=1-fraction;}
        }
        CharacterLocalPose local;CharacterPoseFrame frame;
        if(!character_pose_sample(scene_.rig(),lanes,&local,error))return false;
        for(unsigned lane=0;lane<4;++lane)if(scene_.rig().lane_mask&(1u<<lane)){
            const unsigned index=lane==0?upper:base,old_index=lane==0?upper_:base_;
            const bool lab_air_phase=provisional_air_dash_&&(motion==NativeBorgMotion::LabAirWindup||
                motion==NativeBorgMotion::AirDash||motion==NativeBorgMotion::LabAirRecovery);
            const f32 blend_ticks=lab_air_phase||motion==NativeBorgMotion::LabGlideEntry?2.f:
                native_borg_motion_blend_ticks(NativeBorgMotion(index),map_.user_classified);
            if(reset)blend_remaining_[lane]=0;
            else if(index!=old_index&&!displayed_.bones.empty()){blend_from_[lane]=displayed_;blend_remaining_[lane]=blend_ticks;}
            else blend_remaining_[lane]=std::max(0.f,blend_remaining_[lane]-f32(elapsed));
            if(blend_remaining_[lane]>0&&!character_pose_detail::blend_lane(scene_.rig(),lane,blend_remaining_[lane]/blend_ticks,blend_from_[lane].bones,local.bones))return false;
        }
        const auto root=mat4_multiply(mat4_translation(actor.position.data()),mat4_rotation_y(std::atan2(actor.facing.x,actor.facing.z)));
        if(!character_pose_initial_frame(scene_.rig(),root,&frame,error))return false;
        if(provisional_walk_)apply_reaction_pose(actor,frame);
        else apply_reaction_angles(actor,frame);
        if(!character_pose_direct_world(scene_.rig(),local,frame,&world_,error)||!scene_.set_world_pose(world_,{},error))return false;
        displayed_=std::move(local);base_=base;upper_=upper;last_tick_=tick;last_position_=actor.position;last_facing_=actor.facing;last_aim_yaw_=actor.upper_body_yaw;last_reaction_yaw_=actor.reaction_yaw;last_reaction_pitch_=actor.reaction_pitch;
        source_pose_active_=false;source_frame_scope_.reset();presentation_ready_=true;return true;
    }
public:
    bool animation_seed(const BattleMvpActor& actor,u32 tick,NativeBorgAnimationSeed* out)const{
        if(!out||!ready_||!presentation_ready_||!scene_.ready()||actor.source_ground_motion||actor.model!=0x615||model_id_!=0x615||
           tick!=last_tick_||actor.position!=last_position_||actor.facing!=last_facing_)return false;
        *out={scene_.rig(),displayed_,scene_.instance_binding(),tick,0,0,actor.position,actor.facing,{}};return true;
    }
    void refuse_source_pose(){presentation_ready_=false;}
    void reset_control_test_pose(){
        presentation_ready_=false;source_pose_active_=false;package_pose_held_=false;source_frame_scope_.reset();
        active_parts_={};mount_turns_={};trailing_chain_={};
        retained_area_={};retained_local_={};walk_from_={};stop_from_={};action_from_={};
        air_from_={};air_from_tick_.reset();held_live_={};
        prepared_look_={};published_look_={};
        ground_inlet_=ground_velocity_=0;
        last_tick_=std::numeric_limits<u32>::max();
    }
    bool update_source_pose(const NativeBattleMvp& accepted,const NativeBorgSourcePose& source,std::string* error){
        return update_source_pose(0,accepted,source,error);
    }
    bool update_source_pose(unsigned index,const NativeBattleMvp& accepted,const NativeBorgSourcePose& source,std::string* error){
        if(index>=accepted.actor_count())return false;
        const auto& actor=accepted.actors()[index];const auto tick=accepted.tick();
        presentation_ready_=false;package_pose_held_=false;
        const auto owned=source.frame_scope.lock();const auto binding=scene_.instance_binding();
        if(!ready_||!owned||!binding||source.binding.lock()!=binding||owned->binding_.lock()!=binding||
           !accepted.motion_receipt_current(source.receipt,index)||!accepted.motion_receipt_current(owned->receipt_,index)||
           !actor.source_ground_motion||model_id_!=0x615||actor.model!=0x615){
            if(error)*error="native Borg source pose: foreign/reloaded model binding";
            return false;
        }
        CharacterPoseFrame frame;CharacterWorldPose world;
        const auto root=mat4_multiply(mat4_translation(actor.position.data()),mat4_rotation_y(std::atan2(actor.facing.x,actor.facing.z)));
        CharacterLocalPose overlay;
        const auto* local=&owned->local_;
        if(!character_pose_initial_frame(scene_.rig(),root,&frame,error))return false;
        if(actor.package_move!=BorgBattleActionState::none){
            overlay=*local;local=&overlay;
            if(!apply_package_action(actor,tick,&overlay,&frame,error))return false;
        }
        if(!character_pose_direct_world(scene_.rig(),*local,frame,&world,error)||
           !present_package_pose(actor,tick,*local,frame,world,error))return false;
        world_=std::move(world);displayed_=*local;last_tick_=tick;last_position_=actor.position;last_facing_=actor.facing;last_aim_yaw_=actor.upper_body_yaw;
        last_reaction_yaw_=actor.reaction_yaw;last_reaction_pitch_=actor.reaction_pitch;
        source_pose_active_=true;source_frame_scope_=source.frame_scope;presentation_ready_=true;return true;
    }
    bool observe_source_world_matrices(const NativeBattleMvp& world,NativeGRedPracticeWorldMatrices* out)const{
        if(!out||!current_source_frame(world)||world_.matrices.size()<=7)return false;
        *out={last_tick_,world_.matrices[0],world_.matrices[7]};return true;
    }
    bool source_pose_published(const NativeBattleMvp& world,const NativeBorgSourcePose& pose)const{
        const auto published=current_source_frame(world);
        return published&&pose.frame_scope.lock()==published&&pose.binding.lock()==scene_.instance_binding()&&
            world.motion_receipt_current(pose.receipt);
    }
    std::weak_ptr<const CharacterModelBinding> render_binding()const{return scene_.instance_binding();}
    void upload(RenderEngine& render,u32 base){
        scene_.upload_textures_shared(render,base);
        for(auto& pair:part_records_)pair.second.upload_textures_shared(render,base);
        for(auto& pair:animated_parts_)pair.second.scene.upload_textures_shared(render,base);
        for(auto& pair:static_parts_)pair.second.upload_textures_shared(render,base);
    }
    // Admission helper for one pending normal reserve. Static hierarchy
    // parts, animated/material parts and effect owners need their own
    // declared lease and are not treated as ordinary rigid records.
    bool pending_reserve_texture_scope()const{
        if(!ready_||!package_profile_||!reserve_body_profile(*package_profile_)||
           !package_profile_->body_mounts.empty()||!package_profile_->movement_fx.empty()||package_profile_->walk_pulse||
           package_profile_->trailing_chain||!animated_parts_.empty()||!static_parts_.empty()||
           !package_profile_->part_materials.empty()||!package_profile_->static_part_hierarchies.empty())return false;
        if(part_records_.size()>=16)return false;
        auto textures=scene_.asset().scene.textures.size();
        for(const auto& [record,part]:part_records_){
            (void)record;
            textures+=part.scene_.scene().textures.size();
        }
        return textures&&textures<=2000;
    }
    bool upload_pending_reserve_textures(RenderEngine& render,RenderOwnedTextureLease& lease){
        if(!pending_reserve_texture_scope())return false;
        std::vector<MenuScene*> scenes{&scene_.scene_};
        for(auto& [record,part]:part_records_){
            (void)record;
            scenes.push_back(&part.scene_);
        }
        return MenuScene::upload_texture_group_owned(render,lease,scenes);
    }
    unsigned draw(RenderEngine& render,const Camera& camera,unsigned* parts_issued=nullptr,unsigned* body_issued=nullptr){
        if(!drawable())return 0;
        const auto count=scene_.draw(render,camera);
        if(body_issued)*body_issued+=count;
        unsigned parts=0;
        for(unsigned i=0;i<active_parts_.size();++i)if(active_parts_[i].record)parts+=draw_part(render,camera,i);
        if(parts_issued)*parts_issued+=parts;
        return count+parts;
    }
    bool bone_point(unsigned bone,const BattleMvpVec& offset,BattleMvpVec* out)const{
        if(!ready_||!presentation_ready_||(source_pose_active_&&source_frame_scope_.expired())||!scene_.ready()||!out||bone>=world_.matrices.size())return false;
        mat4_transform_point(world_.matrices[bone],offset.data(),out->data());return true;
    }
    bool package_socket(const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,const BorgBattleSocket& spec,
                         const CharacterLocalPose* accepted_movement,BattleMvpVec* out,BattleMvpVec* resident_z=nullptr)const{
        CharacterWorldPose world;
        if(!out||spec.bone>=scene_.rig().binding.bones.size()||
           !sample_release_world(actor,tick,move,frame,accepted_movement,&world))return false;
        if(resident_z){
            if(world.matrices.empty()||!character_pose_detail::matrix(world.matrices[0]))return false;
            const auto& root=world.matrices[0];
            *resident_z={root.at(0,2),root.at(1,2),root.at(2,2)};
        }
        mat4_transform_point(world.matrices[spec.bone],spec.local.data(),out->data());return true;
    }
    bool package_socket_basis(const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,const BorgBattleSocket& spec,
                              BattleMvpVec* out,BattleMvpVec* axis_z,BattleMvpVec* axis_y)const{
        CharacterWorldPose world;
        if(!out||!axis_z||!axis_y||spec.bone>=scene_.rig().binding.bones.size()||
           !sample_release_world(actor,tick,move,frame,nullptr,&world))return false;
        const auto& matrix=world.matrices[spec.bone];
        mat4_transform_point(matrix,spec.local.data(),out->data());
        *axis_z={matrix.at(0,2),matrix.at(1,2),matrix.at(2,2)};
        *axis_y={matrix.at(0,1),matrix.at(1,1),matrix.at(2,1)};
        return true;
    }
    bool throw_socket(const BattleMvpActor& actor,u32 tick,u8 move,const BorgBattleSocket& spec,BattleThrowSocket* out)const{
        // The factory reads resident joint matrices before pose publication.
        // Use the preceding simulation visit's live world, never a held draw
        // or a resample with the new hand selector.
        if(!out||!ready_||!presentation_ready_||!package_profile_||!scene_.ready()||source_pose_active_||
           !tick||last_tick_!=tick-1||actor.model!=model_id_||actor.source_ground_motion||
           move>=package_profile_->moves.size()||!package_profile_->moves[move].throw_aim||
           move!=last_move_||actor.package_move!=move||actor.package_action_born!=last_action_born_||
           actor.package_frame!=last_frame_||spec.bone>=world_.matrices.size())return false;
        const auto& hand=world_.matrices[spec.bone];
        if(!character_pose_detail::matrix(hand))return false;
        mat4_transform_point(hand,spec.local.data(),out->point.data());
        out->hand_x={hand.at(0,0),hand.at(1,0),hand.at(2,0)};
        out->hand_z={hand.at(0,2),hand.at(1,2),hand.at(2,2)};
        // Native actor-base Z substitutes for the caller's +114 matrix.
        out->forward={last_facing_.x,0,last_facing_.z};
        return true;
    }
    bool bounds(BattleMvpVec* low,BattleMvpVec* high)const{
        if(!ready_||!presentation_ready_||(source_pose_active_&&source_frame_scope_.expired())||!low||!high||!scene_.ready())return false;
        *low={1e7f,1e7f,1e7f};*high={-1e7f,-1e7f,-1e7f};bool any=false;
        for(const auto& mesh:scene_.world_geometry().world_vertices)for(const auto& vertex:mesh){any=true;for(unsigned k=0;k<3;++k){(*low)[k]=std::min((*low)[k],vertex.position[k]);(*high)[k]=std::max((*high)[k],vertex.position[k]);}}
        return any;
    }
    bool package_pose_held()const{return presentation_ready_&&package_pose_held_;}
private:
    friend class NativeBattleMvpView;
    bool drawable()const{
        return ready_&&presentation_ready_&&(!source_pose_active_||!source_frame_scope_.expired());
    }
    unsigned draw_part(RenderEngine& render,const Camera& camera,unsigned i){
        const auto& slot=active_parts_[i];
        if(slot.hidden)return 0;
        if(const auto entry=static_parts_.find(slot.record);entry!=static_parts_.end())
            return entry->second.set_root_world(slot.transform.world,nullptr)?entry->second.draw(render,camera):0;
        if(const auto animated=animated_parts_.find({u8(i),slot.record});animated!=animated_parts_.end())
            return animated->second.scene.draw(render,camera);
        // Multiple slots can share this record. Publish the transform for
        // the queued instance immediately before its own draw.
        auto& part=part_records_.at(slot.record);
        const bool prepared=slot.flash?part.set_world_fade(slot.transform,*slot.flash,false,nullptr):
                                       part.set_world_static(slot.transform,nullptr);
        return prepared?part.draw(render,camera):0;
    }
    bool sample_release_world(const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,
                               const CharacterLocalPose* accepted_movement,CharacterWorldPose* out,
                               const IBattleMvpTerrain* terrain=nullptr,bool area_flight=false)const{
        if(!ready_||!package_profile_||actor.model!=model_id_||!presentation_ready_||tick!=last_tick_+1u||
           bool(accepted_movement)!=(package_profile_->movement==BorgBattleMovement::NormalGRed))return false;
        auto candidate=actor;candidate.package_move=move;candidate.package_frame=frame;
        candidate.upper_body_yaw=actor.walk_aim||actor.package_throw||actor.joint_aim?0:native_borg_aim_delta(actor.facing,actor.aim_facing);
        CharacterLocalPose local;
        if(accepted_movement)local=*accepted_movement;
        else if(!sample_package_local(candidate,tick,package_clock(candidate,tick),&local,nullptr))return false;
        return compose_package_world(candidate,tick,local,out,terrain,nullptr,false,area_flight);
    }
    bool package_placement_launch(const BattleMvpActor& actor,u32 tick,u8 move,u16 frame,
                                  const BorgBattlePlacementLaunch& spec,BattleMvpPlacementLaunch* out,
                                  const IBattleMvpTerrain* terrain,bool area_flight)const{
        CharacterWorldPose world;
        return out&&sample_release_world(actor,tick,move,frame,nullptr,&world,terrain,area_flight)&&
            native_borg_placement_launch_from_pose(scene_.rig(),world,spec,out);
    }
    bool package_area_landing_heights(BattleMvpActor actor,u32 tick,const BattleMvpVec& attempted,
                                      const IBattleMvpTerrain* terrain,const std::optional<BattleAreaPoseLease>& retention,
                                      bool area_flight,BattleMvpAreaLandingHeights* out)const{
        if(!out||!ready_||!package_profile_||!package_profile_->area_reaction_landing||!presentation_ready_||
           source_pose_active_||actor.source_ground_motion||actor.model!=model_id_||tick!=last_tick_+1u||actor.grounded)
            return false;
        actor.position=attempted;
        CharacterLocalPose local;CharacterWorldPose world;
        if(!sample_body_local(actor,tick,package_clock(actor,tick),retention,&local,nullptr)||
           !compose_package_world(actor,tick,local,&world,terrain,nullptr,bool(retention),area_flight))return false;
        const auto& spec=*package_profile_->area_reaction_landing;
        const auto& binding=scene_.rig().binding;
        const auto height=[&](u8 bone,f32* y){
            if(!binding.has_identity(bone)||bone>=world.matrices.size()||bone>=world.joint_offsets.size()||
               world.joint_offsets[bone]!=binding.bones[bone].joint_offset)return false;
            BattleMvpVec origin{},point;
            mat4_transform_point(world.matrices[bone],origin.data(),point.data());
            *y=point[1];return true;
        };
        BattleMvpAreaLandingHeights next;
        if(!height(1,&next.bone_one_y)||!height(spec.body_probe,&next.body_probe_y)||
           !height(spec.feet[0],&next.feet_y[0])||!height(spec.feet[1],&next.feet_y[1]))return false;
        *out=next;return true;
    }
    bool package_area_receivers(const BattleMvpActor& actor,u32 tick,std::span<BattleMvpAreaReceiverPoints> out,
                                 const IBattleMvpTerrain* terrain,std::optional<BattleAreaPoseLease> retention,
                                 bool area_flight,CharacterWorldPose* sampled_pose=nullptr)const{
        if(!ready_||!package_profile_||!presentation_ready_||source_pose_active_||actor.source_ground_motion||
           actor.model!=model_id_||tick!=last_tick_+1u||out.size()!=package_profile_->area_receivers.size())return false;
        CharacterLocalPose local;CharacterWorldPose world;Mat4 actor_base;
        // Authoritative current body sampling also serves presentation.
        // A held local source is not the last displayed world geometry.
        if(!sample_body_local(actor,tick,package_clock(actor,tick),retention,&local,nullptr)||
            !compose_package_world(actor,tick,local,&world,terrain,&actor_base,retention&&retention->born!=tick,area_flight))
            return false;
        for(unsigned i=0;i<out.size();++i){
            const auto& spec=package_profile_->area_receivers[i];
            if(const auto y=spec.collider_root_y;y){
                Mat4 collider;
                if(!character_pose_collider_root(actor_base,*y,&collider))return false;
                mat4_transform_point(collider,spec.first.data(),out[i].first.data());
                continue;
            }
            if(spec.bone>=world.matrices.size())return false;
            const auto& matrix=world.matrices[spec.bone];
            mat4_transform_point(matrix,spec.first.data(),out[i].first.data());
            if(spec.kind==BorgAreaReceiverKind::Capsule)
                mat4_transform_point(matrix,spec.last.data(),out[i].last.data());
        }
        if(sampled_pose)*sampled_pose=std::move(world);
        return true;
    }
    bool package_recipient_effect_anchor(const BattleMvpActor& actor,u32 tick,const BorgSizeRecipientEffect& spec,
                                         const IBattleMvpTerrain* terrain,BattleMvpVec* out)const{
        if(!out||!package_profile_)return false;
        CharacterWorldPose world;
        std::array<BattleMvpAreaReceiverPoints,kBorgAreaReceivers> points{};
        if(!package_area_receivers(actor,tick,std::span(points).first(package_profile_->area_receivers.size()),
                                   terrain,{},false,&world))return false;
        const auto& binding=scene_.rig().binding;
        const auto bone=spec.bone;
        if(!binding.has_identity(bone)||bone>=world.matrices.size()||bone>=world.joint_offsets.size()||
           world.joint_offsets[bone]!=binding.bones[bone].joint_offset)return false;
        mat4_transform_point(world.matrices[bone],spec.local.data(),out->data());return true;
    }
    bool load_package_clip(BorgBattleClip choice,HsdBoneMotionClip* out,std::string* error,
                           HsdBoneMotionLoadMode mode=HsdBoneMotionLoadMode::Strict)const{
        CharacterMotionSelection selected;
        if(!character_motion_select(bank_,choice.group,choice.choice,&selected,error)||selected.fallback){
            if(error)*error="Borg gameplay: exact clip required; no fallback";
            return false;
        }
        return hsd_bone_motion_load(selected.archive,scene_.rig().binding,out,error,mode);
    }
    // Recovered 800300BC leftover: yaw on the upper-body root's Y axis and
    // pitch on X. The pitch axis is an authored native mapping; the source
    // writes +0x282, whose native bone axis is not yet verified on screen.
    static s16 pose_angle(f32 value){
        return std::bit_cast<s16>(u16(s32(std::lround(value*32768.f/3.14159265359f))));
    }
    void apply_reaction_angles(const BattleMvpActor& actor,CharacterPoseFrame& frame)const{
        if(torso_==kHsdNoBone)return;
        frame.extra_angles[torso_][1]=pose_angle(actor.upper_body_yaw+actor.reaction_yaw);
        if(actor.reaction_pitch)frame.extra_angles[torso_][0]=pose_angle(actor.reaction_pitch);
    }
    // The provisional exact-clip path keeps its no-aim rule but still shows a
    // hit reaction: only the reaction angles are added.
    void apply_reaction_pose(const BattleMvpActor& actor,CharacterPoseFrame& frame)const{
        if(torso_==kHsdNoBone||(!actor.reaction_yaw&&!actor.reaction_pitch))return;
        frame.extra_angles[torso_][1]=pose_angle(actor.reaction_yaw);
        if(actor.reaction_pitch)frame.extra_angles[torso_][0]=pose_angle(actor.reaction_pitch);
    }
    bool apply_package_action(const BattleMvpActor& actor,u32 tick,CharacterLocalPose* local,CharacterPoseFrame* frame,std::string* error)const{
        const auto& rig=scene_.rig();
        // The release query runs before publication. It must see the same
        // frozen inlet as the subsequent draw, including a same-tick redraw.
        const auto blend=[&](unsigned lane,const BorgGroundBlend& phase,bool live=false){
            if(!phase.previous_weight())return true;
            const auto& from=!phase.visits&&last_tick_!=tick?(live?prior_live_local():displayed_):action_from_;
            return from.bones.size()==local->bones.size()&&
                character_pose_detail::blend_lane(rig,lane,phase.previous_weight(),from.bones,local->bones);
        };
        if(actor.package_move==BorgBattleActionState::none)
            return !actor.walk_return||blend(0,*actor.walk_return);
        if(!package_profile_||actor.package_move>=package_profile_->moves.size())return false;
        const auto& move=package_profile_->moves[actor.package_move];
        if(move.static_pose)return true;
        if(move.walk_aim||move.both_blend){
            const auto sample_lane=[&](unsigned lane,const HsdBoneMotionClip& clip,u32 at,CharacterLocalPose& target){
                HsdBoneMotionSample sample;
                return sample_package_clip(clip,std::min(u32(clip.end_frame),at),&sample,error)&&
                       character_pose_detail::sample(rig,sample)&&
                       character_pose_detail::assign_lane(rig,lane,sample,false,target.bones);
            };
            const auto& base=package_moves_[actor.package_move];
            const auto& aim=move.walk_aim;
            const BorgGroundBlend upper{aim?aim->upper_blend:move.both_blend,actor.package_frame};
            // Modes 1 and 6 hold the target frame until the blend completes.
            const u32 at=move.held_pose_frame(upper.visits,upper.duration);
            if(aim&&actor.walk_aim){
                const auto direction=character_motion_direction({0,0,0,0,1,2},*actor.walk_aim);
                const auto& clips=package_aim_clips_[actor.package_move];
                CharacterLocalPose other=*local;
                if(!sample_lane(0,clips[1],at,*local)||!sample_lane(0,clips[direction.side.index],at,other))return false;
                // 80049210 uses side first during the transition. Follow
                // playback uses centre first, with the same signed steering.
                auto weight=direction.side_weight;
                if(upper.previous_weight()){std::swap(*local,other);weight=1.f-weight;}
                if(!character_pose_detail::blend_lane(rig,0,weight,other.bones,local->bones))return false;
            }else if(!sample_lane(0,base,at,*local))return false;
            if(!blend(0,upper))return false;
            if(move.both_blend)return sample_lane(1,base,at,*local)&&blend(1,upper);
            if(actor.walk_aim||actor.walk||!actor.grounded||actor.dash_ticks)return true;
            // Separate stationary lower request: mode 2 starts at zero.
            const BorgGroundBlend lower{aim->lower_blend,actor.package_frame};
            return sample_lane(1,base,lower.elapsed_samples(),*local)&&blend(1,lower);
        }
        if(!move.pose_segments.empty()){
            const auto& segments=move.pose_segments;
            const auto& clips=package_segments_[actor.package_move];
            if(segments.size()!=clips.size())return false;
            unsigned si=0;
            const auto start=[&](unsigned i){return move.segment_start(i,actor.rush_rest_frame);};
            while(si+1<segments.size()&&actor.package_frame>=start(si+1))++si;
            const auto& segment=segments[si];
            const BorgGroundBlend phase{segment.blend,actor.package_frame-start(si)};
            const auto sample_frame=u32(segment.start_frame)+(segment.hold?phase.held_samples():phase.elapsed_samples());
            HsdBoneMotionSample sample;
            const auto& clip=clips[si];
            if(!sample_package_clip(clip,std::min(u32(clip.end_frame),sample_frame),&sample,error))return false;
            std::array<CharacterPoseLane,4> lanes;for(auto& lane:lanes)lane.current=&sample;
            CharacterLocalPose attack;
            if(!character_pose_sample(rig,lanes,&attack,error))return false;
            if(move.full_body_action){
                *local=std::move(attack);
                if(segment.blend)for(unsigned lane=0;lane<4;++lane)
                    if((rig.lane_mask&(1u<<lane))&&!blend(lane,phase,true))return false;
            }
            else for(unsigned i=rig.cuts[0];i<rig.cuts[1];++i)local->bones[rig.order[i]]=attack.bones[rig.order[i]];
            apply_reaction_angles(actor,*frame);
            return true;
        }
        const auto& follow=move.pose_followup;
        const bool continued=follow&&actor.package_frame>=follow->frame;
        const auto& volley=move.turning_volley;
        const bool windup=volley&&actor.package_frame<volley->cue();
        const auto& clip=(continued||windup?package_followups_:package_moves_)[actor.package_move];
        const u32 sample_frame=windup?volley->windup_frame(actor.package_frame):
            volley?(actor.package_volley_blending?0:actor.package_frame-volley->cue()+1):
            continued?u32(follow->start)+actor.package_frame-follow->frame:
            u32(move.pose_start)+actor.package_frame;
        HsdBoneMotionSample sample;
        if(!sample_package_clip(clip,std::min(u32(clip.end_frame),sample_frame),&sample,error))return false;
        std::array<CharacterPoseLane,4> lanes;for(auto& lane:lanes)lane.current=&sample;
        CharacterLocalPose attack;
        if(!character_pose_sample(rig,lanes,&attack,error))return false;
        if(move.full_body_action)*local=std::move(attack);
        else for(unsigned i=rig.cuts[0];i<rig.cuts[1];++i)local->bones[rig.order[i]]=attack.bones[rig.order[i]];
        apply_reaction_angles(actor,*frame);
        return true;
    }
    unsigned package_locomotion_role(const BattleMvpActor& actor)const{
        // The explicit cruise entry plays once per spawn; boost and B never restart it.
        if(package_profile_->cruise_entry)return 2;
        if(package_profile_->metered_lift_clips){
            if(actor.takeoff_ticks&&actor.grounded)return 8;
            if(const auto& lift=actor.package_lift;lift){
                if(lift->tail||(lift->relaunch&&!package_profile_->metered_relaunch_clips))return 2;
                if(lift->relaunch&&!lift->falling&&lift->stages.lower_stage!=3)return 14;
                return lift->falling?13:12;
            }
        }
        if(actor.package_air_dash_windup)return 10;
        if(const auto& recovery=actor.package_air_dash_recovery;recovery)
            return recovery->falling||recovery->following?2:11;
        if(actor.package_ground_jump&&package_profile_->ground_jump_clips)return actor.takeoff_ticks?12:13;
        if(actor.dash_ticks){
            if(actor.dash_airborne)return package_profile_->air_dash_clip?7:3;
            const unsigned direction=unsigned(actor.dash_motion);
            if(direction&&package_profile_->directional_dash[direction-1])return 3+direction;
        }
        if(actor.takeoff_ticks&&!actor.grounded&&package_profile_->takeoff_clip)return 8;
        if(actor.landing_ticks&&actor.grounded&&package_profile_->landing_clip){
            const auto end=package_profile_->landing_end;
            return end&&actor.landing_ticks==BorgLand::duration(end)?2:9;
        }
        if((actor.walk||actor.walk_brake)&&actor.grounded&&package_profile_->ground_walk)return 1;
        return actor.dash_ticks||actor.package_boosting?3:!actor.grounded?2:actor.movement_speed>.05f?1:0;
    }
    u32 package_clock(const BattleMvpActor& actor,u32 tick)const{
        if(package_profile_->landing_end&&package_locomotion_role(actor)==9)
            return BorgLand::frame(package_profile_->landing_end,actor.landing_ticks);
        if(actor.walk&&package_locomotion_role(actor)==1)return actor.walk->visits;
        if(!tick&&actor.package_opening_idle_frame&&package_locomotion_role(actor)==0)
            return *actor.package_opening_idle_frame;
        if(last_tick_==std::numeric_limits<u32>::max()||tick<last_tick_||package_locomotion_role(actor)!=base_)return 0;
        return clock_+tick-last_tick_;
    }
    u32 package_idle_period()const{
        return u32(package_locomotion_[0].end_frame)+unsigned(!package_profile_->idle_wrap_end_exclusive);
    }
    bool sample_package_clip(const HsdBoneMotionClip& clip,u32 frame,HsdBoneMotionSample* out,std::string* error)const{
        return hsd_bone_motion_sample(clip,frame,out,error)&&
            character_pose_scale_translations(*out,package_profile_->animated_translation_percent);
    }
    const CharacterLocalPose& prior_live_local()const{
        return held_live_.bones.empty()?displayed_:held_live_;
    }
    bool sample_package_local(const BattleMvpActor& actor,u32 tick,u32 clock,CharacterLocalPose* out,std::string* error)const{
        const unsigned role=package_locomotion_role(actor);
        if(package_profile_->static_body()){
            const auto& rig=scene_.rig();
            HsdBoneMotionSample sample;
            for(const auto& bone:rig.binding.bones)sample.bones.push_back({bone.joint_offset});
            std::array<CharacterPoseLane,4> lanes;for(auto& lane:lanes)lane.current=&sample;
            return character_pose_sample(rig,lanes,out,error);
        }
        const auto& clip=package_locomotion_[role];const u32 length=role==0?package_idle_period():u32(clip.end_frame)+1;
        HsdBoneMotionSample sample;
        const unsigned start=role==7?package_profile_->air_dash_start:
            role==11?package_profile_->air_dash_recovery->start_frame:0;
        const auto& air=actor.package_air_blend;
        const auto& lift=actor.package_lift;
        if(lift&&(!package_profile_->metered_lift_clips||actor.grounded||actor.dash_ticks||
                  actor.package_air_dash_recovery||actor.package_air_dash_windup))return false;
        if(lift&&lift->relaunch&&package_profile_->metered_relaunch_clips){
            const auto& stages=lift->stages;
            if(stages.lower_stage!=stages.upper_stage||stages.lower_stage>3||
               (!stages.lower_stage)!=lift->falling||bool(lift->blend_duration(*package_profile_))!=bool(air))return false;
        }
        const bool following=actor.package_air_dash_recovery&&actor.package_air_dash_recovery->following;
        if(following&&(!package_profile_->air_dash_recovery_followup||!air||role!=2||actor.package_air_dash_recovery->falling))
            return false;
        if(air){
            const auto& spec=package_profile_->air_dash_blend;
            const unsigned duration=!spec?0:lift?lift->blend_duration(*package_profile_):
                following?package_profile_->air_dash_recovery_followup->blend:
                role==7?spec->drive:role==10?spec->windup:
                role==11?spec->recovery:role==2&&actor.package_air_dash_recovery?spec->fall:0;
            if(!duration||duration!=air->duration||air->visits>tick){
                if(error)*error="Borg gameplay: air dash blend outside its phase";
                return false;
            }
        }
        auto frame=actor.package_dash_frame?u32(*actor.package_dash_frame):
            role<2?clock%length:std::min(clock+start,length-1);
        const auto* walk=role==1&&actor.walk&&package_profile_->walk_cycle?&*actor.walk:nullptr;
        if(walk)frame=walk->frame(*package_profile_->walk_cycle);
        const auto* brake=role==1&&actor.walk_brake&&package_profile_->walk_brake?&*actor.walk_brake:nullptr;
        if(brake)frame=brake->sample(*package_profile_->walk_brake,*package_profile_->walk_cycle);
        const auto* idle=role==0&&actor.walk_idle&&package_profile_->walk_stop?&*actor.walk_idle:nullptr;
        if(idle)frame=idle->frame({0,package_profile_->walk_stop->end});
        if(air)frame=std::min(start+air->held_samples(),length-1);
        else if(lift)frame=std::min<u32>(lift->age,length-1);
        if(role==7&&actor.package_air_dash_speed){
            const auto& drive=*package_profile_->air_dash_drive;
            const u32 loop=drive.loop_start,end=length-1;
            frame=start+(air?air->held_samples():actor.dash_duration-actor.dash_ticks);
            if(drive.hold_frame)frame=std::min<u32>(frame,*drive.hold_frame);
            else if(frame>=end)frame=loop+(frame-end)%(end-loop);
        }
        if(role==10){
            const auto wait=package_profile_->air_dash_windup->elapsed_wait;
            if(!air)frame=std::min<u32>(actor.dash_duration-actor.dash_ticks,length-1);
            // Wait flag 1 tests elapsed time, including frozen blend visits.
            if(wait)frame=std::min<u32>(frame,*wait-package_profile_->air_dash_blend->windup);
        }
        if(!air&&role==11)frame=std::min<u32>(start+actor.package_air_dash_recovery->frame,length-1);
        const auto& target=brake&&package_profile_->walk_brake->separate?
            (brake->idle_wait?package_locomotion_[0]:package_brake_):clip;
        if(!sample_package_clip(target,frame,&sample,error))return false;
        if(const auto& scale=package_profile_->idle_joint_translation_scale;role==0&&scale&&
           !character_pose_scale_joint_translation(sample,scale->joint,scale->factor)){
            if(error)*error="Borg gameplay: idle joint translation sample refused";
            return false;
        }
        std::array<CharacterPoseLane,4> lanes;for(auto& lane:lanes)lane.current=&sample;
        const auto& rig=scene_.rig();
        if(!character_pose_sample(rig,lanes,out,error))return false;
        if(air&&air->previous_weight()>0){
            // A pre-publication socket query borrows the preceding live pose.
            // A redraw of the entry tick already owns the same frozen copy.
            const bool first=!air->visits&&last_tick_!=tick;
            if(first?(!tick||last_tick_!=tick-1||source_pose_active_):
                     (air_from_tick_!=tick-air->visits||base_!=role)){
                if(error)*error="Borg gameplay: missing air dash entry pose";
                return false;
            }
            const auto& from=first?prior_live_local():air_from_;
            if(from.bones.size()!=out->bones.size())return false;
            for(unsigned lane=0;lane<2;++lane)
                if((rig.lane_mask&(1u<<lane))&&!character_pose_detail::blend_lane(
                   rig,lane,air->previous_weight(),from.bones,out->bones))return false;
        }
        const BorgGroundBlend* blend=walk?walk:idle;
        if(brake)blend=brake;
        if(blend&&blend->previous_weight()>0){
            // Freeze the last accepted local pose across the transition.
            // Release and presentation both read this inlet without advancing it.
            const auto& from=walk?walk_from_:stop_from_;
            if(from.bones.size()!=out->bones.size())return false;
            // Mode 5 samples the current lower clip and frame for the upper
            // target. Only the lower lane uses the old walk/stop inlet;
            // apply_package_action blends the upper from the outgoing throw.
            for(unsigned lane=actor.walk_return?1:0;lane<2;++lane)
                if((rig.lane_mask&(1u<<lane))&&!character_pose_detail::blend_lane(
                   rig,lane,blend->previous_weight(),from.bones,out->bones))return false;
        }
        return true;
    }
    bool sample_body_local(const BattleMvpActor& actor,u32 tick,u32 clock,
                            const std::optional<BattleAreaPoseLease>& retention,CharacterLocalPose* out,
                            std::string* error)const{
        if(actor.neutral_reaction)
            return neutral_response_&&!retention&&!actor.neutral_chain&&actor.neutral_reaction->pose(out,error);
        if(actor.neutral_chain)
            return package_profile_->neutral_chain&&!retention&&actor.neutral_chain->action.chain().pose(out,error);
        if(const auto sample=actor.package_recovery_sample;sample)
            return !retention&&sample_recovery_local(*sample,out,error);
        if(!retention||retention->born==tick)return sample_package_local(actor,tick,clock,out,error);
        if(retained_area_!=retention||retained_local_.bones.empty()){
            if(error)*error="Borg gameplay: retained-local pose needs the exact hit-visit sample";
            return false;
        }
        *out=retained_local_;
        return true;
    }
    bool sample_recovery_local(BattleLandingProgramSample at,CharacterLocalPose* out,std::string* error)const{
        const auto slot=unsigned(at.slot);
        if(!package_profile_||!package_profile_->area_reaction_recovery||slot>=package_recovery_clips_.size())return false;
        const auto& window=package_profile_->area_reaction_recovery->windows[slot];
        if(at.half_frame<2*window.first||at.half_frame>2*window.last)return false;
        HsdBoneMotionSample sample;
        if(!sample_package_clip(package_recovery_clips_[slot],at.frame(),&sample,error))return false;
        std::array<CharacterPoseLane,4> lanes;for(auto& lane:lanes)lane.current=&sample;
        return character_pose_sample(scene_.rig(),lanes,out,error);
    }
    bool compose_package_world(const BattleMvpActor& actor,u32 tick,CharacterLocalPose& local,CharacterWorldPose* out,
                                const IBattleMvpTerrain* terrain,Mat4* actor_base=nullptr,bool retained=false,
                                bool area_flight=false)const{
        CharacterPoseFrame frame;
        f32 unused=0;
        if(!build_package_pose(actor,tick,local,&frame,out,&unused,terrain,nullptr,retained,nullptr,area_flight))return false;
        if(actor_base)*actor_base=frame.actor_base;
        return true;
    }
    std::optional<f32> ground_pose_inlet(u32 tick)const{
        if(!tick)return 0;
        if(last_tick_==tick)return ground_inlet_;
        if(last_tick_==tick-1)return ground_velocity_;
        return {};
    }
    bool build_package_pose(const BattleMvpActor& actor,u32 tick,CharacterLocalPose& local,CharacterPoseFrame* frame,
                             CharacterWorldPose* out,f32* velocity,const IBattleMvpTerrain* terrain,std::string* error,
                             bool retained=false,const std::array<s16,2>* display_look=nullptr,bool area_flight=false)const{
        const auto root=mat4_multiply(mat4_translation(actor.position.data()),mat4_rotation_y(std::atan2(actor.facing.x,actor.facing.z)));
        if(!character_pose_initial_frame(scene_.rig(),root,frame,error)||
           (!retained&&!actor.package_recovery_sample&&!apply_package_action(actor,tick,&local,frame,error)))return false;
        apply_reaction_angles(actor,*frame);
        if(actor.joint_aim&&!retained&&!actor.package_recovery_sample){
            if(actor.package_move>=package_profile_->moves.size())return false;
            const auto spec=package_profile_->moves[actor.package_move].joint_aim();
            if(!spec||spec->joint>=frame->extra_angles.size())return false;
            auto& pitch=frame->extra_angles[spec->joint][0];
            pitch=source_heading_wrap(s32(pitch)+actor.joint_aim->pitch);
        }
        if(const auto& look=package_profile_->pose_look;look){
            if(!display_look&&(!prepared_look_||prepared_look_->tick!=tick)){
                if(error)*error="Borg gameplay: missing prepared look pose";
                return false;
            }
            const auto& xy=display_look?*display_look:prepared_look_->inlet;
            frame->extra_angles[look->joint][0]=xy[0];
            frame->extra_angles[look->joint][1]=xy[1];
        }
        if(const auto& ground=package_profile_->ground_pose;ground){
            const auto inlet=ground_pose_inlet(tick);
            if(!terrain||!inlet){
                if(error)*error="Borg gameplay: grounded pose needs the current static floor and consecutive poses";
                return false;
            }
            if(actor.package_recovery_sample&&package_profile_->ground_pose_recovery_clip_exclusive){
                // The accepted clip owns this pose, including its terminal
                // sample. Neither recovery marker permits spring/leg IK.
                // This candidate carries no velocity into standing again.
                if(!character_pose_direct_world(scene_.rig(),local,*frame,out,error))return false;
                *velocity=0;
                return true;
            }
            if(const auto damping=package_profile_->ground_pose_reaction_damping;area_flight&&damping){
                BattleGroundSpringStep step;
                if(local.bones.size()<2||
                   !battle_ground_spring_damped(*inlet,local.bones[1].translation[1],*damping,&step)){
                    if(error)*error="Borg gameplay: damped reaction pose domain";
                    return false;
                }
                frame->bone1_translation_adjust[1]=step.velocity;
                if(!character_pose_direct_world(scene_.rig(),local,*frame,out,error))return false;
                *velocity=step.velocity;
                return true;
            }
            return borg_flat_ground_pose(*ground,package_profile_->ground_legs,scene_.rig(),local,*frame,
                                         actor.grounded&&actor.health,*terrain,*inlet,out,velocity,error);
        }
        return character_pose_direct_world(scene_.rig(),local,*frame,out,error);
    }
    bool present_package_pose(const BattleMvpActor& actor,u32 tick,const CharacterLocalPose& local,
                              const CharacterPoseFrame& frame,const CharacterWorldPose& bound,std::string* error,
                              const IBattleMvpTerrain* terrain=nullptr){
        if(!package_profile_)
            return scene_.set_world_pose(bound,{},error);
        const auto present=[&](const BorgBattleMove* move,const CharacterWorldPose& pose,
                               std::span<const CharacterTextureScroll> scrolls={}){
            auto next=trailing_chain_;
            CharacterWorldPose visual;
            const CharacterWorldPose* view=&pose;
            if(const auto& spec=package_profile_->trailing_chain;spec){
                const auto floor=[&](const BattleMvpVec& point,f32* height){
                    return terrain&&terrain->height(point[0],point[2],point[1],height);
                };
                if(!terrain||!next.step(*spec,tick,pose,floor,&visual)){
                    if(error)*error="Borg gameplay: trailing-chain pose refused";
                    return false;
                }
                view=&visual;
            }
            if(!present_package_parts(actor,move,move?actor.package_frame:0,tick,*view,error))return false;
            if(actor.package_flash){
                ActorFadeMaterial material;
                if(!scrolls.empty()||!actor.package_flash->material(&material)||
                   !scene_.set_world_pose_fade(*view,{.dynamic_material=true},material,error))return false;
                for(auto& part:active_parts_)if(part.record)part.flash=material;
            }else if(!scene_.set_world_pose(*view,{},error,scrolls))return false;
            trailing_chain_=next;return true;
        };
        if(actor.package_move==BorgBattleActionState::none)
            return present(nullptr,bound);
        if(actor.package_move>=package_profile_->moves.size())return false;
        const auto& move=package_profile_->moves[actor.package_move];
        const u32 age=tick-actor.package_action_born;
        std::array<CharacterTextureScroll,kBorgBattlePartAnimations> scrolls;
        for(unsigned i=0;i<move.part_scrolls.size();++i){
            const auto& spec=move.part_scrolls[i];
            const auto phase=f32(age%spec.period)/spec.period;
            scrolls[i]={spec.bone,spec.axis,spec.reverse?-phase:phase};
        }
        const std::span<const CharacterTextureScroll> offsets{scrolls.data(),move.part_scrolls.size()};
        if(move.part_spins.empty()&&move.part_motions.empty())
            return present(&move,bound,offsets);
        auto appearance=frame;
        for(const auto& spin:move.part_spins){
            const u32 phase=age%spin.period;
            const s32 angle=s32(phase*65536u/spin.period);
            auto& target=appearance.extra_angles[spin.bone][spin.axis];
            target=source_heading_wrap(s32(target)+(spin.reverse?-angle:angle));
        }
        auto decorative=local;
        for(unsigned i=0;i<move.part_motions.size();++i){
            const auto& part=move.part_motions[i];HsdBoneMotionSample sample;
            const u32 phase=age%part.count;
            if(!sample_package_clip(package_parts_[actor.package_move][i],u32(part.first)+phase,&sample,error))return false;
            std::array<CharacterPoseLane,4> lanes;for(auto& lane:lanes)lane.current=&sample;
            CharacterLocalPose played;
            if(!character_pose_sample(scene_.rig(),lanes,&played,error))return false;
            decorative.bones[part.bone]=played.bones[part.bone];
        }
        CharacterWorldPose cosmetic;
        // No cosmetic matrices are published through bone_point or launch sockets.
        return character_pose_direct_world(scene_.rig(),decorative,appearance,&cosmetic,error)&&
            present(&move,cosmetic,offsets);
    }
    bool present_package_parts(const BattleMvpActor& actor,const BorgBattleMove* move,u16 frame,u32 tick,const CharacterWorldPose& pose,std::string* error){
        for(unsigned i=0;i<package_profile_->part_slots.size();++i){
            const auto& slot=package_profile_->part_slots[i];
            const auto* swap=borg_part_active_swap(u8(i),move,frame);
            const auto record=borg_part_record(slot,swap,actor.package_stocked);
            if(!record){active_parts_[i]={};mount_turns_[i]={};continue;}
            const auto* placement=borg_part_pose(slot,swap);
            const BorgBattlePartPose identity;
            if(!placement)placement=&identity;
            auto degrees=mount_turns_[i].sample(placement->degrees,slot.turn_step,tick,slot.turn_start);
            if(const auto& spin=slot.mount_spin;spin){
                const f32 advance=f32(tick%spin->period)*360.f/f32(spin->period);
                degrees[spin->axis]=std::remainder(degrees[spin->axis]+(spin->reverse?-advance:advance),360.f);
            }
            AttachmentBoneTransform transform;
            const auto bone=borg_part_bone(slot,swap);
            std::span<const Mat4> mount_bones=pose.matrices;
            u8 mount_bone=bone;
            Mat4 parent_mount;
            if(slot.basis>=BorgPartBasis::ParentAligned){
                const auto parent=scene_.rig().binding.bones[bone].parent;
                if(!attachment_parent_mount_basis(pose.matrices[parent],pose.matrices[bone],
                                                   slot.basis==BorgPartBasis::ParentAverage,&parent_mount)){
                    if(error)*error="Borg gameplay: degenerate dependent-part basis";
                    return false;
                }
                mount_bones={&parent_mount,1};
                mount_bone=0;
            }
            if(!(slot.basis==BorgPartBasis::WorldZyx?
                   attachment_world_axes_mount_transform(pose.matrices,bone,placement->offset,degrees,&transform,error):
                   attachment_mount_transform(mount_bones,mount_bone,placement->offset,degrees,&transform,error,
                                              slot.basis==BorgPartBasis::BoneZyx)))return false;
            auto& active=active_parts_[i];
            const auto scale=slot.placement?actor.placement_part_scale[slot.placement->parity]:1.f;
            if(scale>0&&scale<1){
                const f32 xyz[]{scale,scale,scale};
                transform.world=mat4_multiply(transform.world,mat4_scale(xyz));
            }
            const bool enter=active.record!=record||tick<active.tick;
            const u32 born=enter?tick:active.born;
            if(const auto animated=animated_parts_.find({u8(i),record});animated!=animated_parts_.end()){
                auto& part=animated->second;const auto& clip=part.clip;const u32 age=tick-born;
                const u32 cycle=u32(clip.last)-clip.first+1;
                const bool restart=enter||(clip.playback==BorgPartMaterialPlayback::Loop&&age/cycle!=(active.tick-born)/cycle);
                unsigned prior=restart?0u:borg_part_material_phase(clip,active.tick-born);
                const unsigned phase=borg_part_material_phase(clip,age);
                if(restart){
                    const bool sample=clip.playback==BorgPartMaterialPlayback::Sample;
                    const bool live=part.scene.ready();
                    if(!(sample?(live?part.scene.request_again_selectors(0,clip.first,error):part.scene.request_selectors(0,clip.first,error))
                               :(live?part.scene.request_again(clip.first,1,error):part.scene.request(clip.first,1,error))))return false;
                }
                for(;prior<phase;++prior)if(!part.scene.advance(1,error))return false;
                if(!part.scene.set_root_world(transform.world,error))return false;
            }
            // Continue the material clock while stock hides the geometry.
            active={record,transform,born,tick,scale==0};
        }
        return true;
    }
    bool update_package(const BattleMvpActor& actor,u32 tick,std::string* error,const IBattleMvpTerrain* terrain,
                         const std::optional<BattleAreaPoseLease>& retention,bool look_tail_reset,bool area_flight){
        const auto role=package_locomotion_role(actor);
        if(const auto phase=actor.package_opening_idle_frame;phase&&
           (!package_profile_->opening_pose_supported()||*phase>=package_idle_period()||(!tick&&role!=0))){
            if(error)*error="Borg gameplay: opening idle frame outside the initial bound idle period";
            return false;
        }
        const bool retained=retention&&retention->born!=tick;
        const bool hold=!retained&&actor.health&&actor.contact_pose_hold_ticks&&package_profile_->contact_pose_hold_receive&&
            presentation_ready_&&!source_pose_active_&&tick>=last_tick_&&tick-last_tick_<=1&&!displayed_.bones.empty();
        presentation_ready_=false;
        const auto clock=package_clock(actor,tick);
        CharacterLocalPose local;
        CharacterPoseFrame frame;
        f32 velocity=0;
        std::optional<BorgPoseLookPublication> look;
        if(package_profile_->pose_look){
            if(tick&&(!prepared_look_||prepared_look_->tick!=tick)){
                if(error)*error="Borg gameplay: look pose needs a prepared consecutive visit";
                return false;
            }
            look=tick?*prepared_look_:BorgPoseLookPublication{};
            look->reset=tick&&actor.package_look_reset_tick==tick;
            look->applied=look->reset?std::array<s16,2>{}:look->inlet;
        }
        if(!sample_body_local(actor,tick,clock,retention,&local,error)||
           !build_package_pose(actor,tick,local,&frame,&world_,&velocity,terrain,error,retained,
                               look?&look->applied:nullptr,area_flight))return false;
        if(look&&actor.health){
            BattleLookTailInput in;
            in.gates_declared=in.yaw72_declared=in.target_flag_declared=in.position20_declared=
                in.destination50c_declared=in.prior12_declared=true;
            in.phase18=1;in.position20=actor.position;in.prior12=look->applied;
            in.clear_prior=look_tail_reset;
            in.target_present=look->target.has_value();
            if(look->target)in.destination50c=*look->target;
            BattleLookTailPlan next;
            constexpr BattleLookTailProfile policy{{0x3f75c28fu,0x3dcccccdu,0x5000u},true};
            if(!source_heading_s16(actor.facing.x,actor.facing.z,&in.yaw72)||
               !battle_pose_look_tail_plan(policy,scene_.rig(),world_,in,[&]{return package_profile_->pose_look;},&next,error))
                return false;
            look->completed=next.next12;look->aimed=next.frame_used;look->tail_reset=next.reset;
        }
        if(hold){
            // Only presentation borrows the last sample. The current root,
            // reaction angles and independent part clocks stay live; world_
            // and the live sampler continue to serve bone/socket queries.
            CharacterWorldPose held;
            if(!character_pose_direct_world(scene_.rig(),displayed_,frame,&held,error)||
               !present_package_pose(actor,tick,displayed_,frame,held,error,terrain))return false;
        }else{
            if(!present_package_pose(actor,tick,local,frame,world_,error,terrain))return false;
        }
        if(!retention){retained_local_={};retained_area_={};}
        else if(!retained){
            retained_local_=local;retained_area_=retention;
        }
        if(package_profile_->walk_cycle&&!actor.walk)walk_from_=local;
        if(package_profile_->walk_stop&&actor.walk)stop_from_=local;
        if(const auto& state=actor.walk_brake;state&&package_profile_->walk_brake){
            const auto& brake=*package_profile_->walk_brake;
            if(state->done||(!state->idle_wait&&brake.separate&&
               state->sample(brake,*package_profile_->walk_cycle)==brake.separate->end))stop_from_=local;
        }
        if(last_tick_!=tick){
            bool freeze=actor.walk_return&&!actor.walk_return->visits;
            bool segment_entry=false;
            if(actor.package_move<package_profile_->moves.size()){
                const auto& move=package_profile_->moves[actor.package_move];
                freeze|=!actor.package_frame&&(move.walk_aim||move.both_blend);
                for(unsigned i=0;i<move.pose_segments.size();++i)
                    segment_entry|=move.pose_segments[i].blend&&actor.package_frame==move.segment_start(i,actor.rush_rest_frame);
            }
            if(segment_entry)action_from_=prior_live_local();
            else if(freeze)action_from_=displayed_;
        }
        if(package_profile_->air_dash_blend){
            const auto& air=actor.package_air_blend;
            if(!air||!air->previous_weight()){
                air_from_tick_.reset();air_from_.bones.clear();
            }else if(!air->visits&&last_tick_!=tick){
                air_from_=prior_live_local();air_from_tick_=tick;
            }
        }
        // Hit holds borrow only the draw pose. Segment blends and air
        // transitions both start from the live composition of that visit.
        if(hold)held_live_=std::move(local);
        else{held_live_.bones.clear();displayed_=std::move(local);}
        package_pose_held_=hold;
        last_move_=actor.package_move;last_frame_=actor.package_frame;last_action_born_=actor.package_action_born;
        published_look_=look;
        if(package_profile_->ground_pose){
            // Same-tick republication uses the old inlet, not the new output.
            ground_inlet_=*ground_pose_inlet(tick);
            ground_velocity_=velocity;
        }
        base_=role;clock_=clock;last_tick_=tick;last_position_=actor.position;last_facing_=actor.facing;last_aim_yaw_=actor.upper_body_yaw;last_reaction_yaw_=actor.reaction_yaw;last_reaction_pitch_=actor.reaction_pitch;
        source_pose_active_=false;source_frame_scope_.reset();presentation_ready_=true;return true;
    }
    bool observe_receiver_key2(const BattleMvpActor& actor,u32 tick,Mat4* out)const{
        if(!out||!ready_||!presentation_ready_||!scene_.ready()||source_pose_active_||
           model_id_!=0x000a||actor.model!=model_id_||!actor.health||actor.source_ground_motion||
           tick!=last_tick_||actor.position!=last_position_||actor.facing!=last_facing_||
           actor.upper_body_yaw!=last_aim_yaw_||actor.reaction_yaw!=last_reaction_yaw_||actor.reaction_pitch!=last_reaction_pitch_||world_.matrices.size()<=2)return false;
        *out=world_.matrices[2];return true;
    }
    std::shared_ptr<const NativeBorgSourcePoseScope> current_source_frame(const NativeBattleMvp& world)const{
        if(!ready_||!presentation_ready_||!source_pose_active_||!scene_.ready()||last_tick_!=world.tick())return {};
        const auto owned=source_frame_scope_.lock();const auto binding=scene_.instance_binding();
        return owned&&binding&&owned->binding_.lock()==binding&&world.motion_receipt_current(owned->receipt_)?owned:nullptr;
    }
    bool sample(unsigned index,f64 time,bool loop,HsdBoneMotionSample* a,HsdBoneMotionSample* b,f32* fraction,std::string* error)const{
        const auto& clip=clips_[index];const u32 length=std::max(1u,u32(clip.end_frame)+1);
        const f64 frame=loop?std::fmod(time,length):std::min(time,f64(length-1));const u32 first=u32(frame);
        *fraction=f32(frame-first);
        if(!hsd_bone_motion_sample(clip,first,a,error))return false;
        return *fraction==0||hsd_bone_motion_sample(clip,loop?(first+1)%length:std::min(first+1,length-1),b,error);
    }
    std::array<unsigned,3> texture_tally()const{return scene_.texture_tally();}
    CharacterModelScene scene_;CharacterMotionBank bank_;NativeBorgMotionMap map_;std::array<HsdBoneMotionClip,unsigned(NativeBorgMotion::Count)> clips_;std::array<f32,unsigned(NativeBorgMotion::Count)> stride_{};CharacterWorldPose world_;
    CharacterLocalPose displayed_;std::array<CharacterLocalPose,4> blend_from_;std::array<f32,4> blend_remaining_{};
    std::array<u16,unsigned(NativeBorgMotion::Count)> lab_start_frames_{};
    u16 model_id_=0;u8 torso_=kHsdNoBone;unsigned base_=0,upper_=0;u32 clock_=0,attack_clock_=0,last_tick_=0;bool ready_=false,presentation_ready_=false,source_pose_active_=false;BattleMvpVec last_position_{};BattlePoint last_facing_{};f32 last_aim_yaw_=0,last_reaction_yaw_=0,last_reaction_pitch_=0;
    bool provisional_walk_=false,provisional_jump_=false,provisional_dash_=false,provisional_air_dash_=false,
          provisional_glide_=false,provisional_cruise_=false,provisional_animated_cruise_=false;
    std::weak_ptr<const NativeBorgSourcePoseScope> source_frame_scope_;
    bool package_pose_held_=false;
    u8 last_move_=BorgBattleActionState::none;
    u16 last_frame_=0;
    u32 last_action_born_=0;
    std::optional<BattleAreaPoseLease> retained_area_;
    CharacterLocalPose retained_local_,walk_from_,stop_from_,action_from_;
    CharacterLocalPose air_from_,held_live_;
    std::optional<u32> air_from_tick_;
    std::optional<BorgPoseLookPublication> prepared_look_,published_look_;
    f32 ground_inlet_=0,ground_velocity_=0;
    std::shared_ptr<const BorgGameplayProfile> package_profile_;
    CharacterMotionDriver chain_driver_;
    std::shared_ptr<const BattleNeutralBank> neutral_response_;
    std::array<HsdBoneMotionClip,15> package_locomotion_;
    HsdBoneMotionClip package_brake_;
    std::array<HsdBoneMotionClip,3> package_recovery_clips_;
    std::array<HsdBoneMotionClip,kBorgBattleMoves> package_moves_;
    std::array<std::vector<HsdBoneMotionClip>,kBorgBattleMoves> package_segments_;
    std::array<std::array<HsdBoneMotionClip,3>,kBorgBattleMoves> package_aim_clips_;
    std::array<HsdBoneMotionClip,kBorgBattleMoves> package_followups_;
    std::array<std::vector<HsdBoneMotionClip>,kBorgBattleMoves> package_parts_;
    struct PresentPart {
        u16 record=0;AttachmentBoneTransform transform;u32 born=0,tick=0;bool hidden=false;
        std::optional<ActorFadeMaterial> flash{};
    };
    struct AnimatedPart {BorgBattlePartMaterial clip;AnimatedModelScene scene;};
    std::array<PresentPart,kBorgBattlePartSlots> active_parts_;
    std::array<AttachmentMountTurn,kBorgBattlePartSlots> mount_turns_;
    std::map<u16,AttachmentModelScene> part_records_;
    std::map<u16,AnimatedModelScene> static_parts_;
    BorgTrailingChain trailing_chain_;
    std::map<std::pair<u8,u16>,AnimatedPart> animated_parts_;
};
}
