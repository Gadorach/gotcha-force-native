#pragma once
#include "engine/assets/actor_sound_events.hpp"
#include "engine/assets/battle_ko_force.hpp"
#include "engine/assets/borg_trailing_chain.hpp"
#include "engine/assets/borg_ground_pose.hpp"
#include "engine/assets/borg_neutral_chain.hpp"
#include <memory>
#include "engine/assets/borg_size_profile.hpp"
#include "engine/assets/battle_look_tail.hpp"
#include "engine/assets/borg_reflection_policy.hpp"
#include "engine/assets/character_preview_mount.hpp"
#include "engine/assets/borg_cruise_boost.hpp"
#include "engine/assets/borg_fly_toggle.hpp"
#include "engine/assets/startup_landing.hpp"
#include "engine/assets/battle_damage_indices.hpp"
#include "engine/assets/trail_atlas.hpp"
#include <optional>
#include <span>
#include "engine/assets/borg_catalog_profile.hpp"
#include <cmath>

namespace gf {
inline constexpr unsigned kBorgBattleMoves=10,kBorgBattleStocks=8,kBorgBattleAttacks=16,kBorgBattleReleases=8,kBorgBattleVolley=8;
inline constexpr unsigned kBorgBattleMeleeWindows=8,kBorgBattlePoseSegments=8,kBorgBattleSlashArcs=4;
inline constexpr unsigned kBorgStockCapacity=255,kBorgReleaseFollowups=5;
inline constexpr unsigned kBorgReleaseSounds=8;
inline constexpr unsigned kBorgBattlePullUnits=40;
inline constexpr unsigned kBorgBattleEmitters=4;
inline constexpr unsigned kBorgBattleAnchorSets=2,kBorgBattleAnchors=8;
inline constexpr unsigned kBorgBattleMovementFx=8;
inline constexpr unsigned kBorgBattlePartAnimations=8;
inline constexpr unsigned kBorgBattlePartSlots=6;
inline constexpr unsigned kBorgBattlePartRecords=12;
inline constexpr unsigned kBorgDamageMatchupRows=20;
inline constexpr unsigned kBorgDamageLadderCells=32;
inline constexpr unsigned kBorgDamageTierCells=64;
inline constexpr unsigned kBorgBattleHoldTicks=600,kBorgBattleRepeatCycles=16;
inline constexpr unsigned kBorgPlacementCooldownTicks=600;
inline constexpr std::size_t kBorgGameplayBytes=16u<<10;
inline constexpr u8 kBorgReactionBodyRoot=4;
enum class BorgBattleMovement:u8 {Grounded,NormalGRed,Stationary};
enum class BorgBattleButton:u8 {B,X};
enum class BorgBattleContext:u8 {Any,Grounded,Airborne};
enum class BorgBattleActivation:u8 {Press,ReleaseWindow,Tap,DoubleTap};
enum class BorgAttackVisual:u8 {Bullet,Beam,Shuriken,Orb};
struct BorgBattleSocket {u8 bone=0;std::array<f32,3> local{};bool aim_height=false;};
struct BorgTargetAnchor {
    u8 descriptor=0,bone=0;
    std::array<f32,3> local{};
    std::optional<f32> sphere_radius{};
    bool valid()const{
        return descriptor<32&&bone<32&&(!sphere_radius||(*sphere_radius>=.01f&&*sphere_radius<=1000))&&
            std::all_of(local.begin(),local.end(),
            [](f32 v){return std::isfinite(v)&&std::abs(v)<=4000;});
    }
};
struct BorgBattlePlacementLaunch {
    u8 point_bone=0,direction_bone=0;
    std::array<f32,3> local_point{};
    s16 yaw=0; // local Y, binary angle (16384 is a positive quarter turn)
};
struct BorgBattlePlacementCommand {u8 stock=255,projectile=255;}; // X, first placed; no independent carrier
inline bool borg_placement_launch_valid(const BorgBattlePlacementLaunch& launch){
    return launch.point_bone<32&&launch.direction_bone<32&&
        std::all_of(launch.local_point.begin(),launch.local_point.end(),
                    [](f32 v){return std::isfinite(v)&&std::abs(v)<=500.f;});
}
struct BorgProjectileLook {u16 size=0;std::array<u8,3> rgb{};};
struct BorgProjectileRecordLook {
    u16 record=0,scale_percent=100;
    s16 spin_y=0; // signed binary angle per simulation visit
    bool launch_yaw=false; // start at the owner's heading instead of the velocity basis
    std::optional<std::array<u16,2>> team_material{}; // material times: friendly, opposing
    bool velocity_basis=false; // align local +Z to current velocity without self-spin
};
inline constexpr unsigned kBorgProjectileTrailSamples=5;
struct BorgProjectileRecordTrail {u16 record=0,scale_percent=100;u8 count=0,interval=0;};
struct BorgProjectileAnimation {f32 spin=0;u16 pulse_period=0;u8 pulse_percent=0;};
enum class BorgMovementCue:u8 {Takeoff=1,AirJump=2,Landing=4,Rise=8};
inline constexpr std::array<std::string_view,4> kBorgMovementCueNames{"takeoff","air-jump","landing","rise"};
// Ordinary lower-body entries have different owners from velocity/contact edges.
enum class BorgGroundEntry:u8 {Jump,Dash,Landing};
inline constexpr std::array<std::string_view,3> kBorgGroundEntries{"jump","dash","landing"};
enum class BorgMovementLook:u8 {Jet,Puff};
struct BorgMovementFx {
    std::string id;BorgMovementCue event=BorgMovementCue::Takeoff;BorgMovementLook style=BorgMovementLook::Puff;
    u8 bone=0,duration=0;u16 size=0;std::array<f32,3> local{};
};
// Two successive dash records, independent landing and optional travel trail. Durations
// are local to each record; a dash tail inherits the preceding sampled scale.
struct BorgGroundTrail {
    f32 interval=0,distance=0,offset=0;
    bool dash=false;
    bool valid()const{return interval>=1&&interval<=120&&distance>=1&&distance<=4000&&offset>=0&&offset<=4000;}
};
struct BorgGroundPulse {
    f32 height=0,factor=0;
    std::array<StartupLandingEntry,4> entries{};
    std::optional<BorgGroundTrail> trail;
    std::span<const StartupLandingEntry> artwork()const{return {entries.data(),trail?4u:3u};}
    bool valid()const{
        if(!(height>=1&&height<=4000&&factor>=.01f&&factor<=4))return false;
        const auto& last=entries[3];
        if(trail?!trail->valid():(last.record||last.duration||!last.scale.empty()||!last.alpha.empty()))return false;
        for(const auto& e:artwork()){
            if(!e.record||e.record>255||e.scale.size()<2||e.scale.size()>16||
               e.scale.size()!=e.alpha.size()||e.scale.front().time||e.scale.back().time!=e.duration||
               e.duration>119)return false;
            for(unsigned i=0;i<e.scale.size();++i){
                const auto& k=e.scale[i];const auto& a=e.alpha[i];
                if((i&&k.time<=e.scale[i-1].time)||k.time!=a.time||!(a.value[0]>=0&&a.value[0]<=1)||
                   (&e!=&last&&(k.value[0]!=k.value[1]||k.value[1]!=k.value[2])))return false;
                for(f32 v:k.value)if(!(v>=.001f&&v<=4))return false;
            }
        }
        return true;
    }
};
struct BorgNeutralImpact {
    std::array<u16,2> records{};
    u16 delay=0,lifetime=0;
    f32 gain=0,fade=0,extent=0;
    // Min/max pairs for base scale, speed, fade distance and X stretch.
    std::array<std::array<f32,8>,2> waves{};
    std::array<StartupLandingEntry,3> layers{};
    bool valid()const{
        for(auto id:records)if(!id||id>255)return false;
        if(!delay||delay>=lifetime||lifetime>60||!(gain>=0&&gain<=1&&fade>0&&fade<=1&&extent>=1&&extent<=100))
            return false;
        for(const auto& wave:waves){
            constexpr f32 maximum[]{16,200,10000,32};
            for(unsigned i=0;i<4;++i)
                if(!(wave[2*i]>0&&wave[2*i]<=wave[2*i+1]&&wave[2*i+1]<=maximum[i]))return false;
        }
        for(const auto& layer:layers){
            if(!layer.record||layer.record>255||!layer.duration||layer.duration>120)return false;
            auto valid_curve=[&](const auto& keys,f32 maximum){
                if(keys.empty()||keys.front().time||keys.size()>8||keys.back().time>layer.duration)return false;
                s32 prior=-1;
                for(const auto& key:keys){
                    if(key.time<=prior||!(key.value[0]>=0&&key.value[0]<=maximum))return false;
                    for(auto v:key.value)if(v!=key.value[0])return false;
                    prior=key.time;
                }
                return true;
            };
            if(!valid_curve(layer.scale,4)||!valid_curve(layer.alpha,1))return false;
        }
        return true;
    }
};
struct BorgWalkPulse {u16 stride=0,start=0,end=0,height=0,ticks=0,damage=0;};
enum class BorgProjectileFloor:u8 {Ignore,Retire,Land,StageRetire,StageClip};
inline bool borg_projectile_uses_stage(BorgProjectileFloor floor){
    return floor==BorgProjectileFloor::StageRetire||floor==BorgProjectileFloor::StageClip;
}
enum class BorgBlastTrigger:u8 {Actor,Floor,Impact,Expiry,Remote,Stage};
enum class BorgProjectileReturn:u8 {None,Actor,Floor,Expiry,Remote,Stage,ExpiryOrProximity};
enum class BorgGuidanceTarget:u8 {Snapshot,Tracking};
struct BorgSocketGuidance {
    f32 degrees=0,clearance=0,lock_range=0;
    u8 period=0,return_visits=0;
    bool warn=false;
};
struct BorgBattleGuidance {
    BorgGuidanceTarget target=BorgGuidanceTarget::Snapshot;
    f32 turn=0;u16 ticks=0;
    std::optional<BorgSocketGuidance> socket{};
};
struct BorgSustainedBeam {u16 length=0,interval=0;f32 turn=0;};
struct BorgBeamSweep {u16 travel=0,drop=0,impact_radius=0;};
struct BorgBombProximity {u16 radius=0,arming=0;bool blast=false;};
struct BorgBombAttraction {u16 radius=0;f32 acceleration=0,cap=0;};
struct BorgSmoke {u16 radius=0,ticks=0;bool block_aim=false;};
struct BorgInkOverlay {u16 ticks=0;u8 coverage=0,opacity=0;};
struct BorgBlastAccuracy {u16 ticks=0;f32 radians=0;};
struct BorgFlightChildren {u8 projectile=255,count=0;u16 first=0,interval=0;};
enum class BorgImpactLane:u8 {Actor,Floor,Stage};
struct BorgImpactRecord {BorgImpactLane lane=BorgImpactLane::Actor;u16 record=0,scale_percent=100,ticks=0,end_scale=0;};
struct BorgImpactSound {BorgImpactLane lane=BorgImpactLane::Actor;std::string path;};
struct BorgImpactChildren {u8 projectile=255;BorgImpactLane lane=BorgImpactLane::Actor;bool radial=false;};
struct BorgImpactPattern {
    BorgImpactLane lane=BorgImpactLane::Stage;
    u16 count=0,interval=0,radius=0,advance=0,arms=0,first_delay=0;
    f32 degrees=0;
};
struct BorgImpactTrail : BorgImpactPattern {u16 mark_size=0,mark_ticks=0;};
struct BorgImpactHazard : BorgImpactPattern {u16 hit_radius=0,height=0,ticks=0,damage=0,first_query=0;};
struct BorgAreaVisualKey {
    u16 age=0;
    std::array<f32,3> scale{};
    f32 alpha=1;
};
struct BorgAreaVisualLayer {
    u16 record=0;
    bool material_zero=false;
    std::vector<BorgAreaVisualKey> keys;
};
inline constexpr unsigned kBorgAreaLayers=3;
inline constexpr u16 borg_area_visual_binding(u8 projectile,unsigned layer){
    return u16(0x8000u+kBorgAreaLayers*projectile+layer);
}
inline std::optional<BorgAreaVisualKey> borg_area_visual_sample(const BorgAreaVisualLayer& layer,u16 age){
    const auto& keys=layer.keys;
    if(keys.empty()||age<keys.front().age||age>keys.back().age)return {};
    auto hi=std::lower_bound(keys.begin(),keys.end(),age,[](const auto& key,u16 t){return key.age<t;});
    if(hi->age==age)return *hi;
    const auto& lo=*(hi-1);
    const auto interpolate=[&](f32 a,f32 b){return a+(b-a)*f32(age-lo.age)/f32(hi->age-lo.age);};
    BorgAreaVisualKey result{age,{},interpolate(lo.alpha,hi->alpha)};
    for(unsigned i=0;i<3;++i)result.scale[i]=interpolate(lo.scale[i],hi->scale[i]);
    return result;
}
inline u16 borg_area_visual_ticks(const std::vector<BorgAreaVisualLayer>& layers){
    u16 ticks=0;
    for(const auto& layer:layers)if(!layer.keys.empty())ticks=std::max(ticks,u16(1+layer.keys.back().age));
    return ticks;
}
enum class BorgPlacementAreaTrigger:u8 {Expiry,Command,AreaDestroyed,CommandOrAreaDestroyed,CommandDamageExpiry};
inline std::optional<BorgPlacementAreaTrigger> borg_placement_area_trigger(std::string_view name){
    using Trigger=BorgPlacementAreaTrigger;
    if(name=="expiry")return Trigger::Expiry;
    if(name=="command")return Trigger::Command;
    if(name=="area-destroyed")return Trigger::AreaDestroyed;
    if(name=="command-or-area-destroyed")return Trigger::CommandOrAreaDestroyed;
    if(name=="command-damage-expiry")return Trigger::CommandDamageExpiry;
    return {};
}
inline bool borg_placement_area_needs_command(BorgPlacementAreaTrigger trigger){
    return trigger==BorgPlacementAreaTrigger::Command||trigger==BorgPlacementAreaTrigger::CommandOrAreaDestroyed||
           trigger==BorgPlacementAreaTrigger::CommandDamageExpiry;
}
inline bool borg_placement_area_on_damage(BorgPlacementAreaTrigger trigger){
    return trigger==BorgPlacementAreaTrigger::AreaDestroyed||trigger==BorgPlacementAreaTrigger::CommandOrAreaDestroyed||
           trigger==BorgPlacementAreaTrigger::CommandDamageExpiry;
}
struct BorgPlacementAreaClock {
    // Value/gain/cap are world radii unless a scale base is declared.
    f32 value=0,gain=0,cap=0,base_radius=0;
    f32 radius(f32 v)const{return base_radius?f32(v*base_radius):v;}
    f32 advance(){
        value=std::min(cap,f32(value+gain));
        return radius(value);
    }
};
inline bool borg_placement_area_clock_valid(const BorgPlacementAreaClock& clock){
    const auto bounded=[](f32 v,f32 low,f32 high){return std::isfinite(v)&&v>=low&&v<=high;};
    if(!clock.base_radius)
        return bounded(clock.value,0,1200)&&bounded(clock.gain,.01f,100)&&bounded(clock.cap,.01f,1200)&&
               clock.cap>clock.value;
    return bounded(clock.base_radius,1,1200)&&bounded(clock.value,0,8)&&bounded(clock.gain,.0001f,8)&&
           bounded(clock.cap,.0001f,8)&&clock.cap>clock.value&&bounded(clock.radius(clock.gain),.01f,100)&&
           bounded(clock.radius(clock.cap),.01f,1200);
}
struct BorgImpactArea {
    BorgBlastTrigger trigger=BorgBlastTrigger::Stage;
    BorgPlacementAreaClock clock{};
    u16 queries=0,damage=0;
    bool shared_shape=false;
    std::vector<BorgAreaVisualLayer> layers{};
    std::string bound_sound;
    u16 visual_ticks()const{return borg_area_visual_ticks(layers);}
};
inline constexpr u16 kBorgPlacementAreaTailMax=120;
inline constexpr u16 kBorgPlacementHpMax=1000;
inline constexpr unsigned kBorgAreaReceivers=12;
enum class BorgAreaReceiverKind:u8 {Sphere,Capsule};
struct BorgAreaReceiver {
    BorgAreaReceiverKind kind=BorgAreaReceiverKind::Sphere;
    u8 bone=0;
    std::array<f32,3> first{},last{}; // one bone; last is unused for a sphere
    f32 radius=0,broad_padding=0; // world units, independent of bone scale
    std::optional<f32> collider_root_y{}; // use the actor basis, not the logical joint
};
// Static stage contact uses the body sole, independently of attack
// receivers and the parts that keep other actors away.
struct BorgStageBody {
    f32 sole=0,limit=0,query_height=0;
};
inline constexpr unsigned kBorgWallSpheres=4;
inline bool borg_area_receiver_valid(const BorgAreaReceiver& shape){
    const auto finite=[](f32 n,f32 lo,f32 hi){return std::isfinite(n)&&n>=lo&&n<=hi;};
    if(shape.bone>=32||!finite(shape.radius,.01f,1000)||!finite(shape.broad_padding,0,1000))return false;
    if(shape.collider_root_y&&(shape.kind!=BorgAreaReceiverKind::Sphere||shape.bone||
                               !finite(*shape.collider_root_y,-500,500)))return false;
    for(f32 n:shape.first)if(!finite(n,-500,500))return false;
    if(shape.kind==BorgAreaReceiverKind::Sphere)return shape.last==std::array<f32,3>{};
    if(shape.kind!=BorgAreaReceiverKind::Capsule)return false;
    for(f32 n:shape.last)if(!finite(n,-500,500))return false;
    return shape.first!=shape.last;
}
struct BorgPlacementAreaFriendly {
    u16 self_damage=0,ally_damage=0;
    bool enabled()const{return self_damage||ally_damage;}
};
struct BorgPlacementAreaAmount {
    f32 carrier_relative=1;
    bool tier_exempt=false,quarter_exempt=false;
};
struct BorgPlacementFlight {
    f32 deceleration=0,amplitude=0,floor_margin=0,anchor_fall=0;
    u16 initial_phase=0,phase_step=0;
};
inline constexpr u8 kBorgAreaRetainedPoseMax=64;
struct BorgPlacementAreaOriginAngles {s8 yaw=0,pitch=0;};
struct BorgPlacementAreaReaction {
    f32 magnitude=0,elevation=0,planar_loss=0,gravity=0,max_fall_speed=0;
    u8 retained_pose_ticks=0;
    std::optional<BorgPlacementAreaOriginAngles> origin_angles{};
};
inline bool borg_placement_area_reaction_valid(const BorgPlacementAreaReaction& r){
    const auto range=[](f32 x,f32 lo,f32 hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
    return range(r.magnitude,1,80)&&(r.origin_angles?r.elevation==0:range(r.elevation,1,89))&&range(r.planar_loss,0,10)&&
           range(r.gravity,.25f,10)&&range(r.max_fall_speed,1,80)&&r.retained_pose_ticks<=kBorgAreaRetainedPoseMax;
}
inline bool borg_placement_flight_valid(const BorgPlacementFlight& flight){
    const auto finite=[](f32 n,f32 lo,f32 hi){return std::isfinite(n)&&n>=lo&&n<=hi;};
    return finite(flight.deceleration,.01f,20.f)&&finite(flight.amplitude,.01f,300.f)&&
           finite(flight.floor_margin,0,500.f)&&finite(flight.anchor_fall,.001f,10.f)&&
           flight.phase_step&&flight.phase_step<=4096;
}
struct BorgPlacementSounds {std::string paid,bound;};
struct BorgPlacementTerminalArea {
    BorgPlacementAreaTrigger trigger=BorgPlacementAreaTrigger::Expiry;
    BorgPlacementAreaClock clock{};
    u16 queries=0,damage=0,retire_delay=0; // 0: default next-visit retirement
    u16 owned_placement_damage=0;
    BorgPlacementAreaFriendly friendly{};
    bool pose_receivers=false; // no fallback to the authored body proxy
    std::optional<BorgPlacementAreaReaction> reaction_flight{};
    std::optional<BorgPlacementAreaAmount> ordered_amount{};
    std::vector<BorgAreaVisualLayer> layers{};
    std::optional<BorgPlacementSounds> sounds{};
};
struct BorgBattleRewindHit {u8 set=0,speed=0,fallback=255;};
struct BorgProjectileSpeedRamp {
    f32 gain=0,cap=0;
    bool spatial=false; // unit launch step, then an independent XYZ speed scalar
};
struct BorgSizeCarrier {
    f32 max_speed=0,gain=0,turn_degrees=0,stop_clearance=0;
    u8 refresh_period=0,return_visits=0;
};
struct BorgSizeRecipientEffect {
    u8 bone=0,delay=0,first_life=0,second_life=0;
    std::array<f32,3> local{};
    u16 first_record=0,second_record=0,scale_percent=100;
    f32 side=0;
};
inline constexpr u16 borg_size_recipient_effect_binding(unsigned projectile,bool second){
    return u16(256+2*projectile+unsigned(second)); // separate from legacy u8 bindings
}
struct BorgProjectileGravityRefit {u16 interval=0;f32 minimum=0,maximum=0,step=0;};
struct BorgProjectileBallisticAim {
    f32 pitch_cap=0;
    std::optional<BorgProjectileGravityRefit> refit;
};
struct BorgBattleBlast {
    BorgBlastTrigger trigger=BorgBlastTrigger::Actor;
    u16 radius=0,damage=0;
    bool include_owner=false; // all living bodies in range; false restricts the pulse to opponents
};
struct BorgBattleClip {
    u8 group=0,choice=0;
    bool operator==(const BorgBattleClip&)const=default;
};
struct BorgIdleJointTranslationScale {
    BorgBattleClip clip;
    u8 joint=0;
    f32 factor=1;
};
struct BorgBattlePoseFollowup {u16 frame=0;BorgBattleClip clip;u16 start=0;};
struct BorgBattlePoseSegment {
    u16 start=0,start_frame=0;BorgBattleClip clip;
    u16 blend=0;bool hold=false;
    // 4CD24 tests the preceding frame. Mode 1 holds the first sample;
    // mode 2 repeats one sample at the end of its transition.
    unsigned wait_visit(unsigned frame)const{
        const auto elapsed=frame-start_frame;
        return elapsed+1+(hold?blend:unsigned(blend&&elapsed>=blend));
    }
};
struct BorgBattleCombo {u8 next=255;u16 open=0;bool requires_hit=false;};
struct BorgBattleMoveDrive {u16 first=0,accelerate_ticks=0,decay_ticks=0;f32 accel=0,cap=0,decay=0,decay_share=1;};
struct BorgBattleMoveApproach {u16 first=0,ticks=0;f32 speed=0,stop_distance=0,turn=0;};
struct BorgStrikeSlide {
    f32 gain=0,cap=0,turn=0,near_distance=0,damping=0,near_damping=0;
    u16 renew=0;
};
struct BorgDrivenStrike {
    u16 turn=0,aim_ticks=0,way_ticks=0,stop_aim=0,brake=0;
    f32 drive=0,blind_share=0,cap=0,near_reach=0,damping=0,near_damping=0,acceleration_share=0;
    u16 renew=0;
};
using BorgLandingStrike=BorgDrivenStrike;
// Two segments of one clip. The first repeats on a sequence branch,
// the second is a single terminal play starting at its authored offset.
struct BorgStepStrike {
    u16 turn=0,aim_ticks=0,way_ticks=0,travel=0,spin_ticks=0;
    u16 mark=0,restart=0,brake=0;
    f32 reach=0,speed=0,damping=0,share=0;
};
// An airborne approach holds the attack pose at a mark until contact
// distance or timeout. Motion pitch is independent of the skeleton.
struct BorgAirStrike {
    u8 joint=0;
    u16 turn=0,aim_ticks=0,travel=0,hold=0,renew=0,fall=0,recovery=0;
    f32 cap=0,gap=0,share=0,damping=0,glide=0,gravity=0,fall_limit=0,height=0;
    bool during_dash=false;
    f32 speed(f32 range)const{return std::min(cap,range/f32(travel));}
};
struct BorgStrikeRing {
    u8 joint=0;
    BorgAreaVisualLayer art;
    bool valid()const{
        if(joint>=32||!art.record||art.record>127||art.material_zero||art.keys.size()<2||
           art.keys.size()>16||art.keys.front().age||art.keys.back().age>120)return false;
        for(unsigned i=0;i<art.keys.size();++i){
            const auto& key=art.keys[i];
            if((i&&art.keys[i-1].age>=key.age)||!(key.alpha>=0&&key.alpha<=1)||
               !(key.scale[0]>=.001f&&key.scale[0]<=8)||key.scale[0]!=key.scale[1]||
               key.scale[1]!=key.scale[2])return false;
        }
        return true;
    }
};
struct BorgShotAim {u8 joint=0;u16 turn=0;f32 damping=0;};
struct BorgShotTravel {
    bool moving=false,stepping=false,airborne=false;
    f32 fall_limit=0,height=0;
    std::optional<f32> trail_speed;
};
struct BorgShotPhases {
    u16 turn_budget=0;
    std::array<u16,3> ends{};
    u16 fall_ticks=0,landing_recovery=0;
    f32 gravity=0,retention=0;
    std::optional<BorgShotTravel> travel;
};
struct BorgRushAim {u8 joint=0;f32 range=0;bool momentum=false;};
struct BorgRushRest {u16 land_mark=0,end_frame=0,recovery=0;f32 gravity=0;};
struct BorgRushFlash {u16 duration=0;std::array<u8,3> rgb{};};
struct BorgDuelCamera {
    u16 ticks=0;
    f32 reach=0;
    s16 pitch=0;
    std::array<s16,4> starts{};
    bool valid()const{
        return ticks&&ticks<=600&&reach>=.01f&&reach<=100&&pitch>-16384&&pitch<16384&&
            std::none_of(starts.begin(),starts.end(),[](s16 angle){return angle==-32768;});
    }
    s16 yaw(u8 pick,u8 mirror)const{
        const auto angle=starts[pick&3];
        return mirror&0x10?s16(-angle):angle;
    }
};
struct BorgRush {
    u16 start=0,travel=0,brake=0,through=0,aim_ticks=0;
    f32 speed=0,share=0,hit_share=0,lift=0,damping=0,turn=0,glide=0;
    std::optional<BorgRushAim> aim{};
    std::optional<BorgRushRest> tail{};
    std::optional<BorgRushFlash> flash{};
    std::optional<BorgDuelCamera> hit_camera{};
    bool pulses=false,pass_bodies=false;
    u16 turn_word()const{return u16(std::lround(turn*32768.f/3.14159265359f));}
    unsigned rest()const{return unsigned(start)+travel+brake;}
};
enum class BorgBattleTrailBlend:u8 {Alpha=1,Additive=2,Subtract=4};
struct BorgBattleSlashArc {
    // Source trail records hold lifetime in ticks; `segments` is the legacy
    // profile field name and now carries that lifetime, not a sample count.
    u16 first=0,last=0;u8 joint=0,r=0,g=0,b=0,segments=0;
    std::array<f32,3> start{},end{};
    f32 opacity=0.5f;
    u16 picture=0; // source picture key: 0 plain, otherwise 1-based source key
    BorgBattleTrailBlend blend=BorgBattleTrailBlend::Additive;
    bool follows_unit=false,lies_across=false;
};
struct BorgBattleStockDefinition {
    std::string id;u16 capacity=0,refill_ticks=0; // zero is explicit return-only stock
    bool add_on_debit=false;
};
struct BorgBattleProjectileDefinition {
    std::string id;BorgAttackVisual visual=BorgAttackVisual::Bullet;
    u8 count=0;f32 speed=0,rise=0,gravity=0,spread=0,radius=0;
    u16 lifetime=0,damage=0;BorgProjectileFloor floor=BorgProjectileFloor::Ignore;
    u16 walk_percent=0,walk_ticks=0; // optional accepted-hit effect, never aim-target based
    u16 pull_units=0; // one deferred caster step toward the accepted recipient snapshot
    bool ignore_actors=false;
    std::optional<BorgBattleBlast> blast;
    BorgProjectileReturn stock_return=BorgProjectileReturn::None;
    std::optional<BorgBattleGuidance> guidance;
    std::optional<BorgSustainedBeam> sustained;
    std::optional<BorgBeamSweep> beam_sweep;
    std::optional<BorgBombProximity> proximity;
    std::optional<BorgBombAttraction> attraction;
    std::optional<BorgSmoke> smoke;
    std::optional<BorgInkOverlay> ink;
    std::optional<BorgBlastAccuracy> accuracy;
    bool accuracy_sensitive=false;
    u16 fuse_tail=0;
    u8 blast_children=255;
    std::optional<BorgFlightChildren> flight_children;
    std::optional<BorgImpactChildren> impact_children;
    std::optional<BorgImpactTrail> impact_trail;
    std::optional<BorgImpactHazard> impact_hazard;
    std::optional<BorgImpactArea> impact_area;
    bool impact_world_space=false;
    std::optional<BorgBattleRewindHit> rewind_hit;
    u8 plant_on_stage=255;
    std::optional<BorgBattleSocket> socket;
    std::optional<BorgProjectileLook> look;
    std::optional<BorgProjectileRecordLook> record_look;
    std::optional<BorgProjectileRecordTrail> record_trail;
    std::optional<BorgImpactRecord> impact_record;
    std::optional<BorgImpactSound> impact_sound;
    std::optional<BorgProjectileAnimation> animation;
    bool launch_body_heading=false;
    bool launch_bone_heading=false; // source joint Z axis at the release pose
    std::string launch_sound;
    bool continue_after_actor_hit=false; // one accepted contact per round actor slot
    u8 actor_contact_return_visits=0; // closed to contact while its carrier slot is still occupied
    std::optional<BorgProjectileSpeedRamp> speed_ramp;
    std::vector<BorgAreaReceiver> flight_capsules;
    u8 socket_return_visits()const{
        return guidance&&guidance->socket?guidance->socket->return_visits:0;
    }
    std::optional<BorgProjectileBallisticAim> ballistic_aim;
    u16 placement_hp=0; // opt-in dual-role placement and paid refusal lifecycle
    bool hits_placements=false; // explicit direct-shot permission, not general object collision
    std::optional<BorgBattlePlacementLaunch> placement_launch;
    std::optional<BorgBattlePlacementLaunch> placement_launch_even;
    std::optional<BorgPlacementFlight> placement_flight;
    std::optional<f32> placement_sweep_threshold; // published shape, independent of flight
    std::optional<BorgPlacementTerminalArea> placement_terminal_area;
    s8 size_contact_steps=0; // zero-HP direct cast, using the opted receiver sphere
    std::optional<BorgSizeCarrier> size_carrier; // authored swept-sphere receiver lane
    std::optional<BorgSizeRecipientEffect> size_recipient_effect;
    const std::vector<BorgAreaVisualLayer>* area_layers()const{
        return impact_area?&impact_area->layers:placement_terminal_area?&placement_terminal_area->layers:nullptr;
    }
};
inline constexpr u8 kBorgActorContactReturnLimit=8;
inline bool borg_has_scoped_actor_contact(const BorgBattleProjectileDefinition& a){
    return a.continue_after_actor_hit||a.actor_contact_return_visits;
}
inline bool borg_scoped_actor_contact_valid(const BorgBattleProjectileDefinition& a){
    // Neither opt-in silently skips an authored actor retirement effect.
    return a.count==1&&a.damage&&!a.ignore_actors&&!a.sustained&&!a.guidance&&!a.blast&&
           a.actor_contact_return_visits<=kBorgActorContactReturnLimit&&
           !(a.continue_after_actor_hit&&a.actor_contact_return_visits)&&
           a.floor!=BorgProjectileFloor::Land&&a.stock_return==BorgProjectileReturn::None&&
           !a.walk_ticks&&!a.pull_units&&!a.rewind_hit&&a.plant_on_stage==255&&
           !a.flight_children&&!a.impact_children&&!a.impact_trail&&!a.impact_hazard&&!a.impact_area&&
           (!a.impact_record||a.impact_record->lane!=BorgImpactLane::Actor)&&
           (!a.impact_sound||a.impact_sound->lane!=BorgImpactLane::Actor);
}
inline bool borg_size_contact_valid(const BorgBattleProjectileDefinition& a){
    return a.size_contact_steps>=-2&&a.size_contact_steps<=2&&a.size_contact_steps&&
           a.count==1&&!a.damage&&!a.ignore_actors&&!a.spread&&a.floor==BorgProjectileFloor::Ignore&&
           a.stock_return==BorgProjectileReturn::None&&!a.sustained&&!a.guidance&&!a.blast&&
           !a.ballistic_aim&&!a.accuracy_sensitive&&!a.speed_ramp&&!a.beam_sweep&&!a.proximity&&!a.attraction&&
           !a.walk_ticks&&!a.pull_units&&!a.rewind_hit&&a.plant_on_stage==255&&!borg_has_scoped_actor_contact(a)&&
           !a.flight_children&&!a.impact_children&&!a.impact_trail&&!a.impact_hazard&&!a.impact_area&&
           !a.impact_record&&!a.impact_sound&&!a.placement_hp&&!a.hits_placements;
}
inline bool borg_size_carrier_valid(const BorgBattleProjectileDefinition& a){
    if(!a.size_carrier)return true;
    const auto& c=*a.size_carrier;
    const auto within=[](f32 v,f32 low,f32 high){return std::isfinite(v)&&v>=low&&v<=high;};
    return borg_size_contact_valid(a)&&a.socket&&!a.socket->aim_height&&!a.launch_body_heading&&
           !a.rise&&!a.gravity&&!a.record_trail&&a.radius>.1f&&
           within(a.speed,.01f,140.f)&&within(c.max_speed,a.speed,140.f)&&within(c.gain,.01f,20.f)&&
           within(c.turn_degrees,0,45)&&within(c.stop_clearance,0,1000)&&
           c.refresh_period>=1&&c.refresh_period<=60&&c.return_visits>=1&&c.return_visits<=kBorgActorContactReturnLimit;
}
inline bool borg_size_recipient_effect_valid(const BorgBattleProjectileDefinition& a){
    if(!a.size_recipient_effect)return true;
    const auto& fx=*a.size_recipient_effect;
    const auto within=[](f32 v,f32 low,f32 high){return std::isfinite(v)&&v>=low&&v<=high;};
    return a.size_carrier&&fx.bone<32&&fx.delay&&fx.delay<=127&&fx.first_life>=fx.delay&&fx.first_life<=127&&
           fx.second_life&&fx.second_life<=127&&fx.first_record<256&&fx.second_record<256&&
           fx.scale_percent>=1&&fx.scale_percent<=400&&within(fx.side,1,200)&&
           std::all_of(fx.local.begin(),fx.local.end(),[&](f32 n){return within(n,-500,500);});
}
inline bool borg_plain_placement_projectile(const BorgBattleProjectileDefinition& a){
    return a.count==1&&a.damage&&!a.ignore_actors&&!a.spread&&a.floor!=BorgProjectileFloor::Land&&
           a.stock_return==BorgProjectileReturn::None&&!a.sustained&&!a.guidance&&!a.blast&&
           !a.socket&&!a.ballistic_aim&&!a.speed_ramp&&!a.accuracy_sensitive&&
           !a.walk_ticks&&!a.pull_units&&!a.rewind_hit&&a.plant_on_stage==255&&!borg_has_scoped_actor_contact(a)&&
           !a.flight_children&&!a.impact_children&&!a.impact_trail&&!a.impact_hazard&&!a.impact_area&&
           !a.impact_record&&!a.impact_sound&&a.launch_sound.empty();
}
inline bool borg_impact_lane_reachable(const BorgBattleProjectileDefinition& attack,BorgImpactLane lane){
    switch(lane){
    case BorgImpactLane::Actor:return !attack.ignore_actors;
    case BorgImpactLane::Floor:return attack.floor==BorgProjectileFloor::Retire;
    case BorgImpactLane::Stage:return attack.floor==BorgProjectileFloor::StageRetire;
    }
    return false;
}
inline bool borg_impact_pattern_valid(const BorgBattleProjectileDefinition& a,const BorgImpactPattern& p){
    return !a.sustained&&borg_impact_lane_reachable(a,p.lane)&&p.count&&p.count<=32&&p.interval&&p.interval<=30&&
           p.first_delay<=120&&p.advance<=80&&u32(p.radius)+u32(p.count)*p.advance<=1200&&
           std::isfinite(p.degrees)&&std::abs(p.degrees)<=180&&p.arms&&p.arms<=8;
}
inline bool borg_projectile_return_reachable(const BorgBattleProjectileDefinition& attack,BorgProjectileReturn reason){
    switch(reason){
    case BorgProjectileReturn::None:case BorgProjectileReturn::Expiry:return true;
    case BorgProjectileReturn::Actor:return !attack.ignore_actors;
    case BorgProjectileReturn::Floor:return attack.floor==BorgProjectileFloor::Retire;
    case BorgProjectileReturn::Remote:return attack.blast&&attack.blast->trigger==BorgBlastTrigger::Remote;
    case BorgProjectileReturn::Stage:return attack.floor==BorgProjectileFloor::StageRetire;
    case BorgProjectileReturn::ExpiryOrProximity:return attack.proximity.has_value();
    }
    return false;
}
inline bool borg_blast_trigger_reachable(const BorgBattleProjectileDefinition& attack,BorgBlastTrigger trigger){
    const bool floor=attack.floor==BorgProjectileFloor::Retire;
    switch(trigger){
    case BorgBlastTrigger::Actor:return !attack.ignore_actors;
    case BorgBlastTrigger::Floor:return floor;
    case BorgBlastTrigger::Stage:return attack.floor==BorgProjectileFloor::StageRetire;
    case BorgBlastTrigger::Impact:return floor||attack.floor==BorgProjectileFloor::StageRetire||!attack.ignore_actors;
    case BorgBlastTrigger::Expiry:case BorgBlastTrigger::Remote:return true;
    }
    return false;
}
struct BorgBattleRelease {
    u16 frame=0;u8 stock=255,cost=0,projectile=0;
    std::array<u8,kBorgReleaseFollowups> followups{};
    u8 count=0;
    bool return_pair=false;
    std::string debit_sound{};
};
struct BorgBattleEntryStock {u8 stock=255,minimum=0;};
struct BorgReleaseAimGate {u16 frame=0,timeout=0;f32 half_angle=0;};
// Grounded, unit-step, direct volley. The close branch belongs to a
// separate move. The upper lane supplies the cue, never the button edge.
struct BorgTurningVolley {
    f32 close_range=0;
    u16 turn_step=0,aim_budget=0,rearm=0,repeat_budget=0;
    BorgBattleClip windup;
    u16 blend=0,windup_end=0,shot_end=0,terminal_wait=0,repeat_blend=0;
    unsigned cue()const{return unsigned(blend)+windup_end;}
    unsigned completion()const{return cue()+shot_end+terminal_wait;}
    unsigned windup_frame(unsigned frame)const{return frame<blend?0:frame-blend+1;}
};
struct BorgBattleDetonation {u16 frame=0;u8 projectile=0;bool landed_only=false,first_eligible=false;};
struct BorgBattleHeldFire {
    u8 stock=255,cost=0,projectile=0;
    u16 warmup=0,slow_interval=0,fast_interval=0,cooldown=0;
};
// One hit token per window, even when several volumes touch on the same tick.
// Posed volumes use their own bone. Placed volumes share a socket origin and
// use the root axes for offsets from that origin.
inline constexpr unsigned kBorgSwingVolumes=4;
struct BorgSwingVolume {
    BorgAreaReceiver shape;
    u16 last=0;
    bool placed=false;
    u8 repeat_ticks=0;
};
// A socket child has an opening visit plus this many additional visits.
// Its owner is the physical actor, independent of the action that spawned it.
struct BorgAttachedSwing {
    u16 extra_visits=0;
    std::string hit_sound;
};
struct BorgBattleMelee {
    u16 first=0,last=0,damage=0;
    f32 reach=0,radius=0,height=0,half_height=0;
    bool centered=false;
    std::vector<BorgSwingVolume> volumes{};
    bool repeats()const{
        return std::any_of(volumes.begin(),volumes.end(),[](const auto& v){return v.repeat_ticks!=0;});
    }
    bool valid_volumes()const{
        if(volumes.empty())return true;
        if(volumes.size()>kBorgSwingVolumes)return false;
        u16 end=0;
        for(const auto& v:volumes){
            if(!borg_area_receiver_valid(v.shape)||v.shape.collider_root_y||v.shape.broad_padding||
               v.last<first||v.last>last||v.placed!=volumes.front().placed||v.repeat_ticks>127||
               (v.placed&&v.repeat_ticks)||
               (v.placed&&(v.shape.bone!=volumes.front().shape.bone||v.shape.kind!=BorgAreaReceiverKind::Sphere)))
                return false;
            end=std::max(end,v.last);
        }
        return end==last;
    }
};
enum class BorgBattleAttackKind:u8 {Shot=1,Melee=2,Blast=4};
struct BorgBattleGuard {
    u16 first=0,last=0;
    f32 half_angle=0;
    u8 contacts=0,mask=0;
};
struct BorgBattleEmitter {
    std::string id;
    u8 watches=0,projectile=0;
    f32 side=0,height=0,behind=0;
    u16 lifetime=0;
};
struct BorgBattleEmitterDeploy {u16 frame=0;u8 emitter=0;};
struct BorgPowerField {
    u16 frame=0,radius=0,ticks=0,damage_percent=100,visual_percent=100;
    f32 forward=0,height=0;
};
struct BorgSlowField {
    u16 frame=0,radius=0,ticks=0,actor_percent=100,shot_percent=100;
    f32 forward=0,height=0;
    bool break_guidance=false;
};
enum class BorgFieldShape:u8 {Sphere,Box};
enum class BorgFieldScope:u8 {All,Enemies,Allies,Source};
enum class BorgFieldEffectKind:u8 {ActorSpeed,ShotSpeed,ShotDamage,ShotSize,BreakGuidance};
struct BorgFieldEffect {BorgFieldEffectKind kind;BorgFieldScope scope;u16 value;};
struct BorgFieldShotPull {BorgFieldScope scope=BorgFieldScope::Enemies;f32 acceleration=0;};
struct BorgFieldPullPoint {f32 forward=0,height=0;u16 minimum=0;};
struct BorgFieldActorPull {
    BorgFieldScope scope=BorgFieldScope::Enemies;f32 step=0,half_angle=0;
    std::optional<BorgFieldPullPoint> point;
    bool repel=false;
};
struct BorgFieldCoreDamage {BorgFieldScope scope=BorgFieldScope::Enemies;u16 radius=0,damage=0,interval=0;};
struct BorgFieldDebit {std::string stock;u16 cost=0;};
struct BorgFieldDrift {f32 speed=0,deceleration=0;bool active_while_moving=false;};
struct BorgFieldSlot {std::string id;bool on_ready=false;};
inline constexpr unsigned kBorgFieldEffects=8,kBorgFieldTextureSide=32,kBorgFieldTextureBytes=32*32*4;
struct BorgField {
    u16 frame=0,ticks=0;
    f32 forward=0,height=0;
    BorgFieldShape shape=BorgFieldShape::Sphere;
    std::array<u16,3> extent{};
    std::array<u8,4> tint{};
    std::vector<BorgFieldEffect> effects;
    std::string texture;
    bool follow=false;
    std::optional<BorgBattleSocket> socket;
    std::optional<BorgFieldShotPull> shot_pull;
    std::optional<BorgFieldCoreDamage> core_damage;
    std::optional<BorgFieldDebit> debit;
    std::optional<BorgFieldActorPull> actor_pull;
    std::optional<BorgFieldDrift> drift{};
    std::optional<BorgFieldSlot> slot{};
};
struct BorgAnchorFence {u16 radius=0,damage=0,ticks=0;u8 recoil=0;};
struct BorgBattleAnchorSet {std::string id;u8 capacity=0;std::optional<BorgAnchorFence> fence{};bool return_on_reach=false;};
struct BorgBattleAnchorMarker {
    u16 frame=0;u8 set=0,stock=255,cost=0,rewind_speed=0;f32 forward=0,height=0;
};
struct BorgBattlePartSpin {u8 bone=0,axis=0;u16 period=0;bool reverse=false;};
struct BorgBattlePartMotion {u8 bone=0;BorgBattleClip clip;u16 first=0,count=0;};
struct BorgBattlePartScroll {u8 bone=0,axis=0;u16 period=0;bool reverse=false;};
struct BorgBattlePartPose {std::array<f32,3> offset{},degrees{};};
enum class BorgPartBasis:u8 {Bone,WorldZyx,BoneZyx,ParentAligned,ParentAverage};
struct BorgPlacementPart {u8 parity=0;f32 growth=0;};
struct BorgBattlePartSlot {
    std::string id;u8 bone=0;u16 record=0;std::optional<BorgBattlePartPose> pose;
    std::array<u16,3> turn_step{}; // binary angle units per visible pose update; zero snaps
    BorgPartBasis basis=BorgPartBasis::Bone;
    std::optional<BorgBattlePartSpin> mount_spin; // only axis, period and direction are used
    std::array<s16,3> turn_start{};
    std::optional<BorgPlacementPart> placement{};
};
struct BorgBattlePartSwap {
    u8 slot=0;u16 first=0,last=0,record=0;
    std::optional<BorgBattlePartPose> pose;
    std::optional<u8> bone;
    std::optional<u8> stock{};
};
enum class BorgPartMaterialPlayback:u8 {Once,Loop,Sample};
struct BorgBattlePartMaterial {u16 record=0,clip=0,first=0,last=0;BorgPartMaterialPlayback playback=BorgPartMaterialPlayback::Once;};
struct BorgMoveCharge {u16 ticks=0;};
template<unsigned Cells> struct BorgDamageTeamRows {
    std::array<std::array<f32,Cells>,2> sides{};
    u8 declared=0;
    const std::array<f32,Cells>* find(unsigned team)const{
        return declared==3&&team<sides.size()?&sides[team]:nullptr;
    }
};
using BorgDamageRoleRows=BorgDamageTeamRows<2>;
using BorgDamageLadderRows=BorgDamageTeamRows<kBorgDamageLadderCells>;
struct BorgDamageIndexedRole {
    BorgDamageTeamRows<kBorgDamageSettings> setting;
    BorgDamageTeamRows<kBorgDamageRanks> rank;
    bool complete()const{return setting.declared==3&&rank.declared==3;}
    std::array<f32,2> select(u8 team,u8 setting_index,u8 rank_index)const{
        return {setting.sides[team][setting_index],rank.sides[team][rank_index]};
    }
};
struct BorgDamageLadderRates {f32 hp=1.f,force=1.f;};
struct BorgContactTier {u8 charge=0;bool scale=true;};
struct BorgDamageTierTable {u16 idle_ticks=0;std::array<f32,kBorgDamageTierCells> factors{};};
inline constexpr unsigned kBorgContactSoundBands=4,kBorgContactSoundLanes=13;
struct BorgContactSound {u8 lane=0;std::array<std::string,2> paths;};
inline constexpr unsigned kBorgContactImpactLayers=3;
struct BorgContactImpactLayer {u16 record=0,scale_percent=100,ticks=0;};
inline constexpr unsigned kBorgContactPoseHoldMax=7;
struct BorgContactPoseHold {u8 ticks=0;bool both_bodies=false;};
inline constexpr u8 borg_contact_impact_slot(unsigned move,unsigned team,unsigned layer){
    return u8(kBorgBattleAttacks+(move*2+team)*kBorgContactImpactLayers+layer);
}
struct BorgWalkAimPose {
    std::array<BorgBattleClip,3> clips{}; // positive, centre, negative
    u16 upper_blend=0,lower_blend=0,return_blend=0,turn=0,limit=0;
};
struct BorgThrowAim {
    bool negative_x=false;
    f32 degrees=0;
    u16 stationary_turn=0,budget=0;
    bool retain=false;
};
struct BorgBattleMove {
    std::string id;std::string action_sound; // authored per-move sound; empty plays nothing
    BorgBattleButton button=BorgBattleButton::B;BorgBattleContext context=BorgBattleContext::Any;
    u16 priority=0,duration=0;BorgBattleClip clip;
    bool static_pose=false;
    bool free_release=false;
    u16 pose_start=0;
    std::optional<BorgWalkAimPose> walk_aim;
    std::optional<BorgThrowAim> throw_aim;
    u16 both_blend=0;
    u32 held_pose_frame(u32 visits,u32 duration)const{
        return pose_start+visits-std::min(visits,duration);
    }
    bool pose_authored_loop_window=false;
    std::optional<BorgBattlePoseFollowup> pose_followup{};
    std::vector<BorgBattlePoseSegment> pose_segments;
    bool full_body_action=false;
    std::optional<BorgShotAim> shot_aim{};
    std::optional<BorgShotPhases> shot_phases{};
    const BorgShotTravel* shot_travel()const{
        return shot_phases&&shot_phases->travel?&*shot_phases->travel:nullptr;
    }
    std::optional<BorgBattleCombo> combo_next{};
    bool chain_only=false;
    std::optional<BorgBattleMoveDrive> move_drive{};
    std::optional<BorgBattleMoveApproach> move_approach{};
    std::optional<BorgStrikeSlide> strike_slide{};
    std::optional<BorgLandingStrike> landing_strike{};
    std::optional<BorgDrivenStrike> chain_strike{};
    std::optional<BorgStepStrike> step_strike{};
    std::optional<BorgAirStrike> air_strike{};
    std::optional<BorgStrikeRing> strike_ring{};
    const BorgDrivenStrike* driven_strike()const{
        return landing_strike?&*landing_strike:chain_strike?&*chain_strike:nullptr;
    }
    bool ground_strike()const{return driven_strike()||step_strike;}
    std::optional<BorgRush> rush{};
    bool rush_glide()const{return rush&&rush->aim&&rush->aim->momentum;}
    std::optional<BorgAttachedSwing> attached_swing{};
    std::optional<BorgShotAim> joint_aim()const{
        if(rush&&rush->aim)return BorgShotAim{rush->aim->joint,rush->turn_word(),1};
        return shot_aim;
    }
    unsigned segment_start(unsigned index,unsigned rush_rest)const{
        return rush&&rush_rest&&index+1==pose_segments.size()?rush_rest:pose_segments[index].start;
    }
    std::vector<BorgBattleSlashArc> slash_arcs;
    std::optional<u16> aim_lock;
    std::vector<BorgBattleRelease> releases;
    std::optional<BorgBattleEntryStock> entry_stock{};
    u16 placement_cooldown=0; // fresh grounded input gate, not a release delay
    std::optional<BorgReleaseAimGate> release_gate{};
    std::optional<BorgTurningVolley> turning_volley{};
    BorgBattleActivation activation=BorgBattleActivation::Press;
    u16 minimum_hold=0,maximum_hold=0,tap_window=0;
    u8 hold_cycles=0; // maximum total cycles including entry, zero means no repeat
    f32 entry_range=0; // zero is no proximity predicate; not a contact observation
    std::optional<BorgBattleMelee> melee;
    std::vector<BorgBattleMelee> extra_melee;
    u16 contact_power=0; // optional base for this move's direct contacts only
    bool contact_minimum_hp=false; // keep positive final direct damage from truncating to zero
    bool damage_credit_ladders=false; // this direct move uses the package's outgoing HP/force rows
    std::optional<BorgContactTier> contact_tier{};
    std::optional<u8> contact_tier_reset_wear{};
    std::array<std::optional<BorgContactSound>,kBorgContactSoundBands> contact_sounds{};
    std::array<std::vector<BorgContactImpactLayer>,2> contact_impacts;
    std::optional<BorgContactPoseHold> contact_pose_hold{};
    std::optional<BorgBattleHeldFire> held_fire;
    std::optional<BorgBattleDetonation> detonation;
    std::optional<BorgBattleGuard> guard;
    std::optional<BorgMoveCharge> charge;
    std::vector<BorgBattleEmitterDeploy> emitters;
    std::optional<BorgPowerField> power_field;
    std::optional<BorgSlowField> slow_field;
    std::optional<BorgField> field;
    std::vector<BorgBattleAnchorMarker> anchors;
    std::vector<BorgBattlePartSpin> part_spins;
    std::vector<BorgBattlePartMotion> part_motions;
    std::vector<BorgBattlePartScroll> part_scrolls;
    std::vector<BorgBattlePartSwap> part_swaps;
    u8 reaction_mode=1; // attacker move-table +0x0E; mode 4 needs a scoped body root
    bool reaction_mode_declared=false;
    bool reaction_linked_owner=false; // late sample of a direct projectile's round-owned caster
    s8 reaction_yaw_offset=0,reaction_pitch_offset=0; // table +0x14/+0x15
    bool reaction_offset_declared=false;
    bool uses_socket_guidance(const std::vector<BorgBattleProjectileDefinition>& shots)const{
        const auto guided=[&](u8 index){
            return index<shots.size()&&shots[index].guidance&&shots[index].guidance->socket;
        };
        for(const auto& release:releases){
            if(guided(release.projectile))return true;
            for(unsigned i=0;i<release.count&&i<release.followups.size();++i)
                if(guided(release.followups[i]))return true;
        }
        return false;
    }
    unsigned last_marker()const{
        if(held_fire)return duration-1; // every frame in the presentation loop must exist
        unsigned deploy=0;
        for(const auto& marker:emitters)deploy=std::max<unsigned>(deploy,marker.frame);
        for(const auto& marker:anchors)deploy=std::max<unsigned>(deploy,marker.frame);
        unsigned extra=melee?melee->last:0u;
        for(const auto& window:extra_melee)extra=std::max<unsigned>(extra,window.last);
        for(const auto& arc:slash_arcs)extra=std::max<unsigned>(extra,arc.last);
        return std::max<unsigned>({releases.empty()?0u:unsigned(releases.back().frame),extra,deploy,
                                    detonation?detonation->frame:0u,guard?guard->last:0u,power_field?power_field->frame:0u,
                                    slow_field?slow_field->frame:0u,field?field->frame:0u});
    }
};
struct BorgAreaReactionHeading {
    u16 duration=0;
    f32 pose_rate=0;
};
inline bool borg_area_reaction_heading_valid(const BorgAreaReactionHeading& spec){
    return spec.duration>=1&&spec.duration<=600&&std::isfinite(spec.pose_rate)&&spec.pose_rate>=0&&spec.pose_rate<=2;
}
struct BorgAreaReactionLanding {
    u8 body_probe=0;
    std::array<u8,2> feet{};
    f32 centre_allowance=0,foot_clearance=0,weight=0;
};
enum class BorgLandingProgramSlot:u8 {Drag,Settle,Recovery};
struct BorgLandingClipWindow {BorgBattleClip clip;u16 first=0,last=0;};
struct BorgAreaReactionRecovery {
    std::array<BorgLandingClipWindow,3> windows{};
    u16 idle_frame=0,ground_frame=0;
};
inline bool borg_area_reaction_recovery_valid(const BorgAreaReactionRecovery& p){
    for(const auto& w:p.windows)
        if(w.clip.group>=16||w.clip.choice>=128||w.first>=w.last||w.last>600)return false;
    const auto& recovery=p.windows[unsigned(BorgLandingProgramSlot::Recovery)];
    // Even at the fastest supported rate, neither marker shares an
    // end visit. Same-frame idle and ground pose markers are allowed.
    return recovery.first<p.idle_frame&&p.idle_frame<=p.ground_frame&&p.ground_frame+2u<=recovery.last;
}
struct BorgCameraBody {
    f32 height=0,width=0;
    bool valid()const{return height>=1&&height<=4000&&width>=1&&width<=4000;}
};
struct BorgBattleCameraFollow {
    f32 height=0,minimum=0,maximum=0;
    std::array<f32,2> lower{},upper{}; // grounded, airborne
    bool valid()const{
        if(!(height>=1&&height<=4000&&minimum>=10&&minimum<=maximum&&maximum<=20000))return false;
        for(unsigned i=0;i<2;++i)
            if(!(lower[i]>=-1&&lower[i]<=upper[i]&&upper[i]<=1))return false;
        return true;
    }
};
struct BorgBattleCpuPursuit {
    bool planar=false;
    f32 arrival=0,timer_speed=0;
    u16 amplitude=0;
    bool valid()const{
        return arrival>=1&&arrival<=20000&&timer_speed>=.4f&&timer_speed<=32&&amplitude>=40&&amplitude<=127;
    }
};
struct BorgBattleGroundDrive {
    f32 entry=0,walk=0,dash=0;
    bool valid()const{return entry>=.4f&&entry<=walk&&walk<=16&&dash>=walk&&dash<=32;}
};
struct BorgBattleGroundWalk {
    std::array<f32,5> entry{};
    f32 travel=0,steer=0;
    u16 front=0,back=0;
    bool clear_on_stop=false,damp_on_stop=false;
    bool valid()const{
        return std::all_of(entry.begin(),entry.end(),[](f32 v){return v>=0&&v<=25;})&&
            travel>=.4f&&travel<=25&&steer>0&&steer<=1&&front&&front<=back&&back<=120&&
            !(clear_on_stop&&damp_on_stop);
    }
};
struct BorgBattleWalkCycle {
    u16 loop=0,end=0,reselect_after=0;
    bool valid()const{
        return loop<=255&&loop<end&&end<=8192&&
            (!reselect_after||(!loop&&reselect_after<end));
    }
};
struct BorgBattleWalkStop {
    u16 blend=0,end=0;
    bool valid()const{return blend&&blend<=120&&end&&end<=8192;}
};
struct BorgBattleWalkBrake {
    u16 start=0,blend=0;
    f32 retention=0;
    // A separate nonlooping clip can continue into a timed idle wait.
    struct Separate {BorgBattleClip clip;u16 end=0,idle_wait=0;};
    std::optional<Separate> separate{};
    bool valid(const BorgBattleWalkCycle& cycle,const BorgBattleWalkStop& idle)const{
        if(!blend||blend>120||!(retention>0&&retention<1))return false;
        if(separate)return !cycle.reselect_after&&!start&&separate->clip.group<16&&separate->clip.choice<128&&
            blend<separate->end&&separate->end<=8192&&idle.blend<separate->idle_wait&&separate->idle_wait<idle.end;
        return cycle.reselect_after&&start==cycle.reselect_after+1&&start+blend<cycle.end;
    }
};
struct BorgBattleGroundDash {
    u16 cue=0,hold=0;
    std::vector<f32> settle;
    unsigned end_frame()const{return cue+unsigned(settle.size());}
    unsigned duration()const{return end_frame()+hold;}
    bool valid()const{
        return cue>0&&hold>0&&!settle.empty()&&settle.size()<=60&&duration()<=60&&
            std::all_of(settle.begin(),settle.end(),[](f32 speed){return speed>=0&&speed<=32;});
    }
};
struct BorgStepDash {
    u16 rest=0;
    f32 near_distance=0,far_distance=0,angle=0,far_angle=0,turn_share=0;
};
struct BorgBattleGroundJump {
    f32 launch=0,rise_gravity=0,fall_gravity=0,fall_steer=0;
    u16 rise_visits=0;
    bool valid()const{
        return launch>=2&&launch<=40&&rise_visits>=1&&rise_visits<=60&&
            rise_gravity>=.01f&&rise_gravity<=4&&rise_gravity*rise_visits<launch&&
            fall_gravity>=.01f&&fall_gravity<=8&&fall_steer>=0&&fall_steer<=16;
    }
};
struct BorgAirDashBlend {
    u16 windup=0,drive=0,recovery=0,fall=0;
};
struct BorgAirMeter {
    u16 capacity=0,delay=0,refill=0;
    std::array<u16,4> costs{}; // lift entry/update, dash handoff/active
    bool valid()const{
        return capacity&&capacity<=10000&&delay<=120&&refill&&refill<=capacity&&
            std::all_of(costs.begin(),costs.end(),[&](u16 n){return n&&n<=capacity;});
    }
};
struct BorgMeteredLiftSpec {
    f32 launch=0,relaunch=0,acceleration=0,turn=0,initial_speed=0;
    f32 speed_limit=0,rise_limit=0,fall_limit=0,damping=0,snap_damping=0;
    u16 pitch=0,ready_delay=0;
    std::array<u16,5> turns{};
    bool valid()const{
        return launch>0&&launch<=32&&relaunch>0&&relaunch<=32&&acceleration>0&&acceleration<=4&&
            pitch<=16384&&turn>=0&&turn<=1&&initial_speed>=0&&initial_speed<=32&&
            speed_limit>0&&speed_limit<=32&&rise_limit>0&&rise_limit<=32&&fall_limit>0&&fall_limit<=48&&
            damping>=0&&damping<=1&&snap_damping>=0&&snap_damping<=1&&ready_delay<=120&&
            std::all_of(turns.begin(),turns.end(),[](u16 n){return n>=1&&n<=120;});
    }
};
struct BorgMeteredLiftClips {
    BorgBattleClip takeoff{},rise{},fall{};
    u16 takeoff_end=0,fall_end=0,fall_blend=0,tail_blend=0;
};
struct BorgMeteredRelaunchClips {
    BorgBattleClip opening{};
    u16 end=0,opening_blend=0,rise_blend=0,fall_blend=0,tail_blend=0;
};
struct BorgBattleAirDashDrive {
    u16 visits=0,loop_start=0;
    f32 speed=0,planar_loss=0,gravity=0;
    std::optional<u16> hold_frame;
    bool valid()const{
        return visits>=1&&visits<=60&&loop_start<=600&&speed>=.4f&&speed<=32&&
            (!hold_frame||(!loop_start&&*hold_frame<=600))&&
            planar_loss>=0&&planar_loss<=4&&planar_loss*(visits-1)<speed&&gravity>=.01f&&gravity<=8;
    }
};
struct BorgBattleAirDashWindup {
    BorgBattleClip clip{};
    f32 carry=0;
    std::array<u16,5> turn_updates{};
    std::optional<u16> elapsed_wait;
    bool valid()const{
        return clip.group<16&&clip.choice<128&&carry>=0&&carry<=1&&
            (!elapsed_wait||(*elapsed_wait>=1&&*elapsed_wait<=59))&&
            std::all_of(turn_updates.begin(),turn_updates.end(),[](u16 visits){return visits>=1&&visits<=59;});
    }
};
struct BorgBattleAirDashRecovery {
    BorgBattleClip clip{};
    u16 end_frame=0;
    f32 retention=0,gravity=0,steer=0;
    u16 start_frame=0;
    bool valid()const{
        return clip.group<16&&clip.choice<128&&start_frame<end_frame&&end_frame<=120&&
            retention>=0&&retention<=1&&gravity>=.01f&&gravity<=8&&steer>=0&&steer<=16;
    }
};
struct BorgAirDashRecoveryFollowup {
    u16 end_frame=0,blend=0; // second request uses the ordinary air clip
};
inline constexpr unsigned kBorgMotionSamples=8;
// A small model-bound GFSE bank shared by the two neutral swings and
// one non-looping, two-lane move. Only frame thresholds at unit scale.
struct BorgNeutralMotionSounds {
    ActorSoundEventBank bank;
    std::string move;
    std::array<u8,2> scripts{};
    u16 end_frame=0;
    std::optional<u16> landing;
    struct Sample {u16 cue;std::string path;};
    std::vector<Sample> samples;
    unsigned index(u16 cue)const{
        for(unsigned i=0;i<samples.size();++i)if(samples[i].cue==cue)return i;
        return unsigned(samples.size());
    }
    bool valid(const BorgNeutralChain& chain,const std::vector<BorgBattleMove>& moves)const{
        if(!bank.ready()||bank.model_hash()!=chain.motion.model_hash||samples.empty()||
           samples.size()>kBorgMotionSamples||!end_frame||end_frame>8192)return false;
        const auto m=std::find_if(moves.begin(),moves.end(),[&](const auto& x){return x.id==move;});
        if(m==moves.end()||!m->both_blend||m->pose_start||!m->action_sound.empty()||m->hold_cycles||
           m->held_fire||m->release_gate||m->charge||m->held_pose_frame(m->duration-1,m->both_blend)>end_frame)return false;
        unsigned used=0;
        if(landing){
            const auto i=index(*landing);
            if(*landing>=384||i>=samples.size()||!borg_package_asset_path_valid(samples[i].path))return false;
            used=1u<<i;
        }
        const auto check=[&](u8 id){
            const auto* script=bank.find(id);
            if(!script||script->rows.size()>2)return false;
            for(const auto& row:script->rows){
                const auto i=index(load_be16(row.data()+4));
                if(!load_be16(row.data())||row[2]!=1||row[3]>1||i>=samples.size()||
                   !borg_package_asset_path_valid(samples[i].path))return false;
                used|=1u<<i;
            }
            return true;
        };
        for(const auto& d:chain.motion.descriptors)if(!check(d.bytes[8])||!check(d.bytes[16]))return false;
        return check(scripts[0])&&check(scripts[1])&&used==(1u<<samples.size())-1;
    }
};
struct BorgGameplayProfile {
    std::string variant,rig_prefix,pose_profile;
    u16 damage_model=0; // optional damage-row id; does not change the motion model
    bool damage_model_declared=false;
    // Declared pair-relation fields (recovered 8002FD7C). Defaults are neutral.
    u8 damage_kind=0;
    bool damage_kind_declared=false;
    u16 damage_attack_key=0;
    bool damage_attack_key_declared=false;
    u16 damage_target_mask=0;
    bool damage_target_mask_declared=false;
    std::vector<u16> damage_immunity; // at most 48 keys
    std::vector<BorgAreaReceiver> area_receivers;
    // Ordinary physical body, in descriptor order. The damage and target
    // roles have separate bindings even when they share a joint.
    std::optional<f32> push_weight;
    std::vector<BorgAreaReceiver> push_volumes;
    std::optional<BorgStageBody> stage_body;
    std::vector<BorgAreaReceiver> wall_spheres;
    std::optional<BorgSizeProfile> size_receiver;
    std::optional<BorgAreaReactionHeading> area_reaction_heading;
    std::optional<BorgAreaReactionLanding> area_reaction_landing;
    std::optional<BorgAreaReactionRecovery> area_reaction_recovery;
    std::string impact_record_bank,area_visual_split_bank;
    std::string trail_atlas,trail_pictures;
    unsigned trail_picture_count()const{
        unsigned count=0;
        for(const auto& move:moves)for(const auto& arc:move.slash_arcs)
            count=std::max(count,unsigned(arc.picture));
        return count;
    }
    BorgBattleMovement movement=BorgBattleMovement::Grounded;
    std::optional<BorgBattleCameraFollow> camera_follow;
    std::optional<BorgCameraBody> camera_body;
    std::optional<std::array<f32,2>> target_ranges; // opponent ring variant, melee overlay (presentation only)
    std::optional<BorgTargetAnchor> target_anchor;
    std::shared_ptr<const BorgNeutralChain> neutral_chain;
    std::shared_ptr<const BorgNeutralContacts> neutral_contacts;
    std::string neutral_response;
    std::optional<BorgNeutralImpact> neutral_impact;
    std::optional<BorgContactSound> neutral_sound;
    std::optional<BorgNeutralMotionSounds> neutral_motion_sounds;
    std::optional<f32> cpu_scan_radius;
    std::optional<BorgBattleCpuPursuit> cpu_pursuit;
    std::optional<BorgBattleGroundDrive> ground_drive;
    std::optional<BorgBattleGroundWalk> ground_walk;
    u8 walk_stick_radius=0; // zero keeps continuous native steering
    std::optional<BorgBattleWalkCycle> walk_cycle;
    std::optional<BorgBattleWalkStop> walk_stop;
    std::optional<BorgBattleWalkBrake> walk_brake;
    std::array<std::optional<BorgBattleGroundDash>,4> ground_dash; // forward, back, left, right
    std::optional<BorgStepDash> step_dash{};
    std::optional<BorgGroundPulse> ground_pulse;
    std::optional<BorgBattleGroundJump> ground_jump;
    std::optional<std::array<BorgBattleClip,2>> ground_jump_clips;
    std::optional<BorgBattleAirDashDrive> air_dash_drive;
    std::optional<BorgStrikeRing> air_dash_ring;
    std::optional<BorgAirMeter> air_meter;
    std::optional<BorgMeteredLiftSpec> metered_lift;
    std::optional<BorgMeteredLiftClips> metered_lift_clips;
    std::optional<BorgMeteredRelaunchClips> metered_relaunch_clips;
    std::optional<f32> air_dash_turn;
    bool air_dash_push=false;
    std::optional<BorgBattleAirDashWindup> air_dash_windup;
    std::optional<BorgBattleAirDashRecovery> air_dash_recovery;
    std::optional<BorgAirDashRecoveryFollowup> air_dash_recovery_followup;
    std::optional<BorgAirDashBlend> air_dash_blend;
    std::optional<f32> air_dash_floor_offset;
    bool record_zero_body=false;
    bool body_immutable_highlight=false;
    bool body_diffuse_overwrite_pair=false;
    std::vector<CharacterPreviewMount> body_mounts;
    std::vector<BorgZeroReflection> zero_reflections;
    u16 animated_translation_percent=100;
    std::optional<BorgIdleJointTranslationScale> idle_joint_translation_scale;
    std::optional<BorgTrailingChainSpec> trailing_chain;
    std::optional<BorgGroundPose> ground_pose;
    std::optional<f32> ground_drop_limit;
    std::optional<f32> scaled_ground_drop_limit; // coefficient refreshed from the entering size lease
    std::vector<BorgGroundPoseLeg> ground_legs;
    std::optional<f32> ground_pose_reaction_damping;
    bool ground_pose_recovery_clip_exclusive=false;
    std::optional<BattlePoseLookSpec> pose_look;
    std::optional<u8> pose_look_anchor;
    bool pose_look_recovery_tail_reset=false;
    bool idle_authored_loop=false;
    bool idle_wrap_end_exclusive=false;
    bool walk_authored_loop=false;
    bool static_cruise_body=false;
    bool static_grounded_body=false;
    bool dash_disabled=false;
    u16 health=0;f32 walk=0,jump=0,dash=0;
    std::optional<u16> ko_force_cost; // dormant unless a Battle Test supplies KO Force pools
    u16 beam_recovery=0;
    u8 air_jump_points=0;
    u8 air_action_budget=0; // combined jump + air-dash budget; zero keeps the jump-only rule
    bool air_dash_seeds_point=false;
    bool air_points_reset_next_grounded=false;
    f32 pose_ground_offset=0; // authored presentation shift for a floating rig; zero leaves the pose
    // Recovered contact scale: credit factor, battle scalar, receiver rank,
    // relative. All default to 1, so a package that does not declare them is
    // unchanged. `damage_chain` is the successive-hit row (retail tier); it is
    // only applied when `damage_chain_count` is non-zero.
    std::array<f32,4> damage_factors{1,1,1,1};
    std::array<f32,4> damage_chain{1,1,1,1};
    u8 damage_chain_count=0;
    bool damage_factors_declared=false;
    struct DamageRow { u16 model=0; std::array<f32,4> factors{1,1,1,1}; };
    struct DamageSideRow { u8 team=0; std::array<f32,4> factors{1,1,1,1}; };
    std::vector<DamageRow> damage_rows; // per receiver model
    std::vector<DamageSideRow> damage_side_rows; // per attacker side
    BorgDamageRoleRows damage_credit;  // difficulty, rank on the attacking team
    BorgDamageRoleRows damage_receive; // class, rank on the receiving team
    BorgDamageIndexedRole damage_credit_indexed,damage_receive_indexed;
    BorgDamageLadderRows damage_credit_hp,damage_credit_force;
    BorgDamageLadderRows damage_receive_hp,damage_receive_force;
    std::optional<f32> area_damage_receive_relative;
    std::optional<BorgDamageTierTable> damage_tier_receive{};
    u16 damage_tier_reset_capacity=0;
    std::optional<u8> contact_sound_band{};
    bool contact_impact_receive=false;
    bool contact_pose_hold_receive=false;
    std::string damage_matchup_group;
    struct DamageMatchupRow {std::string attacking_group;f32 factor=1;};
    std::vector<DamageMatchupRow> damage_matchup_from;
    f32 flight_lift=0;u16 flight_ticks=0;
    std::optional<BorgFlyToggle> fly_toggle;
    std::optional<BorgCruiseBoost> cruise{};
    std::optional<BorgBattleClip> cruise_entry;
    // idle, walk, airborne, dash; stationary only uses idle. Source movement
    // supplies all lower-body poses itself.
    std::array<BorgBattleClip,4> locomotion{};
    std::array<std::optional<BorgBattleClip>,3> directional_dash{}; // back, left, right
    std::optional<BorgBattleClip> air_dash_clip;
    std::optional<BorgBattleClip> takeoff_clip,landing_clip;
    u16 landing_end=0; // opt-in, non-sliding landing sequence
    u16 air_dash_start=0;
    bool air_dash_disabled=false;
    std::vector<BorgBattleStockDefinition> stocks;
    std::vector<BorgBattleProjectileDefinition> projectiles;
    std::vector<BorgBattleMove> moves;
    std::optional<BorgBattlePlacementCommand> placement_command;
    std::vector<BorgBattlePartSlot> part_slots;
    std::vector<u16> static_part_hierarchies;
    std::vector<BorgBattlePartMaterial> part_materials;
    std::vector<BorgBattleEmitter> emitters;
    std::vector<BorgBattleAnchorSet> anchor_sets;
    std::vector<BorgMovementFx> movement_fx;
    std::optional<BorgWalkPulse> walk_pulse;
    std::array<std::string,4> movement_sound{};
    std::array<std::string,kBorgGroundEntries.size()> ground_entry_sound{};
    std::string air_dash_sound;
    bool static_body()const{return static_cruise_body||static_grounded_body;}
    bool opening_pose_supported()const{
        return variant=="normal"&&movement==BorgBattleMovement::Grounded&&!static_body()&&!cruise;
    }
};
inline bool borg_package_retains_area_pose(const BorgGameplayProfile& p){
    return std::any_of(p.projectiles.begin(),p.projectiles.end(),[](const auto& shot){
        return shot.placement_terminal_area&&shot.placement_terminal_area->reaction_flight&&
               shot.placement_terminal_area->reaction_flight->retained_pose_ticks;
    });
}
inline bool borg_package_orders_area_amount(const BorgGameplayProfile& p){
    return std::any_of(p.projectiles.begin(),p.projectiles.end(),[](const auto& shot){
        return shot.placement_terminal_area&&shot.placement_terminal_area->ordered_amount;
    });
}
inline bool borg_package_casts_size(const BorgGameplayProfile& p){
    return std::any_of(p.projectiles.begin(),p.projectiles.end(),[](const auto& shot){return shot.size_contact_steps!=0;});
}
inline bool borg_battle_has_indirect_contact(const BorgBattleMove& move){
    return move.held_fire||move.detonation||!move.emitters.empty()||move.field||
           move.power_field||move.slow_field||!move.anchors.empty();
}
inline bool borg_battle_direct_melee(const BorgBattleMove& move){
    return move.melee&&move.releases.empty()&&!borg_battle_has_indirect_contact(move);
}
inline bool borg_battle_pose_followup_valid(const BorgGameplayProfile& profile,const BorgBattleMove& move){
    if(!move.pose_followup)return true;
    const auto& follow=*move.pose_followup;
    return profile.movement==BorgBattleMovement::Grounded&&move.context==BorgBattleContext::Grounded&&
           !move.static_pose&&borg_battle_direct_melee(move)&&
           follow.frame&&follow.frame<=move.melee->first&&follow.frame<move.duration&&
           follow.start<=600&&follow.clip.group<16&&follow.clip.choice<128;
}
inline bool borg_battle_direct_releases(const BorgGameplayProfile& profile,const BorgBattleMove& move){
    if(move.melee||move.releases.empty()||move.releases.size()>kBorgBattleReleases||
       borg_battle_has_indirect_contact(move))return false;
    const auto direct=[&](unsigned index){
        if(index>=profile.projectiles.size())return false;
        const auto& p=profile.projectiles[index];
        return p.damage&&!p.ignore_actors&&!p.blast&&!p.sustained&&!p.beam_sweep&&
               p.blast_children==255&&!p.flight_children&&!p.impact_children&&
                !p.impact_hazard&&!p.impact_area&&!p.rewind_hit&&p.plant_on_stage==255;
    };
    for(const auto& release:move.releases){
        if(!direct(release.projectile)||release.count>release.followups.size())return false;
        for(unsigned i=0;i<release.count;++i)if(!direct(release.followups[i]))return false;
    }
    return true;
}
inline bool borg_battle_reaction_scope_valid(const BorgGameplayProfile& profile,const BorgBattleMove& move){
    if(move.reaction_mode<kBorgReactionBodyRoot)return !move.reaction_linked_owner;
    if(move.reaction_mode!=kBorgReactionBodyRoot)return false;
    return move.reaction_linked_owner?borg_battle_direct_releases(profile,move):borg_battle_direct_melee(move);
}
inline bool borg_battle_contact_damage_valid(const BorgGameplayProfile& profile,const BorgBattleMove& move){
    return move.contact_power<=10000&&
        (!(move.contact_power||move.contact_minimum_hp)||
         borg_battle_direct_melee(move)||borg_battle_direct_releases(profile,move));
}
inline bool borg_battle_contact_sound_valid(const BorgGameplayProfile& profile,const BorgBattleMove& move){
    bool bound=false;
    for(const auto& sound:move.contact_sounds)if(sound){
        bound=true;
        if(sound->lane>=kBorgContactSoundLanes||
           !std::all_of(sound->paths.begin(),sound->paths.end(),borg_package_asset_path_valid))return false;
    }
    if(!bound||borg_battle_direct_melee(move))return true;
    if(!borg_battle_direct_releases(profile,move))return false;
    const auto conflict=[&](unsigned i){
        const auto& sound=profile.projectiles[i].impact_sound;
        return sound&&sound->lane==BorgImpactLane::Actor;
    };
    for(const auto& release:move.releases){
        if(conflict(release.projectile))return false;
        for(unsigned i=0;i<release.count;++i)if(conflict(release.followups[i]))return false;
    }
    return true;
}
inline bool borg_battle_contact_impact_valid(const BorgGameplayProfile& profile,const BorgBattleMove& move){
    const auto& rows=move.contact_impacts;
    if(rows[0].empty()&&rows[1].empty())return true;
    for(const auto& layers:rows){
        if(layers.empty()||layers.size()>kBorgContactImpactLayers)return false;
        for(std::size_t i=0;i<layers.size();++i){
            const auto& part=layers[i];
            if(!part.record||part.record>=256||!part.scale_percent||part.scale_percent>400||!part.ticks||part.ticks>120)
                return false;
            for(std::size_t j=0;j<i;++j)if(part.record==layers[j].record)return false;
        }
    }
    if(borg_battle_direct_melee(move))return true;
    if(!borg_battle_direct_releases(profile,move))return false;
    const auto conflict=[&](unsigned i){
        const auto& impact=profile.projectiles[i].impact_record;
        return impact&&impact->lane==BorgImpactLane::Actor;
    };
    for(const auto& release:move.releases){
        if(conflict(release.projectile))return false;
        for(unsigned i=0;i<release.count;++i)if(conflict(release.followups[i]))return false;
    }
    return true;
}
inline bool borg_battle_contact_pose_hold_valid(const BorgGameplayProfile& profile,const BorgBattleMove& move){
    if(!move.contact_pose_hold)return true;
    const auto& hold=*move.contact_pose_hold;
    return hold.ticks&&hold.ticks<=kBorgContactPoseHoldMax&&profile.movement!=BorgBattleMovement::NormalGRed&&
        (borg_battle_direct_melee(move)||(!hold.both_bodies&&borg_battle_direct_releases(profile,move)));
}
inline const std::array<f32,4>* borg_damage_factors(const BorgGameplayProfile& profile,u16 model,u8 team){
    for(const auto& row:profile.damage_rows)if(row.model==model)return &row.factors;
    for(const auto& row:profile.damage_side_rows)if(row.team==team)return &row.factors;
    return profile.damage_factors_declared?&profile.damage_factors:nullptr;
}

inline bool borg_damage_roles_valid(const BorgGameplayProfile& p){
    if(p.moves.size()>kBorgBattleMoves)return false;
    const auto valid=[](const auto& role){
        if(!role.declared)return true;
        if(role.declared!=3)return false;
        for(const auto& row:role.sides)for(f32 value:row)
            if(!std::isfinite(value)||value<.01f||value>4.f)return false;
        return true;
    };
    const bool outgoing=p.damage_credit_hp.declared||p.damage_credit_force.declared;
    const bool area_amount=borg_package_orders_area_amount(p);
    const auto indexed_valid=[&](const BorgDamageIndexedRole& indexed,const BorgDamageRoleRows& role){
        if(!indexed.setting.declared&&!indexed.rank.declared)return true;
        return role.declared==3&&indexed.complete()&&valid(indexed.setting)&&valid(indexed.rank);
    };
    if(!indexed_valid(p.damage_credit_indexed,p.damage_credit)||
       !indexed_valid(p.damage_receive_indexed,p.damage_receive))return false;
    if(!valid(p.damage_credit)||!valid(p.damage_receive)||!valid(p.damage_credit_hp)||
       !valid(p.damage_credit_force)||!valid(p.damage_receive_hp)||
       !valid(p.damage_receive_force)||((p.damage_receive_hp.declared||p.damage_receive_force.declared)&&
                                       !p.damage_receive.declared)||(outgoing&&!p.damage_credit.declared)||
       outgoing!=(area_amount||std::any_of(p.moves.begin(),p.moves.end(),[](const auto& move){return move.damage_credit_ladders;})))
        return false;
    if(area_amount&&(!p.damage_credit_indexed.complete()||!p.damage_credit_hp.declared||!p.damage_credit_force.declared))
        return false;
    if(const auto r=p.area_damage_receive_relative;r&&(!p.damage_receive_indexed.complete()||
       !std::isfinite(*r)||*r<0||*r>16||p.variant!="normal"||p.damage_kind||p.movement==BorgBattleMovement::NormalGRed))return false;
    for(const auto& move:p.moves)if(move.damage_credit_ladders&&
        !borg_battle_direct_melee(move)&&!borg_battle_direct_releases(p,move))return false;
    if(const auto& tier=p.damage_tier_receive;tier){
        if(!p.damage_receive.declared||!tier->idle_ticks||tier->idle_ticks>600)return false;
        for(f32 factor:tier->factors)
            if(!std::isfinite(factor)||factor<.01f||factor>4.f)return false;
    }
    if(p.damage_tier_reset_capacity&&(!p.damage_tier_receive||p.damage_tier_reset_capacity>32767))return false;
    for(const auto& move:p.moves){
        if(move.contact_tier&&(!p.damage_credit.declared||p.damage_chain_count||
           (!borg_battle_direct_melee(move)&&!borg_battle_direct_releases(p,move))))return false;
        if(move.contact_tier_reset_wear&&!move.contact_tier)return false;
    }
    return !p.damage_credit.declared||
           (!p.damage_factors_declared&&p.damage_rows.empty()&&p.damage_side_rows.empty());
}

inline std::optional<unsigned> borg_damage_hp_cell(unsigned health,unsigned maximum,u16 raw_base=0){
    if(!maximum||health>maximum)return {};
    const unsigned probe=health>raw_base?health-raw_base:0;
    if(probe>200)return {};
    return std::min(31u,32u-probe*32u/std::min(maximum,200u));
}
inline std::optional<unsigned> borg_damage_force_cell(unsigned force,unsigned cap){
    if(!cap||force>cap)return {};
    return std::min(31u,32u-unsigned(u64(force)*32u/cap));
}
inline f32 borg_damage_ladder_factor(const BorgDamageLadderRows& ladder,u8 team,std::optional<unsigned> cell){
    const auto* row=ladder.find(team);
    return row&&cell&&*cell<row->size()?(*row)[*cell]:1.f;
}

inline f32 borg_damage_matchup(const BorgGameplayProfile& attacker,const BorgGameplayProfile& receiver){
    if(attacker.damage_matchup_group.empty())return 1.f;
    for(const auto& row:receiver.damage_matchup_from)
        if(row.attacking_group==attacker.damage_matchup_group)return row.factor;
    return 1.f;
}

inline u16 borg_damage_amount(const BorgGameplayProfile& profile,u16 base,unsigned chain,
                              u16 model=0,u8 team=0,f32 scalar=1.f,
                              const std::array<f32,2>* receive=nullptr,f32 matchup=1.f,
                              BorgDamageLadderRates response={},BorgDamageLadderRates outgoing={},f32 tier=1.f,
                              const std::array<f32,2>* indexed_credit=nullptr,bool minimum_hp=false){
    f32 value=f32(base);
    if(const auto* credit=profile.damage_credit.find(team);credit&&receive){
        if(indexed_credit)credit=indexed_credit;
        value*=(*credit)[0];
        value*=outgoing.hp;
        value*=outgoing.force;
        value*=(*credit)[1];
        value*=matchup;
        value*=(*receive)[0];
        value*=response.hp;
        value*=response.force;
        value*=(*receive)[1];
        value*=tier;
    }else if(const auto* factors=borg_damage_factors(profile,model,team))
        for(f32 factor:*factors)value*=factor;
    value*=scalar;
    if(profile.damage_chain_count)
        value*=profile.damage_chain[std::min<unsigned>(chain,profile.damage_chain_count-1)];
    if(!(value>0))return 0;
    if(minimum_hp&&value<1.f)return 1;
    return u16(value>65535.f?65535.f:value);
}

inline const BorgBattlePartSwap* borg_part_active_swap(u8 index,const BorgBattleMove* active,u16 frame){
    if(active)for(const auto& swap:active->part_swaps)
        if(swap.slot==index&&frame>=swap.first&&frame<=swap.last)return &swap;
    return nullptr;
}
inline u16 borg_part_record(const BorgBattlePartSlot& slot,const BorgBattlePartSwap* swap,u8 stocked){
    if(swap&&swap->stock&&(*swap->stock>=kBorgBattleStocks||!(stocked&(1u<<*swap->stock))))return 0;
    return swap?swap->record:slot.record;
}
inline u16 borg_part_record(const BorgBattlePartSlot& slot,u8 index,const BorgBattleMove* active,u16 frame,u8 stocked=0){
    return borg_part_record(slot,borg_part_active_swap(index,active,frame),stocked);
}
inline const BorgBattlePartPose* borg_part_pose(const BorgBattlePartSlot& slot,const BorgBattlePartSwap* swap){
    return swap&&swap->pose?&*swap->pose:slot.pose?&*slot.pose:nullptr;
}
inline u8 borg_part_bone(const BorgBattlePartSlot& slot,const BorgBattlePartSwap* swap){
    return swap&&swap->bone?*swap->bone:slot.bone;
}
inline u16 borg_part_material_phase(const BorgBattlePartMaterial& clip,u32 age){
    const u32 span=u32(clip.last)-clip.first;
    return u16(clip.playback==BorgPartMaterialPlayback::Loop?age%(span+1):std::min(age,span));
}
inline bool borg_battle_emission_valid(const BorgGameplayProfile& p,u8 stock,u8 cost,u8 projectile){
    if(projectile>=p.projectiles.size()||(cost?(stock>=p.stocks.size()||cost>p.stocks[stock].capacity||
       (p.stocks[stock].add_on_debit&&cost!=1)):stock!=255))return false;
    const auto& shot=p.projectiles[projectile];
    const bool returns=shot.stock_return!=BorgProjectileReturn::None||shot.placement_hp;
    const bool return_only=cost&&!p.stocks[stock].refill_ticks;
    // Each successfully created carrier may return exactly one paid unit.
    return returns==return_only&&(!returns||cost==shot.count)&&
        (!shot.rewind_hit||shot.rewind_hit->fallback==255||!return_only);
}
inline bool borg_battle_release_valid(const BorgGameplayProfile& p,const BorgBattleRelease& r){
    if(!r.return_pair)return borg_battle_emission_valid(p,r.stock,r.cost,r.projectile);
    return r.count==1&&r.cost==1&&r.stock<p.stocks.size()&&p.stocks[r.stock].capacity==1&&!p.stocks[r.stock].refill_ticks&&
           borg_battle_emission_valid(p,255,0,r.projectile)&&borg_battle_emission_valid(p,255,0,r.followups[0])&&
           p.projectiles[r.projectile].count==1&&p.projectiles[r.followups[0]].count==1;
}
inline bool borg_placement_command_valid(const BorgGameplayProfile& p){
    if(!p.placement_command)return true;
    const auto [stock,projectile]=*p.placement_command;
    if(p.variant!="normal"||p.movement!=BorgBattleMovement::Grounded||p.cruise||
       stock>=p.stocks.size()||p.stocks[stock].refill_ticks||
       projectile>=p.projectiles.size()||!p.projectiles[projectile].placement_hp)return false;
    unsigned matched=0;
    for(const auto& m:p.moves){
        if(m.button==BorgBattleButton::X)return false; // no implicit fallback or mixed command/marker
        for(const auto& r:m.releases)if(r.projectile==projectile){
            if(m.button!=BorgBattleButton::B||m.activation!=BorgBattleActivation::Press||
               m.context!=BorgBattleContext::Grounded||m.releases.size()!=1||r.cost!=1||r.stock!=stock||++matched!=1)
                return false;
        }
    }
    return matched==1;
}
namespace borg_gameplay_detail {
inline bool id(std::string_view text){
    return text!="none"&&text!="unresolved"&&text!="inherit"&&borg_catalog_variant_id_valid(text);
}
inline bool number(std::string_view s,unsigned min,unsigned max,u16* out){
    if(s.empty()||s.size()>5)return false;
    unsigned n=0;const auto r=std::from_chars(s.data(),s.data()+s.size(),n);
    if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size()||n<min||n>max)return false;
    *out=u16(n);return true;
}
inline bool signed_byte(std::string_view s,s8* out){
    if(s.empty()||s.size()>4)return false;
    int n=0;const auto r=std::from_chars(s.data(),s.data()+s.size(),n);
    if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size()||n<-128||n>127)return false;
    *out=s8(n);return true;
}
inline bool signed_half(std::string_view s,s16* out){
    if(s.empty()||s.size()>6)return false;
    int n=0;const auto r=std::from_chars(s.data(),s.data()+s.size(),n);
    if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size()||n<-32768||n>32767)return false;
    *out=s16(n);return true;
}
inline bool scalar(std::string_view s,f32 min,f32 max,f32* out){
    if(s.empty()||s.size()>16)return false;
    f32 n=0;const auto r=std::from_chars(s.data(),s.data()+s.size(),n);
    if(r.ec!=std::errc{}||r.ptr!=s.data()+s.size()||!std::isfinite(n)||n<min||n>max)return false;
    *out=n;return true;
}
inline bool clip(std::string_view s,BorgBattleClip* out){
    const auto colon=s.find(':');u16 g=0,c=0;
    if(colon==s.npos||!number(s.substr(0,colon),0,15,&g)||!number(s.substr(colon+1),0,127,&c))return false;
    *out={u8(g),u8(c)};return true;
}
template<class Rows> unsigned index(const Rows& rows,std::string_view id){
    const auto it=std::find_if(rows.begin(),rows.end(),[&](const auto& row){return row.id==id;});
    return unsigned(it-rows.begin());
}
}
inline bool borg_gameplay_profile_valid(const BorgGameplayProfile& p){
    const auto clip=[](BorgBattleClip c){return c.group<16&&c.choice<128;};
    if(p.cpu_scan_radius&&(p.movement==BorgBattleMovement::NormalGRed||
       !(*p.cpu_scan_radius>=1&&*p.cpu_scan_radius<=20000)))return false;
    if(p.cpu_pursuit&&(!p.cpu_scan_radius||!p.cpu_pursuit->valid()||p.cpu_pursuit->arrival>*p.cpu_scan_radius||
       p.movement!=BorgBattleMovement::Grounded||p.cruise||p.fly_toggle||p.flight_ticks))return false;
    if(p.camera_follow&&!p.camera_follow->valid())return false;
    if(p.camera_body&&(!p.camera_body->valid()||p.damage_kind||!p.target_anchor))return false;
    if(p.target_ranges)for(f32 range:*p.target_ranges)if(!(range>=0&&range<=40000))return false;
    if(p.target_anchor&&(!p.target_anchor->valid()||p.variant!="normal"||p.static_body()||
       p.movement!=BorgBattleMovement::Grounded||p.cruise||!p.record_zero_body||
       (p.target_anchor->sphere_radius&&(p.size_receiver||p.damage_kind))))return false;
    if(const auto& c=p.neutral_chain;c){
        if(!c->valid()||!p.target_anchor||!p.target_ranges||(*p.target_ranges)[1]!=c->ranges[0]||
           !p.ground_pulse||p.ground_pulse->height!=c->movement.dimensions[2]||p.area_visual_split_bank.empty()||
           p.ground_pose||p.pose_look||p.damage_kind||p.fly_toggle||p.flight_ticks||
           p.animated_translation_percent!=100||p.moves.size()!=2)return false;
        unsigned buttons=0;
        for(const auto& m:p.moves){
            if(m.context!=BorgBattleContext::Grounded||m.activation!=BorgBattleActivation::Press||m.melee||m.hold_cycles||m.held_fire||
               m.turning_volley||m.placement_cooldown||m.entry_range)return false;
            if(m.button==BorgBattleButton::B&&m.throw_aim&&m.throw_aim->retain)buttons|=1;
            if(m.button==BorgBattleButton::X&&!m.throw_aim)buttons|=2;
        }
        if(buttons!=3)return false;
    }
    if(p.neutral_motion_sounds&&(!p.neutral_chain||(p.neutral_motion_sounds->landing&&p.neutral_response.empty())||
       !p.neutral_motion_sounds->valid(*p.neutral_chain,p.moves)))return false;
    if(p.neutral_contacts&&(!p.neutral_chain||!p.neutral_contacts->valid(*p.neutral_chain)))return false;
    if(!p.neutral_response.empty()&&(!p.neutral_contacts||!p.ko_force_cost||
       !borg_package_asset_path_valid(p.neutral_response)))return false;
    if(p.neutral_impact||p.neutral_sound){
        if(p.neutral_response.empty()||(p.neutral_impact&&!p.neutral_impact->valid()))return false;
        // The qualified response handler passes size one to 2FC18.
        if(p.neutral_sound&&(p.neutral_sound->lane!=0||p.contact_sound_band!=0||
           !std::all_of(p.neutral_sound->paths.begin(),p.neutral_sound->paths.end(),borg_package_asset_path_valid)))return false;
        for(unsigned i=0;i<2;++i){
            CharacterCollisionDescriptor d;
            if(!p.neutral_contacts->attack(p.neutral_chain->sequence.steps[i].contact_group,&d))return false;
            const auto& hand=p.neutral_contacts->rows[d.parameter4];
            if(!p.neutral_contacts->attack(p.neutral_chain->slashes[i].contact_group,&d))return false;
            const auto& slash=p.neutral_contacts->rows[d.parameter4];
            if(p.neutral_impact&&((hand.visual9!=2&&hand.visual9!=4)||slash.visual9!=1))return false;
            if(p.neutral_sound&&(hand.sound_a!=0x80||slash.sound_a!=0x80||
                                 hand.visual9==255||slash.visual9==255))return false;
        }
    }
    if(p.ground_drive&&(!p.ground_drive->valid()||p.movement!=BorgBattleMovement::Grounded||
                        p.cruise||p.fly_toggle||p.dash_disabled))return false;
    if(const auto& w=p.ground_walk;w&&(!w->valid()||p.movement!=BorgBattleMovement::Grounded||p.static_body()||
       p.cruise||p.flight_ticks||(p.ground_drive&&
       (p.ground_drive->entry!=w->entry[0]||p.ground_drive->walk!=w->travel))))return false;
    if(p.walk_stick_radius&&(!p.ground_walk||p.walk_stick_radius>127))return false;
    if(p.walk_cycle&&(!p.ground_walk||!p.walk_cycle->valid()||
       (p.walk_cycle->reselect_after&&p.ground_walk->back>p.walk_cycle->reselect_after)))return false;
    if(bool(p.walk_brake)!=bool(p.ground_walk&&p.ground_walk->damp_on_stop))return false;
    if(p.walk_brake&&(!p.walk_cycle||!p.walk_stop||!p.idle_wrap_end_exclusive||
       !p.walk_brake->valid(*p.walk_cycle,*p.walk_stop)))return false;
    if(p.walk_stop&&(!p.walk_cycle||(!p.ground_walk->clear_on_stop&&!p.walk_brake)||!p.walk_stop->valid()))return false;
    for(unsigned i=0;i<p.ground_dash.size();++i)
        if(const auto& dash=p.ground_dash[i];dash&&(!p.ground_drive||!dash->valid()||p.static_body()||
                                                   (i&&!p.directional_dash[i-1])))return false;
    if(const auto& step=p.step_dash;step){
        if(p.variant!="normal"||p.air_meter||p.flight_ticks||p.neutral_chain||p.area_reaction_landing||
           !(step->near_distance>0&&step->near_distance<step->far_distance&&step->far_distance<=40000)||
           !(step->angle>=5&&step->angle<=90&&step->far_angle>=0&&step->far_angle<=90)||
           !(step->turn_share>0&&step->turn_share<=1))return false;
        for(const auto& timing:p.ground_dash)
            if(!timing||step->rest<=timing->cue||step->rest>timing->end_frame())return false;
    }
    if(p.ground_pulse){
        const auto timings=std::count_if(p.ground_dash.begin(),p.ground_dash.end(),[](const auto& dash){return dash.has_value();});
        if(!p.ground_pulse->valid()||p.movement!=BorgBattleMovement::Grounded||
           p.dash_disabled||p.cruise||p.fly_toggle||p.flight_ticks||
           (timings?timings!=4:(!p.ground_walk||p.variant!="normal"||p.ground_drive)))return false;
    }
    if(p.ground_jump&&(!p.ground_jump->valid()||p.movement!=BorgBattleMovement::Grounded||
                        p.cruise||p.fly_toggle||p.flight_ticks))return false;
    if(p.air_dash_drive&&(!p.air_dash_drive->valid()||p.movement!=BorgBattleMovement::Grounded||p.static_body()||
                          !p.air_dash_clip||p.air_dash_disabled||p.dash_disabled||p.cruise||p.fly_toggle||p.flight_ticks))return false;
    if(p.air_dash_windup&&(!p.air_dash_drive||!p.air_dash_windup->valid()))return false;
    if(p.air_dash_ring&&(p.variant!="normal"||!p.air_dash_drive||!p.air_dash_ring->valid()))return false;
    if(bool(p.air_meter)!=bool(p.metered_lift)||bool(p.air_meter)!=bool(p.metered_lift_clips))return false;
    if(const auto& r=p.metered_relaunch_clips;r&&(!p.air_meter||!clip(r->opening)||!r->end||r->end>120||
       !r->opening_blend||r->opening_blend>60||!r->rise_blend||r->rise_blend>60||
       r->fall_blend>60||r->tail_blend>60))return false;
    if(p.air_meter){
        const auto& c=*p.metered_lift_clips;
        if(!p.air_meter->valid()||!p.metered_lift->valid()||p.variant!="normal"||p.air_action_budget||
           p.air_jump_points||p.ground_jump||p.takeoff_clip||!p.air_dash_turn||!p.air_dash_windup||
           !p.air_dash_recovery||!p.air_dash_blend||p.air_dash_floor_offset||p.air_dash_recovery_followup||
           !clip(c.takeoff)||!clip(c.rise)||!clip(c.fall)||!c.takeoff_end||c.takeoff_end>120||
           !c.fall_end||c.fall_end>120||c.fall_blend>60||c.tail_blend>60)return false;
    }
    if(p.air_dash_turn&&(!p.air_dash_windup||!(*p.air_dash_turn>=0&&*p.air_dash_turn<=1)))return false;
    if(p.air_dash_push&&(!p.air_dash_turn||!p.step_dash))return false;
    if(p.air_dash_drive&&p.air_dash_drive->hold_frame&&*p.air_dash_drive->hold_frame<p.air_dash_start)return false;
    if(p.ground_jump_clips&&(!p.ground_jump||p.takeoff_clip||p.static_body()||
       !clip((*p.ground_jump_clips)[0])||!clip((*p.ground_jump_clips)[1])))return false;
    if(p.air_dash_recovery&&(!p.air_dash_drive||!p.air_dash_recovery->valid()))return false;
    if(const auto& follow=p.air_dash_recovery_followup;follow&&
       (!p.air_dash_recovery||!p.air_dash_blend||!p.air_dash_blend->fall||
        !follow->end_frame||follow->end_frame>120||!follow->blend||follow->blend>60))return false;
    if(p.air_dash_windup&&p.air_dash_windup->elapsed_wait&&
       (!p.air_dash_blend||*p.air_dash_windup->elapsed_wait<p.air_dash_blend->windup))return false;
    if(const auto& b=p.air_dash_blend;b){
        if(p.variant!="normal"||!p.air_dash_clip||p.fly_toggle||p.flight_ticks||
           !(b->windup||b->drive||b->recovery||b->fall)||
           b->windup>60||b->drive>60||b->recovery>60||b->fall>60||
           (b->windup&&!p.air_dash_windup)||((b->recovery||b->fall)&&!p.air_dash_recovery))return false;
    }
    if(p.air_dash_floor_offset&&(!p.air_dash_recovery||!(*p.air_dash_floor_offset>=0&&*p.air_dash_floor_offset<=100)))return false;
    const auto finite=[](f32 n,f32 lo,f32 hi){return std::isfinite(n)&&n>=lo&&n<=hi;};
    if(p.push_weight.has_value()!=!p.push_volumes.empty()||p.stage_body.has_value()!=!p.wall_spheres.empty())return false;
    if((p.push_weight||p.stage_body)&&(p.variant!="normal"||p.movement!=BorgBattleMovement::Grounded||p.static_body()||
       p.damage_kind||p.cruise||p.size_receiver||p.neutral_chain||p.area_reaction_landing))return false;
    if(p.push_weight&&(!finite(*p.push_weight,0,1e7f)||p.push_volumes.size()>kBorgAreaReceivers||
       std::any_of(p.push_volumes.begin(),p.push_volumes.end(),[](const auto& shape){
           return !borg_area_receiver_valid(shape)||shape.collider_root_y||shape.broad_padding||shape.radius<=.1f;
       })))return false;
    if(p.stage_body&&(!finite(p.stage_body->sole,-500,500)||!finite(p.stage_body->limit,1,100000)||
       !finite(p.stage_body->query_height,.01f,1000)||
       p.wall_spheres.size()>kBorgWallSpheres||std::any_of(p.wall_spheres.begin(),p.wall_spheres.end(),[](const auto& s){
           return !borg_area_receiver_valid(s)||s.kind!=BorgAreaReceiverKind::Sphere||s.broad_padding||
                  s.radius>=250||(s.collider_root_y&&(*s.collider_root_y||s.first[0]||s.first[2]));
       })))return false;
    if(p.area_receivers.size()>kBorgAreaReceivers||(!p.area_receivers.empty()&&
       (p.variant!="normal"||p.movement==BorgBattleMovement::NormalGRed||
         !std::all_of(p.area_receivers.begin(),p.area_receivers.end(),borg_area_receiver_valid))))return false;
    if(std::count_if(p.area_receivers.begin(),p.area_receivers.end(),
                      [](const auto& r){return r.collider_root_y.has_value();})>1)return false;
    if((p.size_receiver||borg_package_casts_size(p))&&
       (p.variant!="normal"||p.movement!=BorgBattleMovement::Grounded||p.static_body()||p.damage_kind||p.cruise||
        p.ground_pose||p.pose_look||p.area_reaction_landing||p.trailing_chain))return false;
    if(p.size_receiver&&(!borg_size_profile_valid(*p.size_receiver)||p.area_receivers.size()!=1||
       p.area_receivers.front().kind!=BorgAreaReceiverKind::Sphere||p.area_receivers.front().collider_root_y))return false;
    if(!p.damage_matchup_group.empty()&&
       (!borg_gameplay_detail::id(p.damage_matchup_group)||(!p.damage_credit.declared&&!p.damage_receive.declared)))return false;
    if(p.damage_matchup_from.size()>kBorgDamageMatchupRows||
       (!p.damage_matchup_from.empty()&&(p.damage_matchup_group.empty()||!p.damage_receive.declared)))return false;
    for(unsigned i=0;i<p.damage_matchup_from.size();++i){
        const auto& row=p.damage_matchup_from[i];
        if(!borg_gameplay_detail::id(row.attacking_group)||!finite(row.factor,.01f,4.f))return false;
        for(unsigned j=0;j<i;++j)if(p.damage_matchup_from[j].attacking_group==row.attacking_group)return false;
    }
    if(!borg_gameplay_detail::id(p.variant)||!p.health||p.health>10000||p.beam_recovery>120||unsigned(p.movement)>2||
       (p.ko_force_cost&&(!battle_ko_force_value_valid(*p.ko_force_cost)||p.variant!="normal"||p.damage_kind||
                         p.movement==BorgBattleMovement::NormalGRed))||
       !borg_damage_roles_valid(p)||(p.contact_sound_band&&*p.contact_sound_band>=kBorgContactSoundBands)||
       (p.contact_pose_hold_receive&&p.movement==BorgBattleMovement::NormalGRed)||
       p.moves.size()>kBorgBattleMoves||p.stocks.size()>kBorgBattleStocks||p.projectiles.size()>kBorgBattleAttacks||
       p.emitters.size()>kBorgBattleEmitters||
       p.anchor_sets.size()>kBorgBattleAnchorSets||(!p.anchor_sets.empty()&&p.movement!=BorgBattleMovement::Grounded)||
       p.movement_fx.size()>kBorgBattleMovementFx||(!p.movement_fx.empty()&&p.movement==BorgBattleMovement::Stationary)||
       p.air_jump_points>8||(p.air_jump_points&&p.movement!=BorgBattleMovement::Grounded)||
       ((p.air_dash_seeds_point||p.air_points_reset_next_grounded)&&(!p.air_jump_points||p.cruise))||
       (p.air_dash_seeds_point&&(p.dash_disabled||p.air_dash_disabled))||
       p.air_action_budget>8||(p.air_action_budget&&(p.movement!=BorgBattleMovement::Grounded||
                                                    p.air_jump_points||p.flight_ticks||p.cruise))||
       (p.flight_ticks?(p.movement!=BorgBattleMovement::Grounded||p.air_jump_points||p.flight_ticks>120||
                        !finite(p.flight_lift,2,16)):p.flight_lift!=0)||
       p.moves.empty()!=(p.movement==BorgBattleMovement::Stationary))return false;
    if(p.movement==BorgBattleMovement::Grounded&&(!finite(p.walk,.4f,16)||!finite(p.jump,2,24)||!finite(p.dash,p.walk,32)))return false;
    if(p.fly_toggle&&(!p.opening_pose_supported()||!p.record_zero_body||p.damage_kind||p.flight_ticks||
       p.ground_pose||p.size_receiver||p.placement_command||
       !borg_fly_toggle_valid(*p.fly_toggle)||
       std::any_of(p.moves.begin(),p.moves.end(),[](const auto& m){return m.button==BorgBattleButton::X||m.charge.has_value();})))return false;
    if((p.record_zero_body||p.idle_authored_loop)&&p.movement==BorgBattleMovement::NormalGRed)return false;
    if(p.idle_wrap_end_exclusive&&!p.opening_pose_supported())return false;
    if(p.ground_drop_limit&&(!p.opening_pose_supported()||p.damage_kind||!finite(*p.ground_drop_limit,0,300)))return false;
    if(const auto coefficient=p.scaled_ground_drop_limit;coefficient){
        if(p.ground_drop_limit||!p.size_receiver||!finite(*coefficient,0,300))return false;
        const auto& size=*p.size_receiver; // profile/table bounds checked above
        if(size.scales[size.base]!=1.f)return false;
        for(unsigned i=size.minimum;i<=size.maximum;++i)
            if(f32(*coefficient*size.scales[i])>300.f)return false;
    }
    if((p.pose_look||p.pose_look_anchor)&&(!p.opening_pose_supported()||p.damage_kind||p.contact_pose_hold_receive||
       p.trailing_chain||(p.area_reaction_recovery&&!p.pose_look_recovery_tail_reset)))return false;
    if(p.pose_look_recovery_tail_reset&&(!p.pose_look||!p.area_reaction_recovery))return false;
    if(p.pose_look&&!battle_pose_look_valid(*p.pose_look))return false;
    if(p.pose_look_anchor&&(*p.pose_look_anchor>=p.area_receivers.size()||
       p.area_receivers[*p.pose_look_anchor].kind!=BorgAreaReceiverKind::Sphere||
       p.area_receivers[*p.pose_look_anchor].collider_root_y))return false;
    if(p.area_reaction_heading&&(!p.opening_pose_supported()||p.damage_kind||p.trailing_chain||
        p.contact_pose_hold_receive||!borg_area_reaction_heading_valid(*p.area_reaction_heading)))return false;
    if(const auto& landing=p.area_reaction_landing;landing){
        const auto bone=[](u8 index){return index>=2&&index<=31;};
        if(!p.opening_pose_supported()||p.damage_kind||p.pose_ground_offset||p.trailing_chain||p.contact_pose_hold_receive||
           !bone(landing->body_probe)||!bone(landing->feet[0])||!bone(landing->feet[1])||
           landing->feet[0]==landing->feet[1]||landing->body_probe==landing->feet[0]||landing->body_probe==landing->feet[1]||
           !finite(landing->centre_allowance,0,300)||!finite(landing->foot_clearance,0,300)||
           !finite(landing->weight,0,1))return false;
    }
    if(p.ground_pose_recovery_clip_exclusive&&(!p.ground_pose||!p.area_reaction_recovery))return false;
    if(p.ground_pose_reaction_damping&&(!p.ground_pose||!finite(*p.ground_pose_reaction_damping,0,1)))return false;
    if(p.area_reaction_recovery&&(!p.area_reaction_landing||(p.ground_pose&&!p.ground_pose_recovery_clip_exclusive)||
                                 !borg_area_reaction_recovery_valid(*p.area_reaction_recovery)))return false;
    if(p.ground_pose){
        if(!p.opening_pose_supported()||p.pose_ground_offset||p.trailing_chain||p.contact_pose_hold_receive||
           !borg_ground_pose_valid(*p.ground_pose,p.ground_legs)||
           std::any_of(p.projectiles.begin(),p.projectiles.end(),[](const auto& a){return a.socket.has_value();})||
           std::any_of(p.moves.begin(),p.moves.end(),[](const auto& m){
               return !m.part_spins.empty()||!m.part_motions.empty()||(m.field&&m.field->socket);
           }))return false;
    }else if(!p.ground_legs.empty())return false;
    if((p.body_immutable_highlight||p.body_diffuse_overwrite_pair)&&p.movement==BorgBattleMovement::NormalGRed)return false;
    if((!p.body_mounts.empty()&&!p.record_zero_body)||!character_preview_mounts_valid(p.body_mounts))return false;
    if((!p.zero_reflections.empty()&&!p.record_zero_body)||!borg_zero_reflections_valid(p.zero_reflections))return false;
    if(p.animated_translation_percent<25||p.animated_translation_percent>200||
       (p.animated_translation_percent!=100&&(!p.record_zero_body||p.static_body()||p.cruise||
                                                 p.movement!=BorgBattleMovement::Grounded)))return false;
    if(const auto& scale=p.idle_joint_translation_scale;scale&&
       (!p.opening_pose_supported()||p.animated_translation_percent!=100||!clip(scale->clip)||
        scale->clip!=p.locomotion[0]||!scale->joint||scale->joint>=32||!finite(scale->factor,.25f,2.f)))return false;
    if(p.trailing_chain&&(!p.record_zero_body||p.movement!=BorgBattleMovement::Grounded||p.cruise||
                         !borg_trailing_chain_valid(*p.trailing_chain)))return false;
    if(p.walk_authored_loop&&(p.movement!=BorgBattleMovement::Grounded||p.static_body()||p.cruise_entry))return false;
    if(p.static_body()&&((p.static_cruise_body&&p.static_grounded_body)||bool(p.cruise)!=p.static_cruise_body||
                        p.movement!=BorgBattleMovement::Grounded||p.idle_authored_loop||
                        !p.part_slots.empty()||!p.part_materials.empty()))return false;
    if(p.cruise_entry&&(!p.cruise||p.static_body()||!clip(*p.cruise_entry)||p.idle_authored_loop||
                        !p.part_slots.empty()||!p.part_materials.empty()))return false;
    if(p.dash_disabled&&(p.movement!=BorgBattleMovement::Grounded||p.cruise||p.static_body()))return false;
    const bool directional=std::any_of(p.directional_dash.begin(),p.directional_dash.end(),[](const auto& c){return c.has_value();});
    if((directional||p.air_dash_clip||p.air_dash_disabled)&&
       (p.movement!=BorgBattleMovement::Grounded||p.cruise||p.static_body()||p.dash_disabled))return false;
    if((p.air_dash_disabled&&p.air_dash_clip)||(!p.air_dash_clip&&p.air_dash_start)||p.air_dash_start>600||
       (p.air_dash_clip&&!clip(*p.air_dash_clip)))return false;
    if(!p.air_dash_sound.empty()&&(p.variant!="normal"||p.movement!=BorgBattleMovement::Grounded||
       p.static_body()||p.cruise||p.flight_ticks||p.fly_toggle||p.dash_disabled||p.air_dash_disabled||
       !borg_package_asset_path_valid(p.air_dash_sound)))return false;
    for(const auto& c:p.directional_dash)if(c&&!clip(*c))return false;
    if((p.takeoff_clip||p.landing_clip)&&(p.movement!=BorgBattleMovement::Grounded||p.cruise||p.static_body()))return false;
    for(const auto& c:{p.takeoff_clip,p.landing_clip})if(c&&!clip(*c))return false;
    if(p.landing_end&&(!p.landing_clip||p.landing_end>600||p.air_meter||p.fly_toggle||p.flight_ticks||
       p.neutral_chain||p.area_reaction_landing||p.variant!="normal"))return false;
    if(const auto& c=p.cruise;c&&(p.movement!=BorgBattleMovement::Grounded||p.air_jump_points||p.flight_ticks||p.walk_pulse||
        !borg_cruise_boost_valid(*c)))return false;
    if(const auto& q=p.walk_pulse;q&&(p.movement!=BorgBattleMovement::Grounded||q->stride<16||q->stride>800||
       q->start<4||q->end<=q->start||q->end>300||!q->height||q->height>150||!q->ticks||q->ticks>60||
       !q->damage||q->damage>10000))return false;
    if(p.movement==BorgBattleMovement::Stationary&&(!p.stocks.empty()||!p.projectiles.empty()))return false;
    const bool rings=p.air_dash_ring||std::any_of(p.moves.begin(),p.moves.end(),[](const auto& m){return bool(m.strike_ring);});
    const bool needs_impact_bank=p.ground_pulse||rings||std::any_of(p.projectiles.begin(),p.projectiles.end(),[](const auto& a){
        return a.impact_record||a.size_recipient_effect||(a.area_layers()&&!a.area_layers()->empty());
    })||
        std::any_of(p.moves.begin(),p.moves.end(),[](const auto& m){return !m.contact_impacts[0].empty()||!m.contact_impacts[1].empty();});
    if(needs_impact_bank?!borg_package_asset_path_valid(p.impact_record_bank):!p.impact_record_bank.empty())
        return false;
    if(!p.trail_atlas.empty()||!p.trail_pictures.empty()){
        if(!borg_package_asset_path_valid(p.trail_atlas)||!borg_package_asset_path_valid(p.trail_pictures)||
           p.trail_atlas==p.trail_pictures||!p.trail_picture_count()||p.trail_picture_count()>kTrailPictureLimit)return false;
    }
    if(!p.area_visual_split_bank.empty()&&
       (p.variant!="normal"||p.area_visual_split_bank==p.impact_record_bank||
        !borg_package_asset_path_valid(p.area_visual_split_bank)||
        (!p.ground_pulse&&!rings&&std::none_of(p.projectiles.begin(),p.projectiles.end(),[](const auto& a){
            return a.area_layers()&&!a.area_layers()->empty();
        }))))return false;
    for(const auto& c:p.locomotion)if(!clip(c))return false;
    for(const auto& s:p.stocks)if(!s.capacity||s.capacity>kBorgStockCapacity||s.refill_ticks>3600||(s.add_on_debit&&!s.refill_ticks))return false;
    const bool can_start_area_hits=std::any_of(p.projectiles.begin(),p.projectiles.end(),[](const auto& projectile){
        const auto& area=projectile.placement_terminal_area;
        return area&&area->owned_placement_damage&&area->trigger!=BorgPlacementAreaTrigger::AreaDestroyed;
    });
    for(const auto& a:p.projectiles){
        if(borg_has_scoped_actor_contact(a)&&!borg_scoped_actor_contact_valid(a))return false;
        if(a.size_contact_steps&&!borg_size_contact_valid(a))return false;
        if(!borg_size_carrier_valid(a)||!borg_size_recipient_effect_valid(a))return false;
        if(!a.flight_capsules.empty()){
            if(a.flight_capsules.size()>kBorgSwingVolumes||!a.guidance||!a.guidance->socket||
               (a.record_look&&(!a.record_look->velocity_basis||a.record_look->scale_percent!=100)))return false;
            for(const auto& shape:a.flight_capsules)
                if(!borg_area_receiver_valid(shape)||shape.kind!=BorgAreaReceiverKind::Capsule||
                   shape.bone||shape.broad_padding||shape.collider_root_y)return false;
        }
        if(const auto& g=a.guidance;g&&g->socket){
            const auto& s=*g->socket;
            if(g->target!=BorgGuidanceTarget::Tracking||g->ticks!=a.lifetime||g->turn||
               !finite(s.degrees,.01f,180)||!finite(s.clearance,0,10000)||!finite(s.lock_range,1,40000)||
               !s.period||s.period>127||
               !a.speed_ramp||!a.socket||a.socket->aim_height||!a.launch_bone_heading||a.launch_body_heading||
               a.ignore_actors||a.placement_launch||a.rewind_hit||a.flight_children||a.impact_children)return false;
            if(s.return_visits&&(s.return_visits>kBorgActorContactReturnLimit||a.flight_capsules.empty()||
               a.floor!=BorgProjectileFloor::StageRetire||a.stock_return!=BorgProjectileReturn::None||
               a.blast||a.impact_area||a.impact_hazard||a.impact_trail||a.impact_record||a.impact_sound||
               a.plant_on_stage!=255||a.walk_ticks||a.pull_units))return false;
        }
        if((a.placement_hp||a.hits_placements)&&(!borg_plain_placement_projectile(a)||p.variant!="normal"||
           p.movement!=BorgBattleMovement::Grounded||p.cruise||a.placement_hp>kBorgPlacementHpMax||
           (a.placement_hp&&(a.hits_placements||(a.floor!=BorgProjectileFloor::Ignore&&
            !(a.floor==BorgProjectileFloor::StageRetire&&a.placement_flight&&a.placement_terminal_area&&
              a.placement_terminal_area->trigger==BorgPlacementAreaTrigger::CommandDamageExpiry))))))return false;
        if(a.placement_launch&&(!a.placement_hp||a.rise||a.launch_body_heading||
                                !borg_placement_launch_valid(*a.placement_launch)))return false;
        if(a.placement_launch_even&&(!a.placement_launch||
                                      !borg_placement_launch_valid(*a.placement_launch_even)))return false;
        if(const auto& f=a.placement_flight;f&&
           (!a.placement_hp||a.rise||a.gravity||!borg_placement_flight_valid(*f)||f->deceleration>a.speed))return false;
        if(const auto& n=a.placement_sweep_threshold;n&&(!a.placement_hp||!finite(*n,.01f,32.f)))return false;
        if(const auto& area=a.placement_terminal_area;area&&(
           !a.placement_hp||unsigned(area->trigger)>unsigned(BorgPlacementAreaTrigger::CommandDamageExpiry)||
           (borg_placement_area_needs_command(area->trigger)&&
            (!p.placement_command||p.placement_command->projectile!=&a-p.projectiles.data()))||
           (borg_placement_area_on_damage(area->trigger)&&!can_start_area_hits)||
           (area->sounds&&(area->trigger!=BorgPlacementAreaTrigger::CommandDamageExpiry||
                           !borg_package_asset_path_valid(area->sounds->paid)||
                           !borg_package_asset_path_valid(area->sounds->bound)))||
           !borg_placement_area_clock_valid(area->clock)||!area->queries||area->queries>60||!area->damage||area->damage>10000||
            area->owned_placement_damage>kBorgPlacementHpMax||
             area->friendly.self_damage>10000||area->friendly.ally_damage>10000||
             (area->reaction_flight&&!borg_placement_area_reaction_valid(*area->reaction_flight))||
             (area->ordered_amount&&(!finite(area->ordered_amount->carrier_relative,0,16)||p.damage_kind))||
             (area->retire_delay&&(area->retire_delay<2||area->retire_delay>kBorgPlacementAreaTailMax))))
            return false;
        if(const auto& ramp=a.speed_ramp;ramp&&(
           a.sustained||a.rise||a.gravity||a.floor==BorgProjectileFloor::Land||
           (a.guidance&&(ramp->spatial||!a.launch_bone_heading||!a.socket||a.count!=1||a.spread))||
           !finite(ramp->gain,.01f,20.f)||!finite(ramp->cap,1.f,ramp->spatial?160.f:140.f)||ramp->cap<=a.speed||
           (ramp->spatial&&(!a.socket||!a.socket->aim_height||!a.continue_after_actor_hit||
              a.placement_hp||a.hits_placements||a.spread||a.launch_body_heading||a.accuracy_sensitive||
              a.floor!=BorgProjectileFloor::Ignore))))
            return false;
        if(const auto& aim=a.ballistic_aim;aim){
            if(a.count!=1||a.sustained||a.guidance||a.speed_ramp||a.rise||a.spread||
               a.floor==BorgProjectileFloor::Land||a.launch_body_heading||a.accuracy_sensitive||
               (a.socket&&a.socket->aim_height)||!finite(a.gravity,.01f,8.f)||!finite(aim->pitch_cap,.01f,1.4f))
                return false;
            if(const auto& r=aim->refit;r&&(!r->interval||r->interval>60||r->interval>a.lifetime||
               !finite(r->minimum,0,a.gravity)||!finite(r->maximum,a.gravity,8.f)||
               r->maximum<=r->minimum||!finite(r->step,.01f,8.f)))
                return false;
        }
        if(const auto& s=a.impact_sound;s&&(a.sustained||!borg_impact_lane_reachable(a,s->lane)||
                                         !borg_package_asset_path_valid(s->path)))return false;
        if(const auto& r=a.impact_record;r&&(a.sustained||!borg_impact_lane_reachable(a,r->lane)||
                !r->record||r->record>=256||!r->scale_percent||r->scale_percent>400||!r->ticks||r->ticks>120||
                r->end_scale>400||(r->end_scale&&r->ticks<2)))return false;
        if(!a.launch_sound.empty()&&!borg_package_asset_path_valid(a.launch_sound))return false;
        if(const auto& r=a.record_look;r){
            if(r->team_material){
                const auto [friendly,opposing]=*r->team_material;
                if(friendly>255||opposing>255||friendly==opposing)return false;
            }
            if(!r->record||r->record>=32||!r->scale_percent||r->scale_percent>400||a.look||a.animation||a.sustained)
                return false;
            if(r->launch_yaw&&!r->spin_y)return false;
            if(r->launch_yaw&&(r->spin_y||r->velocity_basis))return false;
            if(r->velocity_basis&&r->spin_y)return false;
            if(r->spin_y){
                if(a.record_trail||a.placement_hp)return false;
                if(r->launch_yaw){
                    if(a.visual!=BorgAttackVisual::Orb||!a.ballistic_aim)return false;
                }else if(a.visual!=BorgAttackVisual::Shuriken||a.gravity||a.guidance||a.speed_ramp||
                         (a.floor!=BorgProjectileFloor::Ignore&&a.floor!=BorgProjectileFloor::StageRetire))return false;
            }else if(a.visual!=BorgAttackVisual::Orb&&a.visual!=BorgAttackVisual::Shuriken)return false;
        }
        if(const auto* layers=a.area_layers()){
            if(layers->size()>kBorgAreaLayers)return false;
            for(unsigned i=0;i<layers->size();++i){
                const auto& layer=(*layers)[i];
                if(!layer.record||layer.record>=256||layer.keys.empty()||layer.keys.size()>16)return false;
                for(unsigned j=0;j<i;++j)if((*layers)[j].record==layer.record)return false;
                int last=-1;
                for(const auto& key:layer.keys){
                    if(key.age<=last||key.age>=120||!finite(key.alpha,0,1)||(layer.material_zero&&key.alpha!=1))return false;
                    for(auto scale:key.scale)if(!finite(scale,.001f,4))return false;
                    last=key.age;
                }
            }
        }
        if(const auto& t=a.record_trail;t&&(!a.record_look||!t->record||t->record>=32||!t->scale_percent||
            t->scale_percent>400||!t->count||t->count>kBorgProjectileTrailSamples||!t->interval||t->interval>30))
            return false;
        if(unsigned(a.visual)>3||unsigned(a.floor)>4||(!a.sustained&&a.floor==BorgProjectileFloor::StageClip)||
           (a.launch_body_heading&&(a.sustained||(a.socket&&a.socket->aim_height)))||
           (a.beam_sweep&&(!a.sustained||a.sustained->turn||a.floor!=BorgProjectileFloor::StageClip||
                           (a.socket&&a.socket->aim_height)||a.lifetime<2||
                           a.beam_sweep->travel<1||a.beam_sweep->travel>2400||a.beam_sweep->drop<1||
                           a.beam_sweep->drop>=a.sustained->length||!a.beam_sweep->impact_radius||a.beam_sweep->impact_radius>180))||
           (a.proximity&&(a.floor!=BorgProjectileFloor::Land||a.count!=1||!a.ignore_actors||!a.blast||
                         a.blast->trigger!=BorgBlastTrigger::Expiry||a.guidance||!a.proximity->radius||
                         a.proximity->radius>600||a.proximity->arming>=a.lifetime))||
           (a.attraction&&(!a.proximity||a.attraction->radius<=a.proximity->radius||a.attraction->radius>1800||
                           !finite(a.attraction->acceleration,.125f,8.f)||
                           !finite(a.attraction->cap,a.attraction->acceleration,32.f)))||
           (a.fuse_tail&&(a.fuse_tail>120||a.floor!=BorgProjectileFloor::Land||a.count!=1||!a.ignore_actors||
                          !a.blast||a.blast->trigger!=BorgBlastTrigger::Expiry))||
           (a.blast_children!=255&&(!a.blast||a.blast_children>=p.projectiles.size()))||
           (a.flight_children&&(a.sustained||a.count!=1||a.lifetime<3||a.flight_children->projectile>=p.projectiles.size()||
              !a.flight_children->first||!a.flight_children->interval||!a.flight_children->count||a.flight_children->count>8||
              u32(a.flight_children->first)+u32(a.flight_children->count-1)*a.flight_children->interval>=a.lifetime-1u))||
            (a.impact_children&&(a.sustained||a.count!=1||a.impact_children->projectile>=p.projectiles.size()||
              !borg_impact_lane_reachable(a,a.impact_children->lane)))||
            (a.impact_trail&&(!borg_impact_pattern_valid(a,*a.impact_trail)||
              !a.impact_trail->mark_size||a.impact_trail->mark_size>180||!a.impact_trail->mark_ticks||a.impact_trail->mark_ticks>30))||
             (a.impact_hazard&&(!borg_impact_pattern_valid(a,*a.impact_hazard)||!a.impact_hazard->hit_radius||
               a.impact_hazard->hit_radius>180||a.impact_hazard->height>600||!a.impact_hazard->ticks||
               a.impact_hazard->ticks>60||!a.impact_hazard->damage||a.impact_hazard->damage>10000||a.impact_hazard->first_query>60))||
             (a.impact_area&&(a.sustained||a.blast||a.impact_hazard||a.rewind_hit||a.plant_on_stage!=255||
               a.impact_area->trigger==BorgBlastTrigger::Expiry||a.impact_area->trigger==BorgBlastTrigger::Remote||
               !borg_blast_trigger_reachable(a,a.impact_area->trigger)||
               !borg_placement_area_clock_valid(a.impact_area->clock)||
               (!a.impact_area->bound_sound.empty()&&(!a.impact_area->shared_shape||a.impact_sound||
                 !borg_package_asset_path_valid(a.impact_area->bound_sound)))||
               !a.impact_area->queries||a.impact_area->queries>60||!a.impact_area->damage||a.impact_area->damage>10000))||
            (a.impact_world_space&&!a.impact_trail&&!a.impact_hazard)||
           (a.smoke&&(!a.blast||a.smoke->radius<8||a.smoke->radius>600||!a.smoke->ticks||a.smoke->ticks>600))||
           (a.ink&&(!a.blast||!a.blast->damage||!a.ink->ticks||a.ink->ticks>300||
                    a.ink->coverage<10||a.ink->coverage>80||!a.ink->opacity))||
           (a.accuracy&&(!a.blast||!a.blast->damage||!a.accuracy->ticks||a.accuracy->ticks>300||
                         !finite(a.accuracy->radians,.01f,.45f)))||
           (a.accuracy_sensitive&&(a.sustained||a.guidance||a.ignore_actors||!a.damage))||
           !a.count||a.count>kBorgBattleVolley||!finite(a.speed,1,140)||
           (a.sustained&&(a.visual!=BorgAttackVisual::Beam||a.count!=1||a.rise||a.gravity||a.spread||!a.damage||
            (a.floor!=BorgProjectileFloor::Ignore&&a.floor!=BorgProjectileFloor::StageClip)||a.ignore_actors||a.blast||a.guidance||a.rewind_hit||a.pull_units||
            a.walk_ticks||a.stock_return!=BorgProjectileReturn::None||a.plant_on_stage!=255||
            a.sustained->length<40||a.sustained->length>2400||!a.sustained->interval||a.sustained->interval>a.lifetime||
            !finite(a.sustained->turn,0,.25f)))||
           (a.socket&&(a.socket->bone>=32||!std::all_of(a.socket->local.begin(),a.socket->local.end(),
                                                     [&](f32 v){return finite(v,-500,500); })))||
           (a.look&&(!a.look->size||a.look->size>180))||
           (a.animation&&(!finite(a.animation->spin,-2,2)||a.animation->pulse_period>240||a.animation->pulse_percent>75||
               (bool(a.animation->pulse_period)!=bool(a.animation->pulse_percent))||
               (a.animation->spin&&a.visual!=BorgAttackVisual::Shuriken&&a.visual!=BorgAttackVisual::Orb)))||
           !finite(a.rise,-100,100)||!finite(a.gravity,0,8)||!finite(a.spread,0,.8f)||!finite(a.radius,1,60)||
            !a.lifetime||a.lifetime>600||
              (!a.damage&&!a.size_contact_steps&&!a.blast&&a.plant_on_stage==255&&!a.rewind_hit&&!a.flight_children&&!a.impact_children&&
               !a.impact_trail&&!a.impact_hazard&&!a.impact_area)||a.damage>10000||
           (a.ignore_actors&&(a.damage||a.walk_ticks||a.pull_units))||!borg_projectile_return_reachable(a,a.stock_return)||
           (a.guidance&&(unsigned(a.guidance->target)>1||(!a.guidance->socket&&!finite(a.guidance->turn,.001f,1.f))||
                        !a.guidance->ticks||a.guidance->ticks>a.lifetime))||
            (a.rewind_hit&&(p.movement!=BorgBattleMovement::Grounded||a.ignore_actors||a.pull_units||
                          a.count!=1||!a.rewind_hit->speed||a.rewind_hit->speed>16||a.rewind_hit->set>=p.anchor_sets.size()||
                          p.anchor_sets[a.rewind_hit->set].fence||p.anchor_sets[a.rewind_hit->set].return_on_reach||
                         (a.rewind_hit->fallback!=255&&(a.rewind_hit->fallback>=p.projectiles.size()||
                             p.projectiles[a.rewind_hit->fallback].sustained||p.projectiles[a.rewind_hit->fallback].rewind_hit||
                             p.projectiles[a.rewind_hit->fallback].ballistic_aim||
                            p.projectiles[a.rewind_hit->fallback].plant_on_stage!=255||
                              borg_has_scoped_actor_contact(p.projectiles[a.rewind_hit->fallback])||
                              p.projectiles[a.rewind_hit->fallback].size_contact_steps||
                            p.projectiles[a.rewind_hit->fallback].stock_return!=BorgProjectileReturn::None))))||
           (a.plant_on_stage!=255&&(a.plant_on_stage>=p.anchor_sets.size()||a.floor!=BorgProjectileFloor::StageRetire||
                                   a.rewind_hit||a.count!=1))||
            (a.blast&&(!a.blast->radius||a.blast->radius>1200||(!a.blast->damage&&!a.smoke)||a.blast->damage>10000||
                      (a.blast->include_owner&&p.movement==BorgBattleMovement::NormalGRed)||
                      !borg_blast_trigger_reachable(a,a.blast->trigger)))||
           a.pull_units>kBorgBattlePullUnits||(a.pull_units&&p.movement!=BorgBattleMovement::Grounded)||
            (a.walk_ticks?(a.walk_ticks>600||a.walk_percent<25||a.walk_percent>200):a.walk_percent!=0))return false;
        const auto valid_child=[](const auto& child){
              return !(child.blast_children!=255||child.flight_children||child.impact_children||child.impact_hazard||child.impact_area||child.blast||child.smoke||
                 child.sustained||child.socket||child.guidance||child.proximity||child.ballistic_aim||
               child.rewind_hit||child.plant_on_stage!=255||child.stock_return!=BorgProjectileReturn::None||
                child.ignore_actors||!child.damage||child.launch_body_heading||borg_has_scoped_actor_contact(child)||
                child.placement_hp||child.hits_placements);
        };
        if(a.blast_children!=255){
            const auto& child=p.projectiles[a.blast_children];
            if(!valid_child(child)||child.count<2||child.spread)return false;
        }
        if(a.flight_children&&!valid_child(p.projectiles[a.flight_children->projectile]))return false;
        if(a.impact_children){
            const auto& child=p.projectiles[a.impact_children->projectile];
            if(!valid_child(child)||(a.impact_children->radial&&(child.count<2||child.spread)))return false;
        }
    }
    for(const auto& e:p.emitters){
        if(e.watches>=p.moves.size()||e.projectile>=p.projectiles.size()||p.projectiles[e.projectile].sustained||
           (p.moves[e.watches].releases.empty()&&!p.moves[e.watches].held_fire)||
           p.projectiles[e.projectile].stock_return!=BorgProjectileReturn::None||
           p.projectiles[e.projectile].rewind_hit||p.projectiles[e.projectile].plant_on_stage!=255||p.projectiles[e.projectile].socket||
            p.projectiles[e.projectile].impact_area||p.projectiles[e.projectile].ballistic_aim||
            p.projectiles[e.projectile].placement_hp||p.projectiles[e.projectile].hits_placements||
            p.projectiles[e.projectile].launch_body_heading||borg_has_scoped_actor_contact(p.projectiles[e.projectile])||
            p.projectiles[e.projectile].size_contact_steps||
           !finite(e.side,-120,120)||!finite(e.height,0,240)||!finite(e.behind,0,180)||!e.lifetime||e.lifetime>600)
            return false;
    }
    for(const auto& set:p.anchor_sets)
        if(!set.capacity||set.capacity>kBorgBattleAnchors||
           (set.fence&&(set.return_on_reach||set.capacity<2||!set.fence->radius||set.fence->radius>120||!set.fence->damage||
                        set.fence->damage>10000||!set.fence->ticks||set.fence->ticks>600||set.fence->recoil>40)))return false;
    for(const auto& path:p.movement_sound)if(!path.empty()&&
        (p.movement==BorgBattleMovement::Stationary||!borg_package_asset_path_valid(path)))return false;
    for(unsigned i=0;i<p.ground_entry_sound.size();++i){
        const auto& path=p.ground_entry_sound[i];
        if(path.empty())continue;
        if(p.variant!="normal"||p.movement!=BorgBattleMovement::Grounded||p.static_body()||
           p.cruise||p.fly_toggle||p.flight_ticks||!borg_package_asset_path_valid(path)||
           (i==unsigned(BorgGroundEntry::Dash)&&p.dash_disabled)||
           (i==unsigned(BorgGroundEntry::Jump)&&!p.movement_sound[0].empty())||
           (i==unsigned(BorgGroundEntry::Landing)&&!p.movement_sound[2].empty()))return false;
    }
    for(const auto& fx:p.movement_fx){
        const auto event=u8(fx.event);
        if((event!=1&&event!=2&&event!=4&&event!=8)||unsigned(fx.style)>1||!fx.size||fx.size>180||fx.bone>=32||
           (fx.event==BorgMovementCue::Rise?fx.duration!=0:(!fx.duration||fx.duration>60))||
           !std::all_of(fx.local.begin(),fx.local.end(),[&](f32 x){return finite(x,-500,500);}))return false;
    }
    std::array<const BorgBattleMove*,2> gestures{};
    if(p.part_slots.size()>kBorgBattlePartSlots)return false;
    const auto part_pose_valid=[&](const auto& pose){
        if(pose)for(unsigned axis=0;axis<3;++axis)
            if(!finite(pose->offset[axis],-1000,1000)||!finite(pose->degrees[axis],-180,180))return false;
        return true;
    };
    for(unsigned i=0;i<p.part_slots.size();++i){
        const auto& part=p.part_slots[i];
        if(!borg_gameplay_detail::id(part.id)||part.bone>=32||part.record>255||!part_pose_valid(part.pose)||
           unsigned(part.basis)>unsigned(BorgPartBasis::ParentAverage))return false;
        for(unsigned axis=0;axis<3;++axis)
            if(part.turn_step[axis]>8192||(part.turn_start[axis]&&!part.turn_step[axis]))return false;
        if(part.mount_spin&&(!part.record||part.mount_spin->axis>2||part.mount_spin->period<2||part.mount_spin->period>240))
            return false;
        if(const auto& rule=part.placement){
            if(!part.record||rule->parity>1||!finite(rule->growth,.001f,1)||!p.placement_command||
               p.placement_command->projectile>=p.projectiles.size())return false;
            const auto& shot=p.projectiles[p.placement_command->projectile];
            const auto& launch=rule->parity?shot.placement_launch:shot.placement_launch_even;
            if(!launch||!shot.placement_launch_even||part.bone!=launch->point_bone)return false;
            for(unsigned j=0;j<i;++j)if(const auto& other=p.part_slots[j].placement;other&&other->parity==rule->parity)return false;
        }
        for(unsigned j=0;j<i;++j)if(p.part_slots[j].id==part.id)return false;
    }
    if(p.static_part_hierarchies.size()>kBorgBattlePartRecords)return false;
    for(unsigned i=0;i<p.static_part_hierarchies.size();++i){
        const auto record=p.static_part_hierarchies[i];
        if(!record||record>255||std::count(p.static_part_hierarchies.begin(),p.static_part_hierarchies.end(),record)!=1||
           std::any_of(p.part_materials.begin(),p.part_materials.end(),[record](const auto& m){return m.record==record;})||
           std::none_of(p.part_slots.begin(),p.part_slots.end(),[record](const auto& s){return s.record==record;}))return false;
    }
    if(p.part_materials.size()>kBorgBattlePartRecords)return false;
    for(unsigned i=0;i<p.part_materials.size();++i){
        const auto& part=p.part_materials[i];
        if(!part.record||part.record>255||part.clip>255||unsigned(part.playback)>2||part.first>part.last||part.last>600||
           part.last-part.first>=240||((part.first==part.last)!=(part.playback==BorgPartMaterialPlayback::Sample)))return false;
        for(unsigned j=0;j<i;++j)if(p.part_materials[j].record==part.record)return false;
        bool used=false;
        for(const auto& slot:p.part_slots)used|=slot.record==part.record;
        for(const auto& move:p.moves)for(const auto& swap:move.part_swaps)used|=swap.record==part.record;
        if(!used)return false;
    }
    unsigned release_sound_count=0;
    std::array<bool,kBorgBattleAttacks> scoped_contact_released{};
    std::array<bool,kBorgBattleAttacks> size_contact_released{};
    std::array<bool,kBorgBattleAttacks> placement_released{};
    for(const auto& m:p.moves){
        if(!borg_battle_reaction_scope_valid(p,m)||!borg_battle_pose_followup_valid(p,m)||
           !borg_battle_contact_damage_valid(p,m)||!borg_battle_contact_sound_valid(p,m)||
           !borg_battle_contact_impact_valid(p,m)||!borg_battle_contact_pose_hold_valid(p,m))return false;
        if(m.pose_authored_loop_window&&(m.static_pose||!p.record_zero_body||p.movement!=BorgBattleMovement::Grounded))return false;
        if((p.static_body()&&!m.static_pose)||(m.static_pose&&(m.pose_start||!m.part_motions.empty()||
           !m.part_spins.empty()||!m.part_scrolls.empty()||!m.part_swaps.empty())))return false;
        if(p.cruise_entry&&(!m.static_pose||m.context!=BorgBattleContext::Airborne))return false;
        if(p.static_grounded_body&&m.context!=BorgBattleContext::Grounded)return false;
        if(m.walk_aim||m.both_blend){
            if(m.static_pose||m.pose_followup||m.pose_authored_loop_window||m.turning_volley||
               m.context!=BorgBattleContext::Grounded||p.movement!=BorgBattleMovement::Grounded||
               p.cruise||m.both_blend>255||m.both_blend>=m.duration)return false;
            if(const auto& a=m.walk_aim;a){
                if(m.both_blend||!p.walk_cycle||!a->upper_blend||a->upper_blend>255||a->upper_blend>=m.duration||
                   !a->lower_blend||a->lower_blend>255||a->lower_blend>=m.duration||!a->return_blend||a->return_blend>255||
                   !a->turn||a->turn>16384||a->limit<16384||a->limit>32767||
                   !std::all_of(a->clips.begin(),a->clips.end(),clip))return false;
            }
        }
        // A pose-free move may keep ordinary locomotion only as a plain paid
        // projectile, or as a field-only action: the placed field is the
        // visible executable marker and the body keeps its locomotion pose.
        if(m.static_pose&&!p.static_cruise_body&&
           (p.movement!=BorgBattleMovement::Grounded||(m.releases.empty()&&!m.field)||m.held_fire||m.melee||
            m.detonation||m.guard||!m.emitters.empty()||m.power_field||m.slow_field||!m.anchors.empty()||
            (m.field&&!m.releases.empty())||
            (!m.free_release&&std::any_of(m.releases.begin(),m.releases.end(),
                                          [](const auto& r){return !r.cost;}))))return false;
        if(m.charge&&(p.air_meter||m.charge->ticks<2||m.charge->ticks>60))return false;
        if(m.free_release&&(m.releases.empty()||m.entry_stock||
           std::any_of(m.releases.begin(),m.releases.end(),[](const auto& r){return r.cost;})))return false;
        if(m.entry_stock&&(m.entry_stock->stock>=p.stocks.size()||!m.entry_stock->minimum||
           m.entry_stock->minimum>p.stocks[m.entry_stock->stock].capacity))return false;
        if(m.placement_cooldown&&(m.placement_cooldown<=m.duration||m.placement_cooldown>kBorgPlacementCooldownTicks||
           m.releases.size()!=1||!m.entry_stock||m.entry_stock->minimum!=1||
           m.entry_stock->stock!=m.releases[0].stock||m.releases[0].projectile>=p.projectiles.size()||
           !p.projectiles[m.releases[0].projectile].placement_hp||
           std::count_if(p.moves.begin(),p.moves.end(),[&](const auto& other){return other.button==m.button;})!=1))
            return false;
        if(const auto& t=m.throw_aim;t){
            if(t->retain&&(p.variant!="normal"||p.damage_kind||m.button!=BorgBattleButton::B||m.hold_cycles))return false;
            if(!m.walk_aim||!finite(t->degrees,1,180)||!t->stationary_turn||t->stationary_turn>32767||
               !t->budget||t->budget>120||m.activation!=BorgBattleActivation::Press||m.release_gate||m.aim_lock||
               m.held_fire||m.charge||m.guard||m.free_release||m.placement_cooldown||
               m.releases.size()!=1||!borg_battle_direct_releases(p,m))return false;
            const auto& r=m.releases.front();
            const auto& shot=p.projectiles[r.projectile];
            if(r.frame<=m.walk_aim->upper_blend||r.count||r.return_pair||!r.cost||
               !shot.socket||!shot.socket->aim_height||shot.count!=1||shot.gravity||shot.rise||shot.spread||
               shot.guidance||shot.speed_ramp||shot.launch_body_heading||shot.ballistic_aim||shot.accuracy_sensitive||
               shot.floor!=BorgProjectileFloor::StageRetire||shot.placement_hp||shot.hits_placements||
               shot.size_contact_steps||borg_has_scoped_actor_contact(shot))return false;
        }
        if(const auto& g=m.release_gate;g&&(
           m.held_fire||m.hold_cycles||m.aim_lock||m.melee||m.guard||m.field||m.power_field||m.slow_field||
           m.detonation||!m.anchors.empty()||!m.emitters.empty()||m.releases.size()!=1||
           m.releases[0].frame!=g->frame||!g->timeout||g->timeout>120||
           !finite(g->half_angle,.01f,1.5707964f)))return false;
        if(const auto& v=m.turning_volley){
            if(p.movement!=BorgBattleMovement::Grounded||m.context!=BorgBattleContext::Grounded||
               m.activation!=BorgBattleActivation::Press||m.static_pose||m.pose_start||m.pose_followup||
               m.pose_authored_loop_window||m.entry_range||m.entry_stock||m.hold_cycles||m.release_gate||
               m.placement_cooldown||m.aim_lock||m.guard||m.charge||m.free_release||
               m.releases.size()!=1||!borg_battle_direct_releases(p,m)||
               !finite(v->close_range,1,20000)||!v->turn_step||v->turn_step>32767||
               !v->aim_budget||v->aim_budget>120||!v->repeat_budget||v->repeat_budget>120||
               !v->rearm||v->rearm>=v->terminal_wait||!clip(v->windup)||!v->blend||v->blend>60||
               !v->windup_end||!v->shot_end||m.duration!=v->completion()||
               !v->repeat_blend||v->repeat_blend>60)return false;
            const auto& r=m.releases.front();
            if(r.frame!=v->cue()||r.stock>=p.stocks.size()||r.cost!=1||r.count>1||r.return_pair||
               p.stocks[r.stock].add_on_debit||!p.stocks[r.stock].refill_ticks||
               (r.count&&r.followups[0]==r.projectile))return false;
            for(unsigned k=0;k<=r.count;++k){
                const auto& shot=p.projectiles[k?r.followups[0]:r.projectile];
                if(!shot.continue_after_actor_hit||!borg_scoped_actor_contact_valid(shot)||shot.placement_hp||shot.hits_placements||
                   shot.actor_contact_return_visits||shot.ballistic_aim||shot.launch_body_heading)return false;
            }
        }
        const bool multi=m.activation==BorgBattleActivation::Tap||m.activation==BorgBattleActivation::DoubleTap;
        if(m.duration<2||m.duration>600||(m.releases.empty()&&!m.melee&&!m.held_fire&&!m.detonation&&!m.guard&&!m.power_field&&
           !m.slow_field&&!m.field&&m.emitters.empty()&&m.anchors.empty())||
           m.releases.size()>kBorgBattleReleases||
           unsigned(m.button)>1||unsigned(m.context)>2||!clip(m.clip)||m.pose_start>600||
           !finite(m.entry_range,0,1200)||
           unsigned(m.activation)>3||
           (m.activation==BorgBattleActivation::ReleaseWindow?(m.minimum_hold>m.maximum_hold||m.maximum_hold>kBorgBattleHoldTicks||m.tap_window):
             multi?(m.minimum_hold||!m.maximum_hold||m.maximum_hold>60||!m.tap_window||m.tap_window>60):
                   (m.minimum_hold||m.maximum_hold||m.tap_window))||
           (m.hold_cycles&&(m.hold_cycles<2||m.hold_cycles>kBorgBattleRepeatCycles||m.activation!=BorgBattleActivation::Press||m.melee||
                            m.releases.size()!=1||!m.releases.front().cost)))return false;
        if(m.part_spins.size()+m.part_motions.size()+m.part_scrolls.size()>kBorgBattlePartAnimations)return false;
        std::array<u8,32> axes{};
        for(const auto& spin:m.part_spins){
            if(!spin.bone||spin.bone>=32||spin.axis>2||spin.period<2||spin.period>240||
               (axes[spin.bone]&(1u<<spin.axis)))return false;
            axes[spin.bone]|=u8(1u<<spin.axis);
        }
        u32 animated=0;
        for(const auto& part:m.part_motions){
            if(!part.bone||part.bone>=32||!clip(part.clip)||part.first>600||part.count<2||part.count>240||
               (animated&(1u<<part.bone)))return false;
            animated|=1u<<part.bone;
        }
        axes={};
        for(const auto& scroll:m.part_scrolls){
            if(scroll.bone>=32||scroll.axis>1||scroll.period<2||scroll.period>240||
               (axes[scroll.bone]&(1u<<scroll.axis)))return false;
            axes[scroll.bone]|=u8(1u<<scroll.axis);
        }
        u32 swapped=0;
        for(const auto& swap:m.part_swaps){
            if(swap.slot>=p.part_slots.size()||p.part_slots[swap.slot].placement||swap.first>swap.last||swap.last>=m.duration||
               (swap.stock&&(*swap.stock>=p.stocks.size()||!swap.record||p.part_slots[swap.slot].record))||
               swap.record>255||(swapped&(1u<<swap.slot))||(swap.pose&&(!swap.record||!part_pose_valid(swap.pose)))||
               (swap.bone&&(!swap.record||*swap.bone>=32)))return false;
            swapped|=1u<<swap.slot;
        }
        if(m.held_fire){
            const auto& h=*m.held_fire;
            if(!m.releases.empty()||m.melee||m.detonation||m.guard||!m.emitters.empty()||!m.anchors.empty()||
               m.activation!=BorgBattleActivation::Press||m.hold_cycles||
               !h.warmup||h.warmup>600||!h.fast_interval||h.fast_interval>h.slow_interval||h.slow_interval>600||
               h.cooldown>600||!borg_battle_emission_valid(p,h.stock,h.cost,h.projectile)||p.projectiles[h.projectile].sustained||
                  borg_has_scoped_actor_contact(p.projectiles[h.projectile])||p.projectiles[h.projectile].size_contact_steps||
                 p.projectiles[h.projectile].placement_hp||p.projectiles[h.projectile].hits_placements)return false;
        }
        if(multi){
            auto& other=gestures[unsigned(m.button)];
            if(other&&(other->maximum_hold!=m.maximum_hold||other->tap_window!=m.tap_window))return false;
            other=&m;
        }
        unsigned deployed=0;
        if((!m.emitters.empty()&&m.hold_cycles)||m.emitters.size()>kBorgBattleEmitters)return false;
        for(const auto& d:m.emitters){
            if(!d.frame||d.frame>=m.duration||d.emitter>=p.emitters.size()||(deployed&(1u<<d.emitter)))return false;
            deployed|=1u<<d.emitter;
        }
        if((!m.anchors.empty()&&m.hold_cycles)||m.anchors.size()>kBorgBattleAnchors)return false;
        unsigned previous_anchor=0;
        for(const auto& a:m.anchors){
            if(a.frame<=previous_anchor||a.frame>=m.duration||a.set>=p.anchor_sets.size()||
               a.rewind_speed>16||(a.rewind_speed&&(a.cost||a.forward||a.height||p.anchor_sets[a.set].fence))||
               !finite(a.forward,-400,400)||!finite(a.height,-120,400)||
                (a.cost?(a.stock>=p.stocks.size()||a.cost>p.stocks[a.stock].capacity||
                 (p.anchor_sets[a.set].return_on_reach?(p.stocks[a.stock].refill_ticks||a.cost!=1):
                    (!p.stocks[a.stock].refill_ticks||(p.stocks[a.stock].add_on_debit&&a.cost!=1)))):a.stock!=255))
                return false;
            previous_anchor=a.frame;
        }
        if(m.guard){
            const auto& g=*m.guard;
            if(!g.first||g.last<g.first||g.last>=m.duration||!finite(g.half_angle,.01f,3.141593f)||
               !g.contacts||g.contacts>16||(g.mask!=1&&g.mask!=2&&g.mask!=3&&g.mask!=7)||m.hold_cycles)return false;
        }
        if(m.detonation){
            const auto& d=*m.detonation;
            if(!d.frame||d.frame>=m.duration||d.projectile>=p.projectiles.size()||m.hold_cycles)return false;
            const auto& shot=p.projectiles[d.projectile];
            if(!shot.blast||shot.blast->trigger!=BorgBlastTrigger::Remote||
               (d.landed_only&&shot.floor!=BorgProjectileFloor::Land))return false;
        }
        if(m.power_field){
            const auto& field=*m.power_field;
            if(!field.frame||field.frame>=m.duration||field.radius<8||field.radius>600||!field.ticks||field.ticks>600||
               field.damage_percent<100||field.damage_percent>300||field.visual_percent<100||field.visual_percent>200||
               (field.damage_percent==100&&field.visual_percent==100)||
               !finite(field.forward,-500,500)||!finite(field.height,-300,500)||m.hold_cycles||m.held_fire)
                return false;
        }
        if(m.slow_field){
            const auto& field=*m.slow_field;
            if(!field.frame||field.frame>=m.duration||field.radius<8||field.radius>600||!field.ticks||field.ticks>600||
               field.actor_percent<25||field.actor_percent>100||field.shot_percent<25||field.shot_percent>100||
               (field.actor_percent==100&&field.shot_percent==100&&!field.break_guidance)||
               !finite(field.forward,-500,500)||!finite(field.height,-300,500)||m.hold_cycles||m.held_fire||m.power_field)
                return false;
        }
        if(m.field){
            const auto& f=*m.field;
            if(m.power_field||m.slow_field||m.held_fire||m.hold_cycles||!f.frame||f.frame>=m.duration||
               !f.ticks||f.ticks>600||!finite(f.forward,-500,500)||!finite(f.height,-300,500)||
               unsigned(f.shape)>1||!f.tint[3]||(!f.texture.empty()&&!borg_package_asset_path_valid(f.texture))||
               (f.socket&&(f.forward||f.height||f.socket->aim_height||f.socket->bone>=32||
                 !std::all_of(f.socket->local.begin(),f.socket->local.end(),[&](f32 x){return finite(x,-500,500);})))||
               (f.effects.empty()&&!f.shot_pull&&!f.core_damage&&!f.actor_pull)||f.effects.size()>kBorgFieldEffects)return false;
            for(auto extent:f.extent)if(extent<8||extent>600||(f.shape==BorgFieldShape::Sphere&&extent!=f.extent[0]))return false;
            if(f.shot_pull&&(unsigned(f.shot_pull->scope)>3||!finite(f.shot_pull->acceleration,.125f,16.f)))return false;
            if(f.drift&&(f.follow||!finite(f.drift->speed,.25f,100.f)||!finite(f.drift->deceleration,.25f,f.drift->speed)||
                std::ceil(f.drift->speed/f.drift->deceleration)>=f.ticks||
                std::ceil(f.drift->speed/f.drift->deceleration)>120))return false;
            if(f.slot&&(!borg_gameplay_detail::id(f.slot->id)||
               (f.slot->on_ready&&(!f.drift||f.drift->active_while_moving))))return false;
            if(f.actor_pull&&(unsigned(f.actor_pull->scope)>3||!finite(f.actor_pull->step,.125f,16.f)||
               !finite(f.actor_pull->half_angle,0,1.5707964f)))return false;
            if(f.actor_pull&&f.actor_pull->point){
                const auto& point=*f.actor_pull->point;
                if(!finite(point.forward,-2000,2000)||!finite(point.height,-600,600)||point.minimum>600)return false;
            }
            if(const auto& core=f.core_damage;core&&(unsigned(core->scope)>3||!core->radius||
               core->radius>*std::min_element(f.extent.begin(),f.extent.end())||!core->damage||core->damage>10000||
               !core->interval||core->interval>=f.ticks||
               (p.movement==BorgBattleMovement::NormalGRed&&core->scope!=BorgFieldScope::Enemies)))return false;
            if(const auto& debit=f.debit;debit&&(debit->cost<1||debit->cost>255||
               std::none_of(p.stocks.begin(),p.stocks.end(),
                            [&](const auto& stock){return stock.id==debit->stock;})))return false;
            u32 seen=0;
            for(const auto& e:f.effects){
                if(unsigned(e.kind)>4||unsigned(e.scope)>3)return false;
                const auto bit=1u<<(4*unsigned(e.kind)+unsigned(e.scope));
                if(seen&bit)return false;
                seen|=bit;
                const unsigned lo=e.kind==BorgFieldEffectKind::BreakGuidance?0:
                                   e.kind>=BorgFieldEffectKind::ShotDamage?100:25;
                const unsigned hi=e.kind==BorgFieldEffectKind::BreakGuidance?0:
                                   e.kind==BorgFieldEffectKind::ShotDamage?300:
                                   e.kind==BorgFieldEffectKind::ShotSpeed?100:200;
                if(e.value<lo||e.value>hi||e.value==100)return false;
            }
        }
        if(m.full_body_action&&(m.static_pose||m.walk_aim||m.both_blend||p.movement!=BorgBattleMovement::Grounded))return false;
        if(const auto& aim=m.shot_aim;aim){
            if(!m.full_body_action||!aim->joint||aim->joint>=32||!aim->turn||aim->turn>16384||
               !finite(aim->damping,0,1)||m.pose_segments.size()<2||!m.pose_segments[1].start||
               m.releases.size()!=1||m.releases[0].count||m.releases[0].frame<=m.pose_segments[1].start||
               !borg_battle_direct_releases(p,m)||m.hold_cycles||m.combo_next||m.release_gate||m.aim_lock||
               m.charge||m.move_drive||m.move_approach||m.turning_volley||m.chain_only||
               (p.pose_look&&p.pose_look->joint==aim->joint))return false;
            const auto& shot=p.projectiles[m.releases[0].projectile];
            if(!shot.guidance||!shot.guidance->socket||!shot.socket||shot.socket->bone!=aim->joint)return false;
        }
        if(const auto& phases=m.shot_phases;phases){
            if(!m.shot_aim||m.pose_segments.size()!=3||!phases->turn_budget||phases->turn_budget>600||
               !phases->fall_ticks||phases->fall_ticks>600||phases->landing_recovery>120||
               !finite(phases->gravity,.01f,8)||!finite(phases->retention,0,1)||
               p.air_meter||p.cruise||p.flight_ticks||p.fly_toggle||m.pose_authored_loop_window||
                m.last_marker()+1>=m.pose_segments[2].start)return false;
            if(const auto& t=phases->travel;t){
                if(m.activation!=BorgBattleActivation::Press||m.entry_range||m.entry_stock||m.placement_cooldown||
                   m.release_gate||m.guard||p.neutral_chain||!finite(t->fall_limit,.01f,140)||!finite(t->height,.01f,4000)||
                   (t->trail_speed&&(!finite(*t->trail_speed,0,140)||!p.ground_pulse||!p.ground_pulse->trail)))return false;
            }
            for(unsigned i=0;i<3;++i){
                const auto& segment=m.pose_segments[i];
                const auto next=i==2?m.duration:m.pose_segments[i+1].start;
                if(phases->ends[i]<=segment.start_frame||phases->ends[i]>600||
                   segment.start+segment.wait_visit(phases->ends[i])!=unsigned(next))return false;
            }
        }
        if(m.melee){
            const auto& a=*m.melee;
            if(!a.valid_volumes()||(!a.volumes.empty()&&(!m.full_body_action||!borg_battle_direct_melee(m)||
               m.hold_cycles||p.neutral_chain||p.size_receiver)))return false;
            if(!a.first||a.last<a.first||a.last>=m.duration||!a.damage||a.damage>10000||
               !finite(a.height,-200,200))return false;
            if(a.centered){
                if(!finite(a.reach,1,1)||!finite(a.radius,1,240)||!finite(a.half_height,1,240))return false;
            }else if(!finite(a.reach,1,220)||!finite(a.radius,1,40)||!finite(a.half_height,1,100))return false;
        }
        if(m.extra_melee.size()>=kBorgBattleMeleeWindows)return false;
        if(const auto& child=m.attached_swing;child){
            if(!m.melee||!m.extra_melee.empty()||m.melee->volumes.empty()||
               !m.melee->volumes.front().placed||child->extra_visits>127||
               unsigned(m.melee->first)+child->extra_visits!=m.melee->last||
               !std::all_of(m.melee->volumes.begin(),m.melee->volumes.end(),
                            [&](const auto& v){return v.last==m.melee->last;})||
               (!child->hit_sound.empty()&&!borg_package_asset_path_valid(child->hit_sound))||
               m.chain_only||m.combo_next||m.hold_cycles||m.contact_pose_hold||
               std::any_of(m.contact_sounds.begin(),m.contact_sounds.end(),[](const auto& c){return bool(c);}))
                return false;
        }
        for(const auto& a:m.extra_melee){
            if(!a.valid_volumes()||!m.melee||a.volumes.empty()!=m.melee->volumes.empty())return false;
            if(!a.first||a.last<a.first||a.last>=m.duration||!a.damage||a.damage>10000||
               !finite(a.radius,1,240)||!finite(a.height,-200,200)||!finite(a.half_height,1,240))return false;
            if(a.centered?(!finite(a.reach,1,1)):(!finite(a.reach,1,220)))return false;
        }
        if(const auto& d=m.move_drive;d&&(!d->accel||!d->cap||unsigned(d->first)+unsigned(d->accelerate_ticks)+
           unsigned(d->decay_ticks)>m.duration||(!finite(d->decay_share,.01f,.99f)&&d->decay_share!=1)))return false;
        if(const auto& a=m.move_approach;a&&(!a->ticks||!finite(a->speed,.01f,140)||unsigned(a->first)+unsigned(a->ticks)>m.duration||
           !finite(a->stop_distance,0,2000)||!finite(a->turn,0,3.141593f)))return false;
        if((m.strike_slide||m.rush||m.air_strike||m.ground_strike())&&(!m.full_body_action||!borg_battle_direct_melee(m)||m.move_approach||
            m.move_drive||m.charge||p.air_meter||p.cruise||p.fly_toggle||p.neutral_chain||p.flight_ticks))return false;
        if(const auto& s=m.step_strike;s){
            if(!p.step_dash||m.context!=BorgBattleContext::Grounded||m.activation!=BorgBattleActivation::Press||
               m.strike_slide||m.landing_strike||m.air_strike||m.rush||m.attached_swing||m.chain_only||m.combo_next||m.guard||
               m.pose_authored_loop_window||m.pose_segments.size()!=2||m.melee->volumes.empty()||
               m.melee->volumes.front().placed||!m.extra_melee.empty()||!m.entry_range||
               !s->turn||s->turn>16384||s->aim_ticks<2||s->aim_ticks>120||!s->way_ticks||s->way_ticks>120||
               !s->travel||s->travel>120||!s->spin_ticks||s->spin_ticks>120||
               !finite(s->reach,0,m.entry_range)||!finite(s->speed,.01f,140)||
               !finite(s->damping,0,1)||!finite(s->share,0,1))return false;
            const auto& first=m.pose_segments[0];const auto& tail=m.pose_segments[1];
            if(first.start||first.start_frame||!first.blend||first.hold||tail.blend||tail.hold||
               first.clip.group!=m.clip.group||first.clip.choice!=m.clip.choice||
               first.clip.group!=tail.clip.group||first.clip.choice!=tail.clip.choice||
               tail.start_frame+1!=tail.start||s->mark<=first.blend||s->restart<=s->mark||
               s->restart>=tail.start||s->brake<=tail.start||s->brake>=m.duration||
               m.melee->first!=s->restart||m.melee->last+1!=tail.start||
               std::any_of(m.melee->volumes.begin(),m.melee->volumes.end(),
                           [&](const auto& v){return v.last!=m.melee->last;})||
               std::any_of(m.slash_arcs.begin(),m.slash_arcs.end(),
                           [&](const auto& arc){return arc.first!=s->mark||arc.last+1!=tail.start;}))return false;
        }
        if(const auto* s=m.driven_strike()){
            if(m.context!=BorgBattleContext::Grounded||m.activation!=BorgBattleActivation::Press||
               m.strike_slide||m.air_strike||m.step_strike||m.rush||m.attached_swing||m.guard||
               m.pose_start||m.pose_followup||m.pose_authored_loop_window||!m.pose_segments.empty()||
               m.melee->volumes.empty()||!m.entry_range||!s->turn||s->turn>16384||s->aim_ticks>120||
               !s->way_ticks||s->way_ticks>120||s->stop_aim>=m.duration||
               !finite(s->drive,.01f,8)||!finite(s->blind_share,0,8)||!finite(s->cap,.01f,140)||
               !finite(s->near_reach,0,m.entry_range)||!finite(s->damping,0,1)||!finite(s->near_damping,0,1))return false;
            if(m.landing_strike){
                if(m.chain_strike||!p.landing_end||m.chain_only||m.combo_next||s->aim_ticks<2||s->renew||
                   !s->stop_aim||s->stop_aim>=s->brake||s->brake>=m.duration||
                   !finite(s->acceleration_share,-1,-.001f))return false;
            }else{
                if((m.chain_only?s->aim_ticks!=0:s->aim_ticks<2)||s->brake||s->acceleration_share!=0||
                   s->renew==1||s->renew>=m.duration||(s->stop_aim&&s->renew>=s->stop_aim)||
                   std::any_of(m.extra_melee.begin(),m.extra_melee.end(),[](const auto& hit){return hit.volumes.empty();}))
                    return false;
                // A continuation inherits its target and turn state. Do not
                // enter the middle of a plan from another controller or loop.
                const auto* link=&m;
                for(unsigned depth=0;link->combo_next;++depth){
                    const auto& next=*link->combo_next;
                    if(depth>=p.moves.size()||next.next>=p.moves.size()||!next.open)return false;
                    link=&p.moves[next.next];
                    if(!link->chain_strike||!link->chain_only||link->button!=m.button||link->entry_range!=m.entry_range)
                        return false;
                }
            }
        }
        if(m.combo_next&&(m.combo_next->next>=p.moves.size()||
           (p.moves[m.combo_next->next].chain_strike&&!m.chain_strike)))return false;
        if(m.strike_ring&&(!m.air_strike||!m.strike_ring->valid()))return false;
        if(const auto& s=m.air_strike;s){
            if(s->during_dash&&(!p.air_dash_drive||p.air_meter||p.variant!="normal"))return false;
            if(m.strike_slide||m.rush||m.attached_swing||m.context!=BorgBattleContext::Airborne||
               p.movement!=BorgBattleMovement::Grounded||m.activation!=BorgBattleActivation::Press||
               m.chain_only||m.combo_next||m.hold_cycles||m.melee->volumes.empty()||m.pose_segments.size()!=2||
               !m.entry_range||!s->joint||s->joint>=32||!s->turn||s->turn>16384||
               !s->aim_ticks||s->aim_ticks>120||!s->travel||s->travel>120||s->recovery>120||
               !finite(s->cap,.01f,140)||!finite(s->gap,0,m.entry_range)||!finite(s->share,0,1)||
               !finite(s->damping,0,1)||!finite(s->glide,0,1)||!finite(s->gravity,.01f,8)||
               !finite(s->fall_limit,.01f,140)||!finite(s->height,.01f,4000))return false;
            const auto& first=m.pose_segments[0];const auto& tail=m.pose_segments[1];
            if(!first.hold||!first.blend||first.start||first.start_frame||!tail.hold||!tail.blend||tail.start_frame||
               s->hold<=first.blend||s->renew<=s->hold||s->fall<=s->renew||s->fall>=tail.start||
               tail.start+tail.blend+1!=m.duration||m.last_marker()>=tail.start||
               m.melee->first<=s->hold||std::any_of(m.extra_melee.begin(),m.extra_melee.end(),
                   [&](const auto& hit){return hit.first<=s->hold||hit.volumes.empty();})||
               std::any_of(m.slash_arcs.begin(),m.slash_arcs.end(),[&](const auto& arc){return arc.first<=s->hold;}))
                return false;
        }
        if(const auto& s=m.strike_slide;s&&(m.rush||m.context!=BorgBattleContext::Grounded||
           !finite(s->gain,.001f,1)||!finite(s->cap,.01f,140)||!finite(s->turn,0,3.141593f)||
           !finite(s->near_distance,0,2000)||!finite(s->damping,0,1)||!finite(s->near_damping,0,1)||
           s->renew>=m.duration))return false;
        if(const auto& r=m.rush;r&&(!r->start||!r->travel||!r->brake||r->through<r->brake||
           !r->aim_ticks||r->aim_ticks>r->start||r->rest()>=m.duration||m.duration+r->through-r->brake>600||
           !finite(r->speed,.01f,140)||!finite(r->share,0,1)||!finite(r->hit_share,0,1)||!finite(r->lift,0,50)||
           !finite(r->damping,0,1)||!finite(r->turn,0,3.141593f)||!finite(r->glide,0,1)||
           m.combo_next||m.hold_cycles||m.pose_segments.size()<2||m.pose_segments.back().start!=r->rest()||
           m.pose_segments[m.pose_segments.size()-2].start>r->start||
            m.last_marker()>=r->start+r->travel||m.last_marker()>=unsigned(r->start)+1+r->through))return false;
        if(const auto& r=m.rush;r&&r->aim){
            const auto& aim=*r->aim;
            if(aim.momentum&&(p.movement!=BorgBattleMovement::Grounded||
               m.activation!=BorgBattleActivation::Press||m.chain_only))return false;
            if(!aim.joint||aim.joint>=32||!finite(aim.range,1,40000)||r->aim_ticks<2||
               !r->turn_word()||r->turn_word()>16384||(p.pose_look&&p.pose_look->joint==aim.joint))return false;
        }
        if(const auto& r=m.rush;r&&r->tail){
            const auto& tail=*r->tail;
            const auto& segment=m.pose_segments.back();
            if(tail.land_mark<=segment.start_frame||tail.land_mark>=tail.end_frame||tail.end_frame>600||
               !finite(tail.gravity,.01f,8)||tail.recovery>120||
               r->rest()+segment.wait_visit(tail.end_frame)!=m.duration)return false;
        }
        if(const auto& r=m.rush;r){
            if(r->pulses&&(!p.ground_pulse||!p.ground_pulse->trail))return false;
            if(r->hit_camera&&(!r->hit_camera->valid()||!r->aim||!p.camera_follow||!p.camera_body))return false;
            // The actor channel can outlive its initiating action. Only the
            // skinned body and rigid parts support this additive material.
            if(r->flash&&(!r->flash->duration||r->flash->duration>600||p.static_body()||
               !p.part_materials.empty()||!p.static_part_hierarchies.empty()||
               std::any_of(p.moves.begin(),p.moves.end(),[](const auto& move){return !move.part_scrolls.empty();})))
                return false;
        }
        for(unsigned i=0;i<m.pose_segments.size();++i){
            const auto& s=m.pose_segments[i];
            if(!s.blend){if(s.hold)return false;continue;}
            if(!m.full_body_action||s.blend>255||
               s.start+s.blend>=(i+1<m.pose_segments.size()?m.pose_segments[i+1].start:m.duration))return false;
        }
        if(m.combo_next&&m.combo_next->open>=m.duration)return false;
        if(m.slash_arcs.size()>kBorgBattleSlashArcs)return false;
        for(const auto& a:m.slash_arcs)
            if(!a.joint||a.joint>=32||a.last<a.first||a.last>=m.duration||a.segments<2||a.segments>16||
               !finite(a.opacity,0,1)||a.picture>4095||
               !(a.blend==BorgBattleTrailBlend::Alpha||a.blend==BorgBattleTrailBlend::Additive||
                 a.blend==BorgBattleTrailBlend::Subtract))return false;
        if(!m.pose_segments.empty()&&(m.pose_followup||m.pose_start||m.walk_aim||m.both_blend))return false;
        if(m.aim_lock&&(m.releases.empty()||*m.aim_lock>m.releases.front().frame||m.held_fire||m.melee))return false;
        unsigned prior=0;
        for(const auto& r:m.releases){
            if(r.frame<=prior||r.frame>=m.duration||!borg_battle_release_valid(p,r))return false;
            const auto& primary=p.projectiles[r.projectile];
            if(primary.speed_ramp&&primary.speed_ramp->spatial&&!m.turning_volley)return false;
            if(primary.socket_return_visits()&&(r.count||r.return_pair||!borg_battle_direct_releases(p,m)))return false;
            // Two ordinary direct shots may share a paid marker, but each
            // must opt into its own contact history. This is not a return
            // pair and does not widen the stop-and-hold policy.
            const bool continuing_pair=primary.continue_after_actor_hit&&r.count==1&&r.cost==1&&
                r.followups[0]<p.projectiles.size()&&r.followups[0]!=r.projectile&&
                p.projectiles[r.followups[0]].continue_after_actor_hit&&
                m.context==BorgBattleContext::Grounded&&m.activation==BorgBattleActivation::Press&&
                !m.guard&&!m.release_gate&&!m.charge&&!m.aim_lock;
            if(primary.placement_hp||primary.hits_placements){
                if(r.count||r.return_pair||m.releases.size()!=1||m.hold_cycles||m.guard||m.release_gate||m.aim_lock||m.charge||
                   m.context!=BorgBattleContext::Grounded||m.activation!=BorgBattleActivation::Press||
                   !borg_battle_direct_releases(p,m)||!r.debit_sound.empty())return false;
                placement_released[r.projectile]=true;
                if(primary.placement_terminal_area&&primary.placement_terminal_area->sounds&&
                   (r.cost!=1||++release_sound_count>kBorgReleaseSounds))return false;
            }
            if(borg_has_scoped_actor_contact(primary)){
                if((r.count&&!continuing_pair)||r.return_pair||m.releases.size()!=1||m.hold_cycles||
                   !borg_battle_direct_releases(p,m))return false;
                scoped_contact_released[r.projectile]=true;
            }
            if(primary.size_contact_steps){
                if(r.count||r.return_pair||m.releases.size()!=1||m.hold_cycles||m.guard||m.release_gate||m.charge||
                   m.melee||m.aim_lock||m.context!=BorgBattleContext::Grounded||
                    m.activation!=BorgBattleActivation::Press||borg_battle_has_indirect_contact(m))return false;
                if(primary.size_carrier&&(!r.cost||r.stock==255))return false;
                size_contact_released[r.projectile]=true;
            }
            if(!r.debit_sound.empty()&&(!r.cost||++release_sound_count>kBorgReleaseSounds||
                                       !borg_package_asset_path_valid(r.debit_sound)))return false;
            if(m.release_gate&&p.projectiles[r.projectile].sustained)return false;
            if(r.count>r.followups.size())return false;
            if(r.count&&(!r.cost||p.projectiles[r.projectile].rewind_hit||p.projectiles[r.projectile].sustained))return false;
            for(unsigned i=0;i<r.count;++i){
                const auto extra=r.followups[i];
                if(!borg_battle_emission_valid(p,255,0,extra)||p.projectiles[extra].rewind_hit||p.projectiles[extra].sustained||
                     (borg_has_scoped_actor_contact(p.projectiles[extra])&&!continuing_pair)||p.projectiles[extra].size_contact_steps||
                     p.projectiles[extra].placement_hp||p.projectiles[extra].socket_return_visits()||
                    p.projectiles[extra].hits_placements)
                    return false;
                if(continuing_pair)scoped_contact_released[extra]=true;
                if(p.projectiles[extra].speed_ramp&&p.projectiles[extra].speed_ramp->spatial&&!m.turning_volley)return false;
            }
            if(m.aim_lock&&p.projectiles[r.projectile].guidance)return false;
            if(const auto& shot=p.projectiles[r.projectile];shot.sustained&&
               (m.releases.size()!=1||m.hold_cycles||m.aim_lock||m.melee||shot.lifetime>m.duration-r.frame))return false;
            prior=r.frame;
        }
    }
    for(unsigned i=0;i<p.projectiles.size();++i){
        if(borg_has_scoped_actor_contact(p.projectiles[i])&&!scoped_contact_released[i])return false;
        if(p.projectiles[i].size_contact_steps&&!size_contact_released[i])return false;
        if((p.projectiles[i].placement_hp||p.projectiles[i].hits_placements)&&!placement_released[i])return false;
        if(const auto& shot=p.projectiles[i];shot.rewind_hit&&shot.rewind_hit->fallback!=255){
            const auto& fallback=p.projectiles[shot.rewind_hit->fallback];
            if(fallback.placement_hp||fallback.hits_placements)return false;
        }
    }
    for(const auto& m:p.moves)
        if(gestures[unsigned(m.button)]&&m.activation!=BorgBattleActivation::Tap&&m.activation!=BorgBattleActivation::DoubleTap)
            return false;
    return borg_placement_command_valid(p);
}
// A small executable subset, not the audit sidecars. Releases are ordered
// animation-frame events, each optionally spending before requesting a volley.
// Keep unsupported capabilities out; no interpreted expressions or freeform calls.
inline bool borg_read_gameplay_profile(std::string_view text,BorgGameplayProfile* out,std::string* error){
    using namespace borg_gameplay_detail;
    using borg_package_detail::split_fields;
    unsigned line=1;
    auto fail=[&](std::string_view why){
        if(error)*error="gameplay line "+std::to_string(line)+": "+std::string(why);
        return false;
    };
    if(!out||text.size()>kBorgGameplayBytes||borg_package_detail::line(text)!="GFBORG-GAMEPLAY 1")
        return fail("expected bounded GFBORG-GAMEPLAY 1");
    struct ReleaseRef {unsigned line;std::string move,stock,projectile;u16 frame=0,cost=0;};
    struct EntryStockRef {unsigned line;std::string move,stock;u16 minimum;};
    struct PlacementCooldownRef {unsigned line;std::string move;u16 ticks;};
    struct ReleaseGateRef {unsigned line;std::string move;BorgReleaseAimGate spec;};
    struct VolleyRef {unsigned line;std::string move;BorgTurningVolley spec;};
    struct AdditionalReleaseRef {unsigned line;std::string move,projectile;u16 frame=0;bool legacy=false;};
    struct ReleasePairRef {unsigned line;std::string move;u16 frame=0;};
    struct HitRef {unsigned line;std::string projectile;bool pull=false;u16 amount=0,ticks=0;};
    struct InputRef {unsigned line;std::string move;BorgBattleActivation activation;u16 first=0,second=0;};
    struct MeleeRef {unsigned line;std::string move;BorgBattleMelee shape;};
    struct RangeRef {unsigned line;std::string move;f32 distance;};
    struct HeldFireRef {unsigned line;std::string move,stock,projectile;BorgBattleHeldFire spec;};
    struct BlastRef {unsigned line;std::string projectile;BorgBattleBlast spec;};
    struct ActorContactRef {unsigned line;std::string projectile;bool continuing;u8 return_visits;};
    struct SizeContactRef {unsigned line;std::string projectile;s8 steps;};
    struct SizeCarrierRef {unsigned line;std::string projectile;BorgSizeCarrier spec;};
    struct SizeRecipientEffectRef {unsigned line;std::string projectile;BorgSizeRecipientEffect spec;};
    struct DetonationRef {unsigned line;std::string move,projectile;u16 frame=0;bool landed_only=false;};
    struct ReturnRef {unsigned line;std::string projectile;BorgProjectileReturn reason;};
    struct GuardRef {unsigned line;std::string move;BorgBattleGuard spec;};
    struct EmitterRef {unsigned line;std::string watches,projectile;BorgBattleEmitter spec;};
    struct DeployRef {unsigned line;std::string move,emitter;u16 frame=0;};
    struct AnchorRef {unsigned line;std::string move,set,stock;BorgBattleAnchorMarker marker;};
    struct AnchorOffsetRef {unsigned line;std::string move;u16 frame;f32 forward,height;};
    struct AnchorFenceRef {unsigned line;std::string set;BorgAnchorFence spec;};
    struct RewindHitRef {unsigned line;std::string projectile,set;u8 speed;};
    struct StageAnchorRef {unsigned line;std::string projectile,set;};
    struct AnchorFallbackRef {unsigned line;std::string projectile,fallback;};
    struct SocketRef {unsigned line;std::string projectile;BorgBattleSocket spec;};
    struct LookRef {unsigned line;std::string projectile;BorgProjectileLook spec;};
    struct RecordLookRef {unsigned line;std::string projectile;BorgProjectileRecordLook spec;};
    struct TeamMaterialRef {unsigned line;std::string projectile;std::array<u16,2> times;};
    struct RecordTrailRef {unsigned line;std::string projectile;BorgProjectileRecordTrail spec;};
    struct ImpactRecordRef {unsigned line;std::string projectile;BorgImpactRecord spec;};
    struct ImpactRecordGrowthRef {unsigned line;std::string projectile;u16 end;};
    struct ImpactSoundRef {unsigned line;std::string projectile;BorgImpactSound spec;};
    struct PoseStartRef {unsigned line;std::string move;u16 frame;};
    struct WalkAimRef {unsigned line;std::string move;BorgWalkAimPose spec;};
    struct ThrowAimRef {unsigned line;std::string move;BorgThrowAim spec;};
    struct ContactPowerRef {unsigned line;std::string move;u16 base;};
    struct ContactTierRef {unsigned line;std::string move;BorgContactTier tier;};
    struct ContactTierWearRef {unsigned line;std::string move;u8 wear;};
    struct ContactSoundRef {unsigned line;std::string move;u8 band;BorgContactSound sound;};
    struct ContactImpactRef {unsigned line;std::string move;u8 team;BorgContactImpactLayer spec;};
    struct ContactPoseHoldRef {unsigned line;std::string move;BorgContactPoseHold spec;};
    struct PoseFollowupRef {unsigned line;std::string move;BorgBattlePoseFollowup spec;};
    struct PoseSegmentRef {unsigned line;std::string move;BorgBattlePoseSegment spec;};
    struct ExtraMeleeRef {unsigned line;std::string move;BorgBattleMelee shape;};
    struct ComboNextRef {unsigned line;std::string move,next;u16 open=0;bool requires_hit=false;};
    struct MoveDriveRef {unsigned line;std::string move;BorgBattleMoveDrive spec;};
    struct SlashArcRef {unsigned line;std::string move;BorgBattleSlashArc spec;};
    struct SustainedRef {unsigned line;std::string projectile;BorgSustainedBeam spec;};
    struct BeamSweepRef {unsigned line;std::string projectile;BorgBeamSweep spec;};
    struct ProximityRef {unsigned line;std::string projectile;BorgBombProximity spec;};
    struct AttractionRef {unsigned line;std::string projectile;BorgBombAttraction spec;};
    struct FuseTailRef {unsigned line;std::string projectile;u16 ticks;};
    struct BlastChildrenRef {unsigned line;std::string projectile,child;};
    struct FlightChildrenRef {unsigned line;std::string projectile,child;BorgFlightChildren spec;};
    struct ImpactChildrenRef {unsigned line;std::string projectile,child;BorgImpactChildren spec;};
    struct ImpactTrailRef {unsigned line;std::string projectile;BorgImpactTrail spec;};
    struct ImpactHazardRef {unsigned line;std::string projectile;BorgImpactHazard spec;};
    struct ImpactAreaRef {unsigned line;std::string projectile;BorgImpactArea spec;};
    struct ImpactTimingRef {unsigned line;std::string projectile;u16 trail=0,hazard=0,query=0;};
    struct SmokeRef {unsigned line;std::string projectile;BorgSmoke spec;};
    struct InkRef {unsigned line;std::string projectile;BorgInkOverlay spec;};
    struct AccuracyRef {unsigned line;std::string projectile;BorgBlastAccuracy spec;};
    struct PowerFieldRef {unsigned line;std::string move;BorgPowerField spec;};
    struct SlowFieldRef {unsigned line;std::string move;BorgSlowField spec;};
    struct FieldRef {unsigned line;std::string move;BorgField spec;};
    struct FieldEffectRef {unsigned line;std::string move;BorgFieldEffect spec;};
    struct FieldShotPullRef {unsigned line;std::string move;BorgFieldShotPull spec;};
    struct FieldDriftRef {unsigned line;std::string move;BorgFieldDrift spec;};
    struct FieldSlotRef {unsigned line;std::string move;BorgFieldSlot spec;};
    struct FieldActorPullRef {unsigned line;std::string move;BorgFieldActorPull spec;};
    struct FieldPullPointRef {unsigned line;std::string move;BorgFieldPullPoint spec;};
    struct FieldCoreDamageRef {unsigned line;std::string move;BorgFieldCoreDamage spec;};
    struct FieldDebitRef {unsigned line;std::string move;BorgFieldDebit spec;};
    struct MoveChargeRef {unsigned line;std::string move;BorgMoveCharge spec;};
    struct ReactionModeRef {unsigned line;std::string move;u8 mode;};
    struct ReactionOffsetRef {unsigned line;std::string move;s8 yaw,pitch;};
    struct FreeReleaseRef {unsigned line;std::string move;};
    struct FieldTextureRef {unsigned line;std::string move,path;};
    struct FieldSocketRef {unsigned line;std::string move;BorgBattleSocket socket;};
    struct ProjectileAnimationRef {unsigned line;std::string projectile;BorgProjectileAnimation spec;};
    struct PartSpinRef {unsigned line;std::string move;BorgBattlePartSpin spec;};
    struct PartMotionRef {unsigned line;std::string move;BorgBattlePartMotion spec;};
    struct PartScrollRef {unsigned line;std::string move;BorgBattlePartScroll spec;};
    struct PartSwapRef {unsigned line;std::string move,slot;BorgBattlePartSwap spec;std::string stock;};
    struct PartPoseRef {unsigned line;std::string move,slot;BorgBattlePartPose spec;};
    struct PartTurnRef {unsigned line;std::string slot;std::array<u16,3> step;};
    struct PartBasisRef {unsigned line;std::string slot;BorgPartBasis basis;};
    struct MountSpinRef {unsigned line;std::string slot;BorgBattlePartSpin spec;};
    struct PartBoneRef {unsigned line;std::string move,slot;u8 bone;};
    struct GuidanceRef {unsigned line;std::string projectile;BorgBattleGuidance spec;};
    struct SpeedRampRef {unsigned line;std::string projectile;BorgProjectileSpeedRamp spec;};
    struct BallisticAimRef {unsigned line;std::string projectile;f32 pitch_cap;};
    struct GravityRefitRef {unsigned line;std::string projectile;BorgProjectileGravityRefit spec;};
    std::vector<ReleaseRef> refs;
    std::vector<EntryStockRef> entry_stocks;
    std::vector<PlacementCooldownRef> placement_cooldowns;
    std::vector<ReleaseGateRef> release_gates;
    std::vector<VolleyRef> volleys;
    std::vector<std::pair<unsigned,std::string>> add_on_debit_stocks;
    std::vector<AdditionalReleaseRef> additional_releases;
    std::vector<ReleasePairRef> release_pairs;
    std::vector<HitRef> hits;
    std::vector<InputRef> inputs;
    std::vector<MeleeRef> melee;
    std::vector<RangeRef> ranges;
    std::vector<HeldFireRef> held_fire;
    std::vector<BlastRef> blasts;
    std::vector<ActorContactRef> passes;
    std::vector<SizeContactRef> size_contacts;
    std::vector<SizeCarrierRef> size_carriers;
    std::vector<SizeRecipientEffectRef> size_recipient_effects;
    std::vector<SpeedRampRef> speed_ramps;
    std::vector<BallisticAimRef> ballistic_aims;
    std::vector<GravityRefitRef> gravity_refits;
    std::vector<DetonationRef> detonations;
    std::vector<std::pair<unsigned,std::string>> first_detonations;
    std::vector<ReturnRef> returns;
    struct PlacementRef {unsigned line;std::string projectile;u16 hp;};
    std::vector<PlacementRef> placements;
    struct PlacementLaunchRef {unsigned line;std::string projectile;BorgBattlePlacementLaunch spec;bool even;};
    std::vector<PlacementLaunchRef> placement_launches;
    struct PlacementFlightRef {unsigned line;std::string projectile;BorgPlacementFlight spec;};
    std::vector<PlacementFlightRef> placement_flights;
    struct PlacementShapeRef {unsigned line;std::string projectile;f32 threshold;};
    std::vector<PlacementShapeRef> placement_shapes;
    struct PlacementCommandRef {unsigned line;std::string stock,projectile;};
    std::optional<PlacementCommandRef> placement_command;
    struct PlacementAreaRef {unsigned line;std::string projectile;BorgPlacementTerminalArea spec;};
    std::vector<PlacementAreaRef> placement_areas;
    struct PlacementSoundRef {unsigned line;std::string projectile;BorgPlacementSounds paths;};
    std::optional<PlacementSoundRef> placement_sounds;
    struct PlacementAreaTailRef {unsigned line;std::string projectile;u16 delay;};
    std::vector<PlacementAreaTailRef> placement_area_tails;
    struct PlacementAreaHitRef {unsigned line;std::string projectile;u16 damage;};
    std::vector<PlacementAreaHitRef> placement_area_hits;
    struct PlacementAreaFriendlyRef {unsigned line;std::string projectile;BorgPlacementAreaFriendly friendly;};
    std::vector<PlacementAreaFriendlyRef> placement_area_friendly;
    struct PlacementAreaBodyRef {unsigned line;std::string projectile;};
    std::vector<PlacementAreaBodyRef> placement_area_bodies;
    struct PlacementAreaAmountRef {unsigned line;std::string projectile;BorgPlacementAreaAmount amount;};
    std::vector<PlacementAreaAmountRef> placement_area_amounts;
    struct PlacementAreaReactionRef {unsigned line;std::string projectile;BorgPlacementAreaReaction spec;};
    std::vector<PlacementAreaReactionRef> placement_area_reactions;
    struct PlacementAreaPoseRef {unsigned line;std::string projectile;u8 ticks;};
    std::vector<PlacementAreaPoseRef> placement_area_reaction_poses;
    std::vector<GuardRef> guards;
    std::vector<EmitterRef> emitters;
    std::vector<DeployRef> deployments;
    std::vector<AnchorRef> anchors;
    std::vector<AnchorOffsetRef> anchor_offsets;
    std::vector<AnchorFenceRef> anchor_fences;
    std::vector<std::pair<unsigned,std::string>> anchor_returns;
    std::vector<std::pair<std::string,u8>> fence_recoils;
    std::vector<RewindHitRef> rewind_hits;
    std::vector<StageAnchorRef> stage_anchors;
    std::vector<AnchorFallbackRef> anchor_fallbacks;
    std::vector<SocketRef> sockets;
    struct LaunchSoundRef {unsigned line;std::string projectile,path;};
    std::vector<LaunchSoundRef> launch_sounds;
    std::vector<std::pair<unsigned,std::pair<std::string,std::string>>> action_sounds; // line, (move, path)
    struct ReleaseSoundRef {unsigned line;std::string move,path;u16 frame;};
    std::vector<ReleaseSoundRef> release_sounds;
    std::vector<std::pair<unsigned,std::string>> body_launches;
    std::vector<std::pair<unsigned,std::string>> bone_launches;
    std::vector<LookRef> looks;
    std::vector<RecordLookRef> record_looks;
    std::vector<TeamMaterialRef> team_materials;
    std::vector<RecordTrailRef> record_trails;
    std::vector<ImpactRecordRef> impact_records;
    std::vector<ImpactRecordGrowthRef> impact_record_growth;
    std::vector<ImpactSoundRef> impact_sounds;
    std::vector<PoseStartRef> starts;
    std::vector<PoseStartRef> both_blends;
    std::vector<WalkAimRef> walk_aims;
    std::vector<ThrowAimRef> throw_aims;
    std::vector<ContactPowerRef> contact_powers;
    std::vector<std::pair<unsigned,std::string>> contact_minimum_hp;
    std::vector<ContactTierRef> contact_tiers;
    std::vector<ContactTierWearRef> contact_tier_reset_wear;
    std::vector<ContactSoundRef> contact_sounds;
    std::vector<ContactImpactRef> contact_impacts;
    std::vector<ContactPoseHoldRef> contact_pose_holds;
    std::vector<std::pair<unsigned,std::string>> damage_credit_ladder_moves;
    std::vector<PoseFollowupRef> pose_followups;
    std::vector<PoseSegmentRef> pose_segments;
    std::vector<ExtraMeleeRef> extra_melees;
    struct SwingRef {unsigned line;std::string move;u16 first;BorgSwingVolume volume;};
    std::vector<SwingRef> swings;
    std::vector<std::pair<unsigned,std::string>> full_body_actions;
    std::vector<std::tuple<unsigned,std::string,BorgShotAim>> shot_aims;
    std::vector<std::tuple<unsigned,std::string,BorgShotPhases>> shot_phases;
    std::vector<std::tuple<unsigned,std::string,BorgShotTravel>> shot_travel;
    std::vector<std::tuple<unsigned,std::string,f32>> shot_trails;
    std::vector<std::tuple<unsigned,std::string,BorgStrikeSlide>> slides;
    std::vector<std::tuple<unsigned,std::string,BorgAirStrike>> air_strikes;
    std::vector<std::tuple<unsigned,std::string,u8,u16,BorgAreaVisualKey>> ring_keys;
    std::vector<std::tuple<unsigned,std::string,BorgDrivenStrike,bool>> driven_strikes;
    std::vector<std::tuple<unsigned,std::string,BorgStepStrike>> step_strikes;
    std::vector<std::tuple<unsigned,std::string,BorgRush>> rushes;
    std::vector<std::tuple<unsigned,std::string,BorgRushAim>> rush_aims;
    std::vector<std::tuple<unsigned,std::string,BorgRushRest>> rush_tails;
    std::vector<std::tuple<unsigned,std::string,BorgRushFlash>> rush_flashes;
    std::vector<std::tuple<unsigned,std::string,BorgDuelCamera>> rush_cameras;
    std::vector<std::pair<unsigned,std::string>> rush_pulses;
    std::vector<std::pair<unsigned,std::string>> rush_passes;
    std::vector<std::tuple<unsigned,std::string,BorgAttachedSwing>> attached_swings;
    std::vector<ComboNextRef> combo_nexts;
    std::vector<std::tuple<unsigned,std::string,f32>> move_drive_shares;
    std::vector<std::tuple<unsigned,std::string,BorgBattleMoveApproach>> move_approaches;
    std::vector<std::pair<unsigned,std::string>> chain_only;
    std::vector<MoveDriveRef> move_drives;
    std::vector<SlashArcRef> slash_arcs;
    std::vector<std::pair<unsigned,std::string>> pose_loop_windows;
    std::vector<PoseStartRef> aim_locks;
    std::vector<SustainedRef> sustained;
    std::vector<BeamSweepRef> beam_sweeps;
    std::vector<ProximityRef> proximities;
    std::vector<AttractionRef> attractions;
    std::vector<FuseTailRef> fuse_tails;
    std::vector<BlastChildrenRef> blast_children;
    std::vector<FlightChildrenRef> flight_children;
    std::vector<ImpactChildrenRef> impact_children;
    std::vector<ImpactTrailRef> impact_trails;
    std::vector<ImpactHazardRef> impact_hazards;
    std::vector<ImpactAreaRef> impact_areas;
    std::vector<LaunchSoundRef> impact_area_sounds;
    std::vector<std::pair<unsigned,std::string>> impact_area_shapes;
    struct AreaKeyRef {unsigned line;std::string projectile;u16 record;bool material_zero;BorgAreaVisualKey key;};
    std::vector<AreaKeyRef> area_keys;
    std::vector<ImpactTimingRef> impact_timings;
    std::vector<std::pair<unsigned,std::string>> impact_world_space;
    std::vector<SmokeRef> smoke;
    std::vector<InkRef> ink;
    std::vector<AccuracyRef> accuracy;
    std::vector<std::pair<unsigned,std::string>> accuracy_sensitive;
    std::vector<PowerFieldRef> power_fields;
    std::vector<SlowFieldRef> slow_fields;
    std::vector<FieldRef> fields;
    std::vector<FieldEffectRef> field_effects;
    std::vector<FieldShotPullRef> field_shot_pulls;
    std::vector<FieldDriftRef> field_drifts;
    std::vector<FieldSlotRef> field_slots;
    std::vector<FieldActorPullRef> field_actor_pulls;
    std::vector<FieldPullPointRef> field_pull_points;
    std::vector<std::pair<unsigned,std::string>> field_repulsions;
    std::vector<FieldCoreDamageRef> field_core_damage;
    std::vector<FieldDebitRef> field_debit;
    std::vector<MoveChargeRef> move_charge;
    std::vector<ReactionModeRef> reaction_mode;
    std::vector<std::pair<unsigned,std::string>> reaction_roots;
    std::vector<ReactionOffsetRef> reaction_offsets;
    std::vector<FreeReleaseRef> free_release;
    std::vector<FieldTextureRef> field_textures;
    std::vector<FieldSocketRef> field_sockets;
    std::vector<std::pair<unsigned,std::string>> field_follows;
    std::vector<ProjectileAnimationRef> animations;
    std::vector<PartSpinRef> spins;
    std::vector<PartMotionRef> part_motions;
    std::vector<PartScrollRef> scrolls;
    std::vector<PartSwapRef> swaps;
    std::vector<PartPoseRef> part_poses;
    struct PlacementPartRef {unsigned line;std::string slot;BorgPlacementPart rule;};
    std::vector<PlacementPartRef> placement_parts;
    std::vector<PartTurnRef> part_turns;
    struct TurnStartRef {unsigned line;std::string slot;std::array<s16,3> start;};
    std::vector<TurnStartRef> turn_starts;
    std::vector<PartBasisRef> part_bases;
    std::vector<MountSpinRef> mount_spins;
    std::vector<PartBoneRef> part_bones;
    std::vector<GuidanceRef> guidance;
    std::vector<std::tuple<unsigned,std::string,BorgAreaReceiver>> flight_capsules;
    std::vector<std::tuple<unsigned,std::string,u8>> socket_returns;
    BorgGameplayProfile next;bool has_movement=false;
    unsigned locomotion=0;
    const auto field_scope=[](std::string_view text,BorgFieldScope* out){
        constexpr std::array<std::string_view,4> scopes{"all","enemies","allies","source"};
        const auto it=std::find(scopes.begin(),scopes.end(),text);
        if(it==scopes.end())return false;
        *out=BorgFieldScope(it-scopes.begin());return true;
    };
    const auto impact_pattern=[&](const auto& a,BorgImpactPattern& spec){
        if(a[1]!="actor"&&a[1]!="floor"&&a[1]!="stage")return false;
        spec.lane=a[1]=="actor"?BorgImpactLane::Actor:a[1]=="floor"?BorgImpactLane::Floor:BorgImpactLane::Stage;
        return number(a[2],1,32,&spec.count)&&number(a[3],1,30,&spec.interval)&&
               number(a[4],0,1200,&spec.radius)&&number(a[5],0,80,&spec.advance)&&
               scalar(a[6],-180,180,&spec.degrees)&&number(a[7],1,8,&spec.arms);
    };
    while(!text.empty()){
        ++line;const auto row=borg_package_detail::line(text);
        if(row.empty()||row.starts_with('#'))continue;
        const auto eq=row.find('=');
        if(eq==row.npos)return fail("expected key=value");
        const auto key=row.substr(0,eq),value=row.substr(eq+1);
        if(key=="variant"||key=="rig-prefix"||key=="pose-profile"){
            auto& dest=key=="variant"?next.variant:key=="rig-prefix"?next.rig_prefix:next.pose_profile;
            if(!dest.empty()||!(key=="variant"?id(value):borg_package_asset_path_valid(value)))return fail("invalid or duplicate identity/rig field");
            dest=value;
        }else if(key=="body-motion"){
            if(next.static_body()||(value!="static-cruise"&&value!="static-grounded"))return fail("invalid or duplicate static body policy");
            next.static_cruise_body=value=="static-cruise";next.static_grounded_body=value=="static-grounded";
        }else if(key=="idle-loop"){
            if(next.idle_authored_loop||value!="authored-bit")return fail("invalid or duplicate idle loop policy");
            next.idle_authored_loop=true;
        }else if(key=="idle-wrap"){
            if(next.idle_wrap_end_exclusive||value!="end-exclusive")return fail("invalid or duplicate idle wrap policy");
            next.idle_wrap_end_exclusive=true;
        }else if(key=="ground-drop-limit"){
            f32 limit=0;
            if(next.ground_drop_limit||!scalar(value,0,300,&limit))return fail("invalid or duplicate ground drop limit");
            next.ground_drop_limit=limit;
        }else if(key=="scaled-ground-drop-limit"){
            f32 coefficient=0;std::array<std::string_view,2> a;
            if(next.scaled_ground_drop_limit||!split_fields(value,&a)||a[0]!="entering-scale-v1"||
               !scalar(a[1],0,300,&coefficient))return fail("invalid or duplicate scaled ground drop limit");
            next.scaled_ground_drop_limit=coefficient;
        }else if(key=="size-receiver"){
            std::array<std::string_view,5> a;std::array<u16,3> indices;
            if(next.size_receiver||!split_fields(value,&a)||!number(a[0],0,31,&indices[0])||
               !number(a[1],indices[0],31,&indices[1])||!number(a[2],indices[1],31,&indices[2])||
               (a[3]!="none"&&a[3]!="grow"&&a[3]!="shrink"&&a[3]!="both"))
                return fail("invalid or duplicate size receiver");
            BorgSizeProfile spec;
            spec.minimum=u8(indices[0]);spec.base=u8(indices[1]);spec.maximum=u8(indices[2]);
            spec.exclude_growth=a[3]=="grow"||a[3]=="both";
            spec.exclude_shrink=a[3]=="shrink"||a[3]=="both";
            auto rest=a[4];
            for(unsigned i=spec.minimum;i<=spec.maximum;++i){
                const auto separator=rest.find(',');
                if((separator==rest.npos)!=(i==spec.maximum)||!scalar(rest.substr(0,separator),.05f,16,&spec.scales[i]))
                    return fail("size receiver needs exactly one scale per lookup index");
                if(i<spec.maximum)rest.remove_prefix(separator+1);
            }
            next.size_receiver=spec;
        }else if(key=="area-reaction-heading"){
            std::array<std::string_view,3> a;
            BorgAreaReactionHeading spec;
            if(next.area_reaction_heading||!split_fields(value,&a)||a[0]!="sector-turn-v1"||
               !number(a[1],1,600,&spec.duration)||!scalar(a[2],0,2,&spec.pose_rate))
                return fail("invalid or duplicate area reaction heading");
            next.area_reaction_heading=spec;
        }else if(key=="area-reaction-landing"){
            std::array<std::string_view,7> a;
            std::array<u16,3> bones;
            BorgAreaReactionLanding spec;
            if(next.area_reaction_landing||!split_fields(value,&a)||a[0]!="flat-pose-v1"||
               !number(a[1],2,31,&bones[0])||!number(a[2],2,31,&bones[1])||!number(a[3],2,31,&bones[2])||
               !scalar(a[4],0,300,&spec.centre_allowance)||!scalar(a[5],0,300,&spec.foot_clearance)||
               !scalar(a[6],0,1,&spec.weight))return fail("invalid or duplicate area reaction landing");
            spec.body_probe=u8(bones[0]);spec.feet={u8(bones[1]),u8(bones[2])};
            next.area_reaction_landing=spec;
        }else if(key=="area-reaction-recovery"){
            std::array<std::string_view,12> a;
            BorgAreaReactionRecovery spec;
            if(next.area_reaction_recovery||!split_fields(value,&a)||a[0]!="flat-program-v1")
                return fail("invalid or duplicate area reaction recovery");
            for(unsigned i=0;i<spec.windows.size();++i){
                auto& w=spec.windows[i];
                if(!clip(a[1+3*i],&w.clip)||!number(a[2+3*i],0,600,&w.first)||!number(a[3+3*i],0,600,&w.last))
                    return fail("invalid area reaction recovery clip window");
            }
            if(!number(a[10],0,600,&spec.idle_frame)||!number(a[11],0,600,&spec.ground_frame)||
               !borg_area_reaction_recovery_valid(spec))return fail("invalid area reaction recovery pose markers");
            next.area_reaction_recovery=spec;
        }else if(key=="idle-joint-translation-scale"){
            std::array<std::string_view,3> a;
            BorgIdleJointTranslationScale scale;
            u16 joint=0;
            if(next.idle_joint_translation_scale||!split_fields(value,&a)||!clip(a[0],&scale.clip)||
               !number(a[1],1,31,&joint)||!scalar(a[2],.25f,2.f,&scale.factor))
                return fail("invalid or duplicate idle joint translation scale");
            scale.joint=u8(joint);
            next.idle_joint_translation_scale=scale;
        }else if(key=="pose-look-tail"){
            std::array<std::string_view,11> a;
            BattlePoseLookSpec spec;u16 joint=0,reference=0;
            if(next.pose_look||!split_fields(value,&a)||a[0]!="carry-v1"||
               !number(a[1],2,31,&joint)||!number(a[2],2,31,&reference))return fail("invalid or duplicate pose look tail");
            spec.joint=u8(joint);spec.reference=u8(reference);
            for(unsigned i=0;i<spec.row.size();++i)
                if(!signed_half(a[3+i],&spec.row[i]))return fail("invalid pose look angle row");
            if(!battle_pose_look_valid(spec))return fail("invalid pose look limits or joints");
            next.pose_look=spec;
        }else if(key=="pose-look-anchor"){
            u16 index=0;
            if(next.pose_look_anchor||!number(value,0,kBorgAreaReceivers-1,&index))return fail("invalid or duplicate pose look anchor");
            next.pose_look_anchor=u8(index);
        }else if(key=="pose-look-tail-reset"){
            if(next.pose_look_recovery_tail_reset||value!="area-recovery-v1")
                return fail("invalid or duplicate pose look tail reset");
            next.pose_look_recovery_tail_reset=true;
        }else if(key=="ground-pose-reaction"){
            std::array<std::string_view,2> a;
            f32 factor=0;
            if(next.ground_pose_reaction_damping||!split_fields(value,&a)||a[0]!="damped-y-v1"||
               !scalar(a[1],0,1,&factor))return fail("invalid or duplicate ground pose reaction damping");
            next.ground_pose_reaction_damping=factor;
        }else if(key=="ground-pose-recovery"){
            if(next.ground_pose_recovery_clip_exclusive||value!="clip-exclusive-v1")
                return fail("invalid or duplicate ground pose recovery policy");
            next.ground_pose_recovery_clip_exclusive=true;
        }else if(key=="ground-pose"){
            std::array<std::string_view,4> a;
            BorgGroundPose spec;
            if(next.ground_pose||!split_fields(value,&a)||a[0]!="flat-legs-v1"||
               !scalar(a[1],0,300,&spec.clearance)||!scalar(a[2],.01f,300,&spec.max_drop)||
               !scalar(a[3],0,300,&spec.query_band))return fail("invalid or duplicate ground pose");
            next.ground_pose=spec;
        }else if(key=="ground-leg"){
            std::array<std::string_view,8> a;
            std::array<u16,3> bones;
            if(next.ground_legs.size()>=kBorgGroundPoseLegs||!split_fields(value,&a))
                return fail("invalid ground leg row or extent");
            for(unsigned i=0;i<bones.size();++i)if(!number(a[i],2,31,&bones[i]))return fail("invalid ground leg bone");
            BorgGroundPoseLeg leg{u8(bones[0]),u8(bones[1]),u8(bones[2])};
            const std::array<s8*,5> axes{&leg.primary,&leg.hint,&leg.bend,&leg.foot_primary,&leg.foot_hint};
            for(unsigned i=0;i<axes.size();++i){
                const auto word=a[i+3];int axis=0;
                const auto r=std::from_chars(word.data(),word.data()+word.size(),axis);
                if(r.ec!=std::errc{}||r.ptr!=word.data()+word.size()||!axis||axis< -3||axis>3)
                    return fail("invalid signed ground leg axis");
                *axes[i]=s8(axis);
            }
            if(!borg_ground_pose_leg_valid(leg))return fail("invalid ground leg chain or axes");
            next.ground_legs.push_back(leg);
        }else if(key=="walk-loop"){
            if(next.walk_authored_loop||value!="authored-bit")return fail("invalid or duplicate walk loop policy");
            next.walk_authored_loop=true;
        }else if(key=="body-record"){
            if(next.record_zero_body||value!="0")return fail("only explicit record-zero body binding is supported");
            next.record_zero_body=true;
        }else if(key=="body-material"){
            if(next.body_immutable_highlight||next.body_diffuse_overwrite_pair)
                return fail("invalid or duplicate body material policy");
            if(value=="immutable-highlight")next.body_immutable_highlight=true;
            else if(value=="diffuse-overwrite-pair")next.body_diffuse_overwrite_pair=true;
            else return fail("invalid or duplicate body material policy");
        }else if(key=="animated-translation-percent"){
            u16 percent=0;
            if(next.animated_translation_percent!=100||!number(value,25,200,&percent)||percent==100)
                return fail("invalid or duplicate animated translation scale");
            next.animated_translation_percent=percent;
        }else if(key=="zero-reflection"){
            std::array<std::string_view,2> fields;
            BorgZeroReflection policy;
            if(next.zero_reflections.size()>=kBorgZeroReflectionMeshes||!split_fields(value,&fields)||!number(fields[1],1,64,&policy.count))
                return fail("invalid zero-reflection policy or extent");
            const auto offset=fields[0];const auto parsed=std::from_chars(offset.data(),offset.data()+offset.size(),policy.pobj,16);
            if(parsed.ec!=std::errc{}||parsed.ptr!=offset.data()+offset.size()||!borg_zero_reflection_valid(policy))
                return fail("invalid zero-reflection PObj offset");
            next.zero_reflections.push_back(policy);
        }else if(key=="body-mount"){
            std::array<std::string_view,5> fields;
            u16 record=0,bone=0;
            if(next.body_mounts.size()>=kCharacterPreviewMounts||!split_fields(value,&fields)||
               !number(fields[0],1,31,&record)||!number(fields[1],0,31,&bone))
                return fail("invalid body mount");
            CharacterPreviewMount mount{u8(record),u8(bone)};
            for(unsigned i=0;i<3;++i){
                const auto field=fields[i+2];s32 offset=0;
                const auto parsed=std::from_chars(field.data(),field.data()+field.size(),offset);
                if(parsed.ec!=std::errc{}||parsed.ptr!=field.data()+field.size()||offset< -4096||offset>4096)
                    return fail("invalid body mount offset");
                mount.offset[i]=s16(offset);
            }
            next.body_mounts.push_back(mount);
        }else if(key=="trailing-chain"){
            BorgTrailingChainSpec spec;
            if(next.trailing_chain)return fail("duplicate trailing-chain");
            auto bones=value;
            while(true){
                const auto separator=bones.find('|');
                u16 bone=0;
                if(spec.count==spec.bones.size()||!number(bones.substr(0,separator),1,31,&bone))
                    return fail("invalid trailing-chain bone");
                spec.bones[spec.count++]=u8(bone);
                if(separator==std::string_view::npos)break;
                bones.remove_prefix(separator+1);
            }
            if(!borg_trailing_chain_valid(spec))return fail("trailing-chain needs three to eight distinct bones");
            next.trailing_chain=spec;
        }else if(key=="health"){
            if(next.health||!number(value,1,10000,&next.health))return fail("invalid or duplicate health");
        }else if(key=="ko-force-cost"){
            u16 cost=0;
            if(next.ko_force_cost||!number(value,1,kBattleKoForceLimit,&cost))return fail("invalid or duplicate KO Force cost");
            next.ko_force_cost=cost;
        }else if(key=="beam-recovery"){
            if(next.beam_recovery||!number(value,1,120,&next.beam_recovery))return fail("invalid or duplicate beam recovery");
        }else if(key=="powered-flight"){
            std::array<std::string_view,2> a;
            if(next.flight_ticks||!split_fields(value,&a)||!scalar(a[0],2,16,&next.flight_lift)||
               !number(a[1],1,120,&next.flight_ticks))return fail("invalid or duplicate powered-flight policy");
        }else if(key=="fly-toggle"){
            std::array<std::string_view,7> a;
            BorgFlyToggle fly;
            u16 windup=0,recovery=0;
            if(next.fly_toggle||!split_fields(value,&a)||!number(a[0],1,10000,&fly.capacity)||
               !number(a[1],1,fly.capacity,&fly.refill)||!number(a[2],1,fly.capacity,&fly.handoff)||
               !number(a[3],1,fly.capacity,&fly.burn)||!number(a[4],1,60,&windup)||
               !number(a[5],1,120,&recovery)||!scalar(a[6],.5f,8.f,&fly.lift))
                return fail("invalid or duplicate Fly toggle policy");
            fly.windup=u8(windup);fly.recovery=u8(recovery);next.fly_toggle=fly;
        }else if(key=="air-jump-points"){
            u16 count=0;
            if(next.air_jump_points||!number(value,1,8,&count))return fail("invalid or duplicate air-jump count");
            next.air_jump_points=u8(count);
        }else if(key=="air-dash-point"){
            if(next.air_dash_seeds_point||value!="seed-if-zero")return fail("invalid or duplicate air-dash point policy");
            next.air_dash_seeds_point=true;
        }else if(key=="air-point-reset"){
            if(next.air_points_reset_next_grounded||value!="next-grounded-update")
                return fail("invalid or duplicate air-point reset policy");
            next.air_points_reset_next_grounded=true;
        }else if(key=="pose-ground-offset"){
            if(!scalar(value,-1000.f,1000.f,&next.pose_ground_offset))
                return fail("invalid pose-ground offset");
        }else if(key=="air-action-budget"){
            u16 count=0;
            if(next.air_action_budget||!number(value,1,8,&count))return fail("invalid or duplicate air-action budget");
            next.air_action_budget=u8(count);
        }else if(key=="damage-factors"){
            std::array<std::string_view,4> a;
            if(next.damage_factors_declared||!split_fields(value,&a))return fail("invalid or duplicate damage factors");
            for(unsigned i=0;i<4;++i)
                if(!scalar(a[i],.01f,4.f,&next.damage_factors[i]))return fail("invalid damage factor");
            next.damage_factors_declared=true;
        }else if(key=="damage-model"){
            u16 declared=0;
            if(next.damage_model_declared||!number(value,0,65535,&declared))
                return fail("invalid or duplicate damage-model id");
            next.damage_model=declared;next.damage_model_declared=true;
        }else if(key=="damage-kind"){
            u16 declared=0;
            if(next.damage_kind_declared||!number(value,0,255,&declared))
                return fail("invalid or duplicate damage-kind");
            next.damage_kind=u8(declared);next.damage_kind_declared=true;
        }else if(key=="damage-attack-key"){
            u16 declared=0;
            if(next.damage_attack_key_declared||!number(value,0,65535,&declared))
                return fail("invalid or duplicate damage-attack-key");
            next.damage_attack_key=declared;next.damage_attack_key_declared=true;
        }else if(key=="damage-mask"){
            u16 declared=0;
            if(next.damage_target_mask_declared||!number(value,0,65535,&declared))
                return fail("invalid or duplicate damage-mask");
            next.damage_target_mask=declared;next.damage_target_mask_declared=true;
        }else if(key=="damage-immunity"){
            u16 key_value=0;
            if(next.damage_immunity.size()>=48||!number(value,0,65535,&key_value))
                return fail("invalid or full damage-immunity list");
            for(u16 existing:next.damage_immunity)
                if(existing==key_value)return fail("duplicate damage-immunity key");
            next.damage_immunity.push_back(key_value);
        }else if(key=="damage-vs"){
            std::array<std::string_view,5> a;
            u16 model=0;
            if(next.damage_rows.size()>=16||!split_fields(value,&a)||
               !number(a[0],0,65535,&model))return fail("invalid damage-vs row");
            for(const auto& row:next.damage_rows)if(row.model==model)return fail("duplicate damage-vs model");
            BorgGameplayProfile::DamageRow row;row.model=model;
            for(unsigned i=0;i<4;++i)
                if(!scalar(a[1+i],.01f,4.f,&row.factors[i]))return fail("invalid damage-vs factor");
            next.damage_rows.push_back(row);
        }else if(key=="damage-credit"||key=="damage-receive"){
            std::array<std::string_view,3> a;u16 team=0;
            auto& rows=key=="damage-credit"?next.damage_credit:next.damage_receive;
            if(!split_fields(value,&a)||!number(a[0],0,1,&team)||(rows.declared&(1u<<team)))
                return fail("invalid or duplicate damage role team");
            for(unsigned i=0;i<2;++i)
                if(!scalar(a[i+1],.01f,4.f,&rows.sides[team][i]))return fail("invalid damage role factor");
            rows.declared|=u8(1u<<team);
        }else if(key=="damage-receive-hp"||key=="damage-receive-force"||
                 key=="damage-credit-hp"||key=="damage-credit-force"){
            std::array<std::string_view,kBorgDamageLadderCells+1> a;u16 team=0;
            auto& ladder=key=="damage-receive-hp"?next.damage_receive_hp:
                key=="damage-receive-force"?next.damage_receive_force:
                key=="damage-credit-hp"?next.damage_credit_hp:next.damage_credit_force;
            if(!split_fields(value,&a)||!number(a[0],0,1,&team)||(ladder.declared&(1u<<team)))
                return fail("invalid or duplicate damage ladder team");
            for(unsigned i=0;i<kBorgDamageLadderCells;++i)
                if(!scalar(a[i+1],.01f,4.f,&ladder.sides[team][i]))return fail("invalid damage ladder factor");
            ladder.declared|=u8(1u<<team);
        }else if(key=="damage-credit-ladders"){
            if(damage_credit_ladder_moves.size()>=kBorgBattleMoves||!id(value))
                return fail("invalid damage-credit-ladders move");
            damage_credit_ladder_moves.emplace_back(line,std::string(value));
        }else if(key=="damage-credit-setting"||key=="damage-receive-setting"||
                 key=="damage-credit-rank"||key=="damage-receive-rank"){
            auto& rows=key.starts_with("damage-credit-")?next.damage_credit_indexed:next.damage_receive_indexed;
            const auto parse_indexed=[&]<unsigned N>(BorgDamageTeamRows<N>& grid){
                std::array<std::string_view,N+1> a;u16 team=0;
                if(!split_fields(value,&a)||!number(a[0],0,1,&team)||(grid.declared&(1u<<team)))return false;
                for(unsigned i=0;i<N;++i)if(!scalar(a[i+1],.01f,4.f,&grid.sides[team][i]))return false;
                grid.declared|=u8(1u<<team);return true;
            };
            if(!(key.ends_with("-setting")?parse_indexed(rows.setting):parse_indexed(rows.rank)))
                return fail("invalid or duplicate indexed damage row");
        }else if(key=="damage-tier-receive"){
            std::array<std::string_view,kBorgDamageTierCells+1> a;BorgDamageTierTable tier;
            if(next.damage_tier_receive||!split_fields(value,&a)||!number(a[0],1,600,&tier.idle_ticks))
                return fail("invalid or duplicate damage tier table");
            for(unsigned i=0;i<tier.factors.size();++i)
                if(!scalar(a[i+1],.01f,4.f,&tier.factors[i]))return fail("invalid damage tier factor");
            next.damage_tier_receive=tier;
        }else if(key=="damage-tier-reset"){
            if(next.damage_tier_reset_capacity||!number(value,1,32767,&next.damage_tier_reset_capacity))
                return fail("invalid or duplicate damage tier reset capacity");
        }else if(key=="area-damage-receive-relative"){
            f32 factor=0;
            if(next.area_damage_receive_relative||!scalar(value,0,16,&factor))
                return fail("invalid or duplicate area defense relative scale");
            next.area_damage_receive_relative=factor;
        }else if(key=="damage-matchup-group"){
            if(!id(value)||!next.damage_matchup_group.empty())return fail("invalid or duplicate damage matchup group");
            next.damage_matchup_group=value;
        }else if(key=="damage-matchup-from"){
            std::array<std::string_view,2> a;f32 factor=0;
            if(next.damage_matchup_from.size()>=kBorgDamageMatchupRows||!split_fields(value,&a)||
               !id(a[0])||!scalar(a[1],.01f,4.f,&factor))return fail("invalid damage matchup row");
            for(const auto& row:next.damage_matchup_from)if(row.attacking_group==a[0])
                return fail("duplicate incoming damage matchup group");
            next.damage_matchup_from.push_back({std::string(a[0]),factor});
        }else if(key=="damage-side"){
            std::array<std::string_view,5> a;
            u16 team=0;
            if(next.damage_side_rows.size()>=2||!split_fields(value,&a)||
               !number(a[0],0,1,&team))return fail("invalid damage-side row");
            for(const auto& row:next.damage_side_rows)if(row.team==u8(team))return fail("duplicate damage-side team");
            BorgGameplayProfile::DamageSideRow row;row.team=u8(team);
            for(unsigned i=0;i<4;++i)
                if(!scalar(a[1+i],.01f,4.f,&row.factors[i]))return fail("invalid damage-side factor");
            next.damage_side_rows.push_back(row);
        }else if(key=="damage-chain"){
            std::array<std::string_view,4> a;
            if(next.damage_chain_count||!split_fields(value,&a))return fail("invalid or duplicate damage chain");
            for(unsigned i=0;i<4;++i)
                if(!scalar(a[i],.01f,2.f,&next.damage_chain[i]))return fail("invalid damage chain value");
            next.damage_chain_count=4;
        }else if(key=="cpu-scan-radius"){
            f32 radius;
            if(next.cpu_scan_radius||!scalar(value,1,20000,&radius))return fail("invalid or duplicate CPU scan radius");
            next.cpu_scan_radius=radius;
        }else if(key=="cpu-pursuit"){
            std::array<std::string_view,4> a;
            BorgBattleCpuPursuit pursuit;
            if(next.cpu_pursuit||!split_fields(value,&a)||(a[0]!="xz"&&a[0]!="xyz")||
               !scalar(a[1],1,20000,&pursuit.arrival)||!scalar(a[2],.4f,32,&pursuit.timer_speed)||
               !number(a[3],40,127,&pursuit.amplitude))return fail("invalid or duplicate CPU pursuit");
            pursuit.planar=a[0]=="xz";
            next.cpu_pursuit=pursuit;
        }else if(key=="neutral-motion-sounds"){
            std::array<std::string_view,5> a;u16 upper,lower,end;
            std::array<u8,4096> bytes{};
            if(!next.neutral_chain||next.neutral_motion_sounds||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,127,&upper)||!number(a[2],0,127,&lower)||!number(a[3],1,8192,&end)||
               !borg_neutral_bytes(a[4],bytes))return fail("invalid neutral motion sounds");
            auto& s=next.neutral_motion_sounds.emplace();
            s.move=a[0];s.scripts={u8(upper),u8(lower)};s.end_frame=end;
            if(!s.bank.load({bytes.data(),a[4].size()/2},next.neutral_chain->motion.model_hash,nullptr))
                return fail("invalid model-bound motion sound bank");
        }else if(key=="neutral-motion-sample"||key=="neutral-landing-sound"){
            std::array<std::string_view,2> a;u16 cue;
            if(!next.neutral_motion_sounds||!split_fields(value,&a)||!number(a[0],0,383,&cue)||
               !borg_package_asset_path_valid(a[1]))return fail("invalid neutral motion sample");
            auto& s=*next.neutral_motion_sounds;
            if(s.samples.size()>=kBorgMotionSamples||s.index(cue)!=s.samples.size())return fail("duplicate or excess motion sample");
            if(key=="neutral-landing-sound"){
                if(s.landing)return fail("duplicate landing sound");
                s.landing=cue;
            }
            s.samples.push_back({cue,std::string(a[1])});
        }else if(key=="neutral-sound"){
            std::array<std::string_view,3> a;
            if(next.neutral_sound||!split_fields(value,&a)||a[0]!="0"||
               !borg_package_asset_path_valid(a[1])||!borg_package_asset_path_valid(a[2]))
                return fail("invalid or duplicate neutral contact sound");
            next.neutral_sound=BorgContactSound{0,{std::string(a[1]),std::string(a[2])}};
        }else if(key=="neutral-sparks"){
            std::array<std::string_view,7> a;
            if(next.neutral_impact||!split_fields(value,&a))return fail("invalid neutral spark declaration");
            auto& s=next.neutral_impact.emplace();
            if(!number(a[0],1,255,&s.records[0])||!number(a[1],1,255,&s.records[1])||
               !number(a[2],1,59,&s.delay)||!number(a[3],2,60,&s.lifetime)||!scalar(a[4],0,1,&s.gain)||
               !scalar(a[5],.001f,1,&s.fade)||!scalar(a[6],1,100,&s.extent))return fail("invalid neutral spark operands");
        }else if(key=="neutral-wave"){
            std::array<std::string_view,9> a;u16 index;
            if(!next.neutral_impact||!split_fields(value,&a)||!number(a[0],0,1,&index)||
               next.neutral_impact->waves[index][0])return fail("invalid or duplicate spark wave");
            auto& wave=next.neutral_impact->waves[index];
            for(unsigned i=0;i<8;++i)if(!scalar(a[i+1],.001f,10000,&wave[i]))return fail("invalid spark range");
        }else if(key=="neutral-flash-key"){
            std::array<std::string_view,6> a;u16 index,record,duration,time;f32 x;
            if(!next.neutral_impact||!split_fields(value,&a)||!number(a[0],0,2,&index)||!number(a[1],1,255,&record)||
               !number(a[2],1,120,&duration)||(a[3]!="scale"&&a[3]!="alpha")||!number(a[4],0,duration,&time)||
               !scalar(a[5],0,a[3]=="scale"?4:1,&x))return fail("invalid neutral flash key");
            auto& layer=next.neutral_impact->layers[index];
            if((layer.record&&(layer.record!=record||layer.duration!=duration))||
               (a[3]=="scale"?layer.scale.size():layer.alpha.size())>=8)return fail("inconsistent neutral flash layer");
            layer.record=record;layer.duration=duration;
            if(a[3]=="scale")layer.scale.push_back({time,{x,x,x}});
            else layer.alpha.push_back({time,{x}});
        }else if(key=="neutral-response"){
            if(!next.neutral_response.empty()||!borg_package_asset_path_valid(value))return fail("invalid neutral response path");
            next.neutral_response=value;
        }else if(key=="neutral-contacts-preview"){
            auto contacts=std::make_shared<BorgNeutralContacts>();
            if(next.neutral_contacts||!borg_neutral_contacts_read(value,contacts.get()))
                return fail("invalid neutral contact bank");
            next.neutral_contacts=std::move(contacts);
        }else if(key=="neutral-chain-preview"){
            auto chain=std::make_shared<BorgNeutralChain>();
            if(next.neutral_chain||!borg_neutral_chain_read(value,chain.get()))return fail("invalid neutral chain preview");
            next.neutral_chain=std::move(chain);
        }else if(key=="target-anchor"){
            std::array<std::string_view,5> fields;
            BorgTargetAnchor anchor;u16 descriptor=0,bone=0;
            auto point=value;
            if(std::count(value.begin(),value.end(),'|')==5){
                const auto at=value.rfind('|');
                if(!scalar(value.substr(at+1),.01f,1000,&anchor.sphere_radius.emplace()))
                    return fail("invalid target sphere radius");
                point=value.substr(0,at);
            }
            if(next.target_anchor||!split_fields(point,&fields)||!number(fields[0],0,31,&descriptor)||
               !number(fields[1],0,31,&bone))return fail("invalid or duplicate target anchor");
            anchor.descriptor=u8(descriptor);anchor.bone=u8(bone);
            for(unsigned k=0;k<3;++k)
                if(!scalar(fields[k+2],-4000,4000,&anchor.local[k]))return fail("invalid target anchor offset");
            next.target_anchor=anchor;
        }else if(key=="target-ranges"){
            std::array<std::string_view,2> fields;std::array<f32,2> ranges;
            if(next.target_ranges||!split_fields(value,&fields)||!scalar(fields[0],0,40000,&ranges[0])||
               !scalar(fields[1],0,40000,&ranges[1]))return fail("invalid or duplicate target ranges");
            next.target_ranges=ranges;
        }else if(key=="camera-body"){
            std::array<std::string_view,2> a;BorgCameraBody body;
            if(next.camera_body||!split_fields(value,&a)||!scalar(a[0],1,4000,&body.height)||
               !scalar(a[1],1,4000,&body.width))return fail("invalid or duplicate camera body");
            next.camera_body=body;
        }else if(key=="camera-follow"){
            std::array<std::string_view,7> a;
            BorgBattleCameraFollow camera;
            if(next.camera_follow||!split_fields(value,&a)||!scalar(a[0],1,4000,&camera.height)||
               !scalar(a[1],10,20000,&camera.minimum)||!scalar(a[2],10,20000,&camera.maximum)||
               !scalar(a[3],-1,1,&camera.lower[0])||!scalar(a[4],-1,1,&camera.upper[0])||
               !scalar(a[5],-1,1,&camera.lower[1])||!scalar(a[6],-1,1,&camera.upper[1])||!camera.valid())
                return fail("invalid or duplicate camera follow");
            next.camera_follow=camera;
        }else if(key=="ground-walk"){
            std::array<std::string_view,10> a;
            BorgBattleGroundWalk walk;
            if(next.ground_walk||!split_fields(value,&a)||!scalar(a[5],.4f,25,&walk.travel)||
               !scalar(a[6],0,1,&walk.steer)||!number(a[7],1,120,&walk.front)||!number(a[8],1,120,&walk.back)||
               (a[9]!="clear"&&a[9]!="native"&&a[9]!="damp"))return fail("invalid or duplicate ground walk");
            for(unsigned i=0;i<5;++i)if(!scalar(a[i],0,25,&walk.entry[i]))return fail("invalid ground walk sector");
            walk.clear_on_stop=a[9]=="clear";
            walk.damp_on_stop=a[9]=="damp";
            next.ground_walk=walk;
        }else if(key=="walk-stick"){
            u16 radius;
            if(next.walk_stick_radius||!number(value,1,127,&radius))
                return fail("invalid or duplicate walk stick radius");
            next.walk_stick_radius=u8(radius);
        }else if(key=="walk-cycle"||key=="walk-reselect"){
            std::array<std::string_view,2> a;
            BorgBattleWalkCycle cycle;
            if(next.walk_cycle||!split_fields(value,&a)||
               !(key=="walk-cycle"?number(a[0],0,255,&cycle.loop):number(a[0],1,8191,&cycle.reselect_after))||
               !number(a[1],1,8192,&cycle.end)||!cycle.valid())return fail("invalid or duplicate walk cycle");
            next.walk_cycle=cycle;
        }else if(key=="walk-brake-clip"){
            std::array<std::string_view,5> a;
            BorgBattleWalkBrake brake;
            auto& part=brake.separate.emplace();
            if(next.walk_brake||!split_fields(value,&a)||!clip(a[0],&part.clip)||!number(a[1],1,8192,&part.end)||
               !number(a[2],1,120,&brake.blend)||!number(a[3],1,8191,&part.idle_wait)||
               !scalar(a[4],0,1,&brake.retention))return fail("invalid or duplicate walk brake clip");
            next.walk_brake=brake;
        }else if(key=="walk-brake"){
            std::array<std::string_view,3> a;
            BorgBattleWalkBrake brake;
            if(next.walk_brake||!split_fields(value,&a)||!number(a[0],1,8191,&brake.start)||
               !number(a[1],1,120,&brake.blend)||!scalar(a[2],0,1,&brake.retention))
                return fail("invalid or duplicate walk brake");
            next.walk_brake=brake;
        }else if(key=="walk-stop"){
            std::array<std::string_view,2> a;
            BorgBattleWalkStop stop;
            if(next.walk_stop||!split_fields(value,&a)||!number(a[0],1,120,&stop.blend)||
               !number(a[1],1,8192,&stop.end))return fail("invalid or duplicate walk stop");
            next.walk_stop=stop;
        }else if(key=="ground-drive"){
            std::array<std::string_view,3> a;
            BorgBattleGroundDrive drive;
            if(next.ground_drive||!split_fields(value,&a)||!scalar(a[0],.4f,16,&drive.entry)||
               !scalar(a[1],drive.entry,16,&drive.walk)||!scalar(a[2],drive.walk,32,&drive.dash))
                return fail("invalid or duplicate ground drive");
            next.ground_drive=drive;
        }else if(key=="ground-pulse"){
            std::array<std::string_view,2> a;
            BorgGroundPulse pulse;
            if(next.ground_pulse||!split_fields(value,&a)||!scalar(a[0],1,4000,&pulse.height)||
               !scalar(a[1],.01f,4,&pulse.factor))return fail("invalid or duplicate ground pulse");
            next.ground_pulse=pulse;
        }else if(key=="ground-pulse-trail"){
            std::array<std::string_view,4> a;
            BorgGroundTrail trail;
            if(!next.ground_pulse||next.ground_pulse->trail||!split_fields(value,&a)||
               (a[0]!="melee"&&a[0]!="dash")||!scalar(a[1],1,120,&trail.interval)||!scalar(a[2],1,4000,&trail.distance)||
               !scalar(a[3],0,4000,&trail.offset))return fail("invalid or duplicate ground pulse trail");
            trail.dash=a[0]=="dash";
            next.ground_pulse->trail=trail;
        }else if(key=="ground-pulse-key"){
            if(!next.ground_pulse)return fail("missing ground pulse");
            u16 record=0,time=0;std::array<f32,3> scale{};f32 alpha=0;
            unsigned segment=3;
            if(value.starts_with("trail|")){
                std::array<std::string_view,7> a;
                if(!next.ground_pulse->trail||!split_fields(value,&a)||!number(a[1],1,255,&record)||
                   !number(a[2],0,119,&time)||!scalar(a[6],0,1,&alpha))return fail("invalid ground trail key");
                for(unsigned j=0;j<3;++j)if(!scalar(a[3+j],.001f,4,&scale[j]))return fail("invalid ground trail scale");
            }else{
                std::array<std::string_view,5> a;
                if(!split_fields(value,&a)||(a[0]!="dash"&&a[0]!="tail"&&a[0]!="landing")||
                   !number(a[1],1,255,&record)||!number(a[2],0,119,&time)||
                   !scalar(a[3],.001f,4,&scale[0])||!scalar(a[4],0,1,&alpha))return fail("invalid ground pulse key");
                segment=a[0]=="dash"?0:a[0]=="tail"?1:2;
                scale.fill(scale[0]);
            }
            auto& e=next.ground_pulse->entries[segment];
            if(e.scale.size()>=16||(e.record&&(e.record!=record||time<=e.duration)))
                return fail("conflicting ground pulse keys");
            e.record=record;e.duration=time;
            e.scale.push_back({time,scale});e.alpha.push_back({time,{alpha}});
        }else if(key=="step-dash"){
            std::array<std::string_view,6> a;BorgStepDash step;
            if(next.step_dash||!split_fields(value,&a)||!number(a[0],1,60,&step.rest)||
               !scalar(a[1],1,40000,&step.near_distance)||!scalar(a[2],1,40000,&step.far_distance)||
               !scalar(a[3],5,90,&step.angle)||!scalar(a[4],0,90,&step.far_angle)||
               !scalar(a[5],.001f,1,&step.turn_share))return fail("invalid step dash");
            next.step_dash=step;
        }else if(key=="ground-dash-timing"){
            constexpr std::array<std::string_view,4> directions{"forward","back","left","right"};
            std::array<std::string_view,4> a;
            BorgBattleGroundDash dash;
            if(!split_fields(value,&a)||!number(a[1],1,59,&dash.cue)||!number(a[2],1,59,&dash.hold))
                return fail("invalid ground dash timing");
            const auto direction=std::find(directions.begin(),directions.end(),a[0]);
            if(direction==directions.end())return fail("invalid ground dash direction");
            auto& slot=next.ground_dash[direction-directions.begin()];
            if(slot)return fail("duplicate ground dash timing");
            auto speeds=a[3];
            for(;;){
                const auto comma=speeds.find(',');
                f32 speed=0;
                if(dash.duration()>=60||!scalar(speeds.substr(0,comma),0,32,&speed))
                    return fail("invalid ground dash settle speed");
                dash.settle.push_back(speed);
                if(comma==speeds.npos)break;
                speeds.remove_prefix(comma+1);
            }
            slot=std::move(dash);
        }else if(key=="ground-jump"){
            std::array<std::string_view,5> a;
            BorgBattleGroundJump jump;
            if(next.ground_jump||!split_fields(value,&a)||!scalar(a[0],2,40,&jump.launch)||
               !number(a[1],1,60,&jump.rise_visits)||!scalar(a[2],.01f,4,&jump.rise_gravity)||
               !scalar(a[3],.01f,8,&jump.fall_gravity)||!scalar(a[4],0,16,&jump.fall_steer)||!jump.valid())
                return fail("invalid or duplicate ground jump");
            next.ground_jump=jump;
        }else if(key=="ground-jump-clips"){
            std::array<std::string_view,2> a;
            std::array<BorgBattleClip,2> clips;
            if(next.ground_jump_clips||!split_fields(value,&a)||!clip(a[0],&clips[0])||!clip(a[1],&clips[1]))
                return fail("invalid or duplicate ground jump clips");
            next.ground_jump_clips=clips;
        }else if(key=="air-dash-blend"){
            std::array<std::string_view,4> a;
            BorgAirDashBlend b;
            if(next.air_dash_blend||!split_fields(value,&a)||!number(a[0],0,60,&b.windup)||
               !number(a[1],0,60,&b.drive)||!number(a[2],0,60,&b.recovery)||!number(a[3],0,60,&b.fall))
                return fail("invalid or duplicate air dash blend");
            next.air_dash_blend=b;
        }else if(key=="air-meter"){
            std::array<std::string_view,7> a;
            BorgAirMeter m;
            if(next.air_meter||!split_fields(value,&a)||!number(a[0],1,10000,&m.capacity)||
               !number(a[1],0,120,&m.delay)||!number(a[2],1,m.capacity,&m.refill))
                return fail("invalid or duplicate air meter");
            for(unsigned i=0;i<4;++i)if(!number(a[3+i],1,m.capacity,&m.costs[i]))return fail("invalid air meter cost");
            next.air_meter=m;
        }else if(key=="metered-lift"){
            std::array<std::string_view,17> a;
            BorgMeteredLiftSpec s;
            if(next.metered_lift||!split_fields(value,&a)||!scalar(a[0],0,32,&s.launch)||
               !scalar(a[1],0,32,&s.relaunch)||!scalar(a[2],0,4,&s.acceleration)||!number(a[3],0,16384,&s.pitch)||
               !scalar(a[4],0,1,&s.turn)||!scalar(a[5],0,32,&s.initial_speed)||!scalar(a[6],0,32,&s.speed_limit)||
               !scalar(a[7],0,32,&s.rise_limit)||!scalar(a[8],0,48,&s.fall_limit)||!scalar(a[9],0,1,&s.damping)||
               !scalar(a[10],0,1,&s.snap_damping)||!number(a[11],0,120,&s.ready_delay))
                return fail("invalid or duplicate metered lift");
            for(unsigned i=0;i<5;++i)if(!number(a[12+i],1,120,&s.turns[i]))return fail("invalid metered lift turn");
            next.metered_lift=s;
        }else if(key=="metered-lift-clips"){
            std::array<std::string_view,7> a;
            BorgMeteredLiftClips c;
            if(next.metered_lift_clips||!split_fields(value,&a)||!clip(a[0],&c.takeoff)||
               !number(a[1],1,120,&c.takeoff_end)||!clip(a[2],&c.rise)||!clip(a[3],&c.fall)||
               !number(a[4],1,120,&c.fall_end)||!number(a[5],0,60,&c.fall_blend)||!number(a[6],0,60,&c.tail_blend))
                return fail("invalid or duplicate metered lift clips");
            next.metered_lift_clips=c;
        }else if(key=="metered-relaunch-clips"){
            std::array<std::string_view,6> a;
            BorgMeteredRelaunchClips r;
            if(next.metered_relaunch_clips||!split_fields(value,&a)||!clip(a[0],&r.opening)||
               !number(a[1],1,120,&r.end)||!number(a[2],1,60,&r.opening_blend)||!number(a[3],1,60,&r.rise_blend)||
               !number(a[4],0,60,&r.fall_blend)||!number(a[5],0,60,&r.tail_blend))
                return fail("invalid or duplicate metered relaunch clips");
            next.metered_relaunch_clips=r;
        }else if(key=="air-dash-turn"){
            f32 gain;
            auto fields=value;
            if(fields.ends_with("|push")){fields.remove_suffix(5);next.air_dash_push=true;}
            if(next.air_dash_turn||!scalar(fields,0,1,&gain))return fail("invalid or duplicate air dash turn");
            next.air_dash_turn=gain;
        }else if(key=="air-dash-drive"){
            std::array<std::string_view,5> a;
            BorgBattleAirDashDrive dash;
            if(next.air_dash_drive||!split_fields(value,&a)||!number(a[0],1,60,&dash.visits)||
               !scalar(a[1],.4f,32,&dash.speed)||!scalar(a[2],0,4,&dash.planar_loss)||
                !scalar(a[3],.01f,8,&dash.gravity))
                return fail("invalid or duplicate air dash drive");
            if(a[4].starts_with("hold:")){
                if(!number(a[4].substr(5),0,600,&dash.hold_frame.emplace()))return fail("invalid air dash hold");
            }else if(!number(a[4],0,600,&dash.loop_start))return fail("invalid air dash loop");
            if(!dash.valid())return fail("invalid air dash drive");
            next.air_dash_drive=dash;
        }else if(key=="air-dash-windup"){
            std::array<std::string_view,7> a;
            BorgBattleAirDashWindup windup;
            if(next.air_dash_windup||!split_fields(value,&a)||!scalar(a[1],0,1,&windup.carry))
                return fail("invalid or duplicate air dash windup");
            if(const auto at=a[0].find('@');at!=a[0].npos){
                if(!number(a[0].substr(at+1),1,59,&windup.elapsed_wait.emplace()))return fail("invalid windup wait");
                a[0]=a[0].substr(0,at);
            }
            if(!clip(a[0],&windup.clip))return fail("invalid air dash windup clip");
            for(unsigned i=0;i<windup.turn_updates.size();++i)
                if(!number(a[i+2],1,59,&windup.turn_updates[i]))return fail("invalid air dash windup turn updates");
            next.air_dash_windup=windup;
        }else if(key=="air-dash-recovery"){
            std::array<std::string_view,5> a;
            BorgBattleAirDashRecovery recovery;
            if(next.air_dash_recovery||!split_fields(value,&a)||!clip(a[0],&recovery.clip))
                return fail("invalid or duplicate air dash recovery");
            if(const auto sep=a[1].find(':');sep!=a[1].npos){
                if(!number(a[1].substr(0,sep),0,119,&recovery.start_frame))return fail("invalid air dash recovery start");
                a[1].remove_prefix(sep+1);
            }
            if(!number(a[1],1,120,&recovery.end_frame)||!scalar(a[2],0,1,&recovery.retention)||
               !scalar(a[3],.01f,8,&recovery.gravity)||!scalar(a[4],0,16,&recovery.steer))
                return fail("invalid or duplicate air dash recovery");
            next.air_dash_recovery=recovery;
        }else if(key=="air-dash-recovery-followup"){
            std::array<std::string_view,2> a;
            BorgAirDashRecoveryFollowup follow;
            if(next.air_dash_recovery_followup||!split_fields(value,&a)||
               !number(a[0],1,120,&follow.end_frame)||!number(a[1],1,60,&follow.blend))
                return fail("invalid or duplicate air dash recovery followup");
            next.air_dash_recovery_followup=follow;
        }else if(key=="air-dash-floor-offset"){
            f32 offset;
            if(next.air_dash_floor_offset||!scalar(value,0,100,&offset))
                return fail("invalid or duplicate air dash floor offset");
            next.air_dash_floor_offset=offset;
        }else if(key=="movement"){
            if(has_movement)return fail("duplicate movement");
            has_movement=true;
            if(value=="normal-gred-gfmm9")next.movement=BorgBattleMovement::NormalGRed;
            else if(value=="stationary-v1")next.movement=BorgBattleMovement::Stationary;
            else{
                std::array<std::string_view,4> a;
                if(!split_fields(value,&a)||a[0]!="grounded-v1"||!scalar(a[1],.4f,16,&next.walk)||
                   !scalar(a[2],2,24,&next.jump)||!scalar(a[3],next.walk,32,&next.dash))return fail("unsupported movement or walk/jump/dash values");
            }
        }else if(key=="landing-sequence"){
            if(next.landing_end||!number(value,1,600,&next.landing_end))return fail("invalid landing sequence");
        }else if(key=="takeoff-clip"||key=="landing-clip"){
            auto& slot=key=="takeoff-clip"?next.takeoff_clip:next.landing_clip;
            BorgBattleClip bound;
            if(slot||!clip(value,&bound))return fail("invalid or duplicate jump transition clip");
            slot=bound;
        }else if(key=="dash-back"||key=="dash-left"||key=="dash-right"){
            auto& slot=next.directional_dash[key=="dash-back"?0:key=="dash-left"?1:2];
            BorgBattleClip bound;
            if(slot||!clip(value,&bound))return fail("invalid or duplicate directional dash clip");
            slot=bound;
        }else if(key=="air-dash-sound"){
            if(!next.air_dash_sound.empty()||!borg_package_asset_path_valid(value))
                return fail("invalid or duplicate air dash sound");
            next.air_dash_sound=value;
        }else if(key=="air-dash"){
            if(next.air_dash_disabled||next.air_dash_clip)return fail("duplicate air dash policy");
            if(value=="none")next.air_dash_disabled=true;
            else{
                std::array<std::string_view,2> a;BorgBattleClip bound;
                if(!split_fields(value,&a)||!clip(a[0],&bound)||!number(a[1],0,600,&next.air_dash_start))
                    return fail("invalid air dash clip or authored start");
                next.air_dash_clip=bound;
            }
        }else if(key=="idle"||key=="walk"||key=="air"||key=="dash"){
            const unsigned at=key=="idle"?0:key=="walk"?1:key=="air"?2:3;
            if((locomotion&(1u<<at))||!clip(value,&next.locomotion[at]))return fail("invalid or duplicate locomotion clip");
            locomotion|=1u<<at;
        }else if(key=="dash-policy"){
            if(next.dash_disabled||value!="disabled")return fail("invalid or duplicate dash policy");
            next.dash_disabled=true;
        }else if(key=="cruise-boost"){
            BorgCruiseBoost c;
            if(next.cruise||!borg_read_cruise_boost(value,&c))return fail("invalid or duplicate cruise-boost");
            next.cruise=c;
        }else if(key=="cruise-entry"){
            BorgBattleClip entry;
            if(next.cruise_entry||!clip(value,&entry))return fail("invalid or duplicate cruise-entry clip");
            next.cruise_entry=entry;
        }else if(key=="stock-clock"){
            std::array<std::string_view,2> a;
            if(add_on_debit_stocks.size()>=kBorgBattleStocks||!split_fields(value,&a)||!id(a[0])||a[1]!="add-on-debit")
                return fail("invalid stock-clock binding");
            add_on_debit_stocks.emplace_back(line,std::string(a[0]));
        }else if(key=="stock"){
            std::array<std::string_view,3> a;BorgBattleStockDefinition s;
            if(!split_fields(value,&a)||!id(a[0])||index(next.stocks,a[0])!=next.stocks.size()||
               next.stocks.size()>=kBorgBattleStocks||!number(a[1],1,kBorgStockCapacity,&s.capacity)||
               (a[2]!="on-return"&&!number(a[2],1,3600,&s.refill_ticks)))
                return fail("invalid or duplicate stock");
            s.id=a[0];next.stocks.push_back(std::move(s));
        }else if(key=="projectile"){
            std::array<std::string_view,11> a;BorgBattleProjectileDefinition p;u16 count=0;
            if(!split_fields(value,&a)||!id(a[0])||index(next.projectiles,a[0])!=next.projectiles.size()||
               next.projectiles.size()>=kBorgBattleAttacks||(a[1]!="bullet"&&a[1]!="beam"&&a[1]!="shuriken"&&a[1]!="orb")||
               !number(a[2],1,kBorgBattleVolley,&count)||
               !scalar(a[3],1,140,&p.speed)||!scalar(a[4],-100,100,&p.rise)||!scalar(a[5],0,8,&p.gravity)||
               !scalar(a[6],0,.8f,&p.spread)||!scalar(a[7],1,60,&p.radius)||!number(a[8],1,600,&p.lifetime)||
               !number(a[9],0,10000,&p.damage)||(a[10]!="ignore-floor"&&a[10]!="stop-on-floor"&&a[10]!="land-on-floor"&&
                                                a[10]!="stop-on-stage"&&a[10]!="clip-on-stage"))
                return fail("invalid or duplicate projectile");
            p.id=a[0];p.visual=a[1]=="beam"?BorgAttackVisual::Beam:a[1]=="shuriken"?BorgAttackVisual::Shuriken:
                a[1]=="orb"?BorgAttackVisual::Orb:BorgAttackVisual::Bullet;
            p.count=u8(count);p.floor=a[10]=="land-on-floor"?BorgProjectileFloor::Land:
                a[10]=="stop-on-floor"?BorgProjectileFloor::Retire:
                 a[10]=="stop-on-stage"?BorgProjectileFloor::StageRetire:
                 a[10]=="clip-on-stage"?BorgProjectileFloor::StageClip:BorgProjectileFloor::Ignore;
            next.projectiles.push_back(std::move(p));
        }else if(key=="blast"){
            std::array<std::string_view,5> a;BorgBattleBlast spec;
            if(blasts.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               (a[1]!="actor"&&a[1]!="floor"&&a[1]!="stage"&&a[1]!="impact"&&a[1]!="expiry"&&a[1]!="remote")||
               !number(a[2],1,1200,&spec.radius)||!number(a[3],0,10000,&spec.damage)||
               (a[4]!="opponent"&&a[4]!="all"))return fail("invalid blast trigger, radius, damage or recipients");
            spec.trigger=a[1]=="actor"?BorgBlastTrigger::Actor:a[1]=="floor"?BorgBlastTrigger::Floor:
                a[1]=="impact"?BorgBlastTrigger::Impact:a[1]=="expiry"?BorgBlastTrigger::Expiry:
                a[1]=="stage"?BorgBlastTrigger::Stage:BorgBlastTrigger::Remote;
            spec.include_owner=a[4]=="all";blasts.push_back({line,std::string(a[0]),spec});
        }else if(key=="field"){
            std::array<std::string_view,13> a;BorgField spec;
            if(fields.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&spec.frame)||(a[2]!="sphere"&&a[2]!="box")||
               !number(a[6],1,600,&spec.ticks)||!scalar(a[7],-500,500,&spec.forward)||!scalar(a[8],-300,500,&spec.height))
                return fail("invalid field binding");
            spec.shape=a[2]=="sphere"?BorgFieldShape::Sphere:BorgFieldShape::Box;
            for(unsigned i=0;i<3;++i)if(!number(a[3+i],8,600,&spec.extent[i]))return fail("invalid field extent");
            for(unsigned i=0;i<4;++i){u16 n=0;if(!number(a[9+i],i==3?1:0,255,&n))return fail("invalid field colour/opacity");spec.tint[i]=u8(n);}
            fields.push_back({line,std::string(a[0]),std::move(spec)});
        }else if(key=="walk-pulse"){
            std::array<std::string_view,6> a;BorgWalkPulse spec;
            if(next.walk_pulse||!split_fields(value,&a)||!number(a[0],16,800,&spec.stride)||
               !number(a[1],4,299,&spec.start)||!number(a[2],u16(spec.start+1),300,&spec.end)||
               !number(a[3],1,150,&spec.height)||!number(a[4],1,60,&spec.ticks)||!number(a[5],1,10000,&spec.damage))
                return fail("invalid or duplicate walk-pulse");
            next.walk_pulse=spec;
        }else if(key=="field-slot"){
            std::array<std::string_view,3> a;
            if(field_slots.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!id(a[1])||
               (a[2]!="on-place"&&a[2]!="on-ready"))return fail("invalid field-slot");
            field_slots.push_back({line,std::string(a[0]),{std::string(a[1]),a[2]=="on-ready"}});
        }else if(key=="field-drift"){
            std::array<std::string_view,4> a;BorgFieldDrift spec;
            if(field_drifts.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],.25f,100.f,&spec.speed)||!scalar(a[2],.25f,spec.speed,&spec.deceleration)||
               (a[3]!="active"&&a[3]!="after-stop"))return fail("invalid field-drift");
            spec.active_while_moving=a[3]=="active";
            field_drifts.push_back({line,std::string(a[0]),spec});
        }else if(key=="field-actor-polarity"){
            std::array<std::string_view,2> a;
            if(field_repulsions.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||a[1]!="away")
                return fail("invalid field-actor-polarity");
            field_repulsions.emplace_back(line,std::string(a[0]));
        }else if(key=="field-actor-pull-point"){
            std::array<std::string_view,4> a;BorgFieldPullPoint spec;
            if(field_pull_points.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],-2000,2000,&spec.forward)||!scalar(a[2],-600,600,&spec.height)||
               !number(a[3],0,600,&spec.minimum))return fail("invalid field-actor-pull-point");
            field_pull_points.push_back({line,std::string(a[0]),spec});
        }else if(key=="field-actor-pull"){
            std::array<std::string_view,4> a;BorgFieldActorPull spec;
            if(field_actor_pulls.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !field_scope(a[1],&spec.scope)||!scalar(a[2],.125f,16.f,&spec.step)||
               !scalar(a[3],0,1.5707964f,&spec.half_angle))return fail("invalid field-actor-pull");
            field_actor_pulls.push_back({line,std::string(a[0]),spec});
        }else if(key=="field-shot-pull"){
            std::array<std::string_view,3> a;BorgFieldShotPull spec;
            if(field_shot_pulls.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !field_scope(a[1],&spec.scope)||!scalar(a[2],.125f,16.f,&spec.acceleration))return fail("invalid field-shot-pull");
            field_shot_pulls.push_back({line,std::string(a[0]),spec});
        }else if(key=="field-core-damage"){
            std::array<std::string_view,5> a;BorgFieldCoreDamage spec;
            if(field_core_damage.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !field_scope(a[1],&spec.scope)||!number(a[2],1,600,&spec.radius)||
               !number(a[3],1,10000,&spec.damage)||!number(a[4],1,599,&spec.interval))return fail("invalid field-core-damage");
            field_core_damage.push_back({line,std::string(a[0]),spec});
        }else if(key=="field-debit"){
            std::array<std::string_view,3> a;BorgFieldDebit spec;
            if(field_debit.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!id(a[1])||
               !number(a[2],1,255,&spec.cost))return fail("invalid field debit");
            spec.stock=std::string(a[1]);
            field_debit.push_back({line,std::string(a[0]),spec});
        }else if(key=="move-charge"){
            std::array<std::string_view,2> a;BorgMoveCharge spec;
            if(move_charge.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],2,60,&spec.ticks))return fail("invalid move charge");
            move_charge.push_back({line,std::string(a[0]),spec});
        }else if(key=="reaction-mode"){
            std::array<std::string_view,2> a;u16 mode=0;
            if(reaction_mode.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,kBorgReactionBodyRoot,&mode))
                return fail("unsupported or invalid reaction mode");
            reaction_mode.push_back({line,std::string(a[0]),u8(mode)});
        }else if(key=="reaction-root"){
            std::array<std::string_view,2> a;
            if(reaction_roots.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||a[1]!="linked-owner")
                return fail("invalid reaction-root binding");
            reaction_roots.emplace_back(line,std::string(a[0]));
        }else if(key=="reaction-offset"){
            std::array<std::string_view,3> a;s8 yaw=0,pitch=0;
            if(reaction_offsets.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !signed_byte(a[1],&yaw)||!signed_byte(a[2],&pitch))
                return fail("invalid reaction offset");
            reaction_offsets.push_back({line,std::string(a[0]),yaw,pitch});
        }else if(key=="free-release"){
            if(!value.empty()&&(!id(value)||value.find('|')!=value.npos))return fail("invalid free release");
            free_release.push_back({line,std::string(value)});
        }else if(key=="field-effect"){
            constexpr std::array<std::string_view,5> kinds{"actor-speed","shot-speed","shot-damage","shot-size","break-guidance"};
            std::array<std::string_view,4> a;u16 amount=0;BorgFieldScope scope;
            if(field_effects.size()>=kBorgBattleMoves*kBorgFieldEffects||!split_fields(value,&a)||!id(a[0])||
               !number(a[3],0,300,&amount))return fail("invalid field-effect binding");
            const auto kind=std::find(kinds.begin(),kinds.end(),a[1]);
            if(kind==kinds.end()||!field_scope(a[2],&scope))return fail("unknown field effect or scope");
            field_effects.push_back({line,std::string(a[0]),{BorgFieldEffectKind(kind-kinds.begin()),scope,amount}});
        }else if(key=="field-socket"){
            std::array<std::string_view,5> a;BorgBattleSocket spec;u16 bone=0;
            if(field_sockets.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!number(a[1],0,31,&bone))
                return fail("invalid field-socket binding");
            for(unsigned k=0;k<3;++k)if(!scalar(a[k+2],-500,500,&spec.local[k]))return fail("invalid field-socket offset");
            spec.bone=u8(bone);field_sockets.push_back({line,std::string(a[0]),spec});
        }else if(key=="field-follow"){
            std::array<std::string_view,2> a;
            if(field_follows.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||a[1]!="source")
                return fail("invalid field-follow binding");
            field_follows.emplace_back(line,std::string(a[0]));
        }else if(key=="field-texture"){
            std::array<std::string_view,2> a;
            if(field_textures.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !borg_package_asset_path_valid(a[1]))return fail("invalid field-texture binding");
            field_textures.push_back({line,std::string(a[0]),std::string(a[1])});
        }else if(key=="slow-field"){
            std::array<std::string_view,9> a;BorgSlowField spec;
            if(slow_fields.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&spec.frame)||!number(a[2],8,600,&spec.radius)||!number(a[3],1,600,&spec.ticks)||
               !scalar(a[4],-500,500,&spec.forward)||!scalar(a[5],-300,500,&spec.height)||
               !number(a[6],25,100,&spec.actor_percent)||!number(a[7],25,100,&spec.shot_percent)||
               (a[8]!="keep-guidance"&&a[8]!="break-guidance"))return fail("invalid slow-field binding");
            spec.break_guidance=a[8]=="break-guidance";
            slow_fields.push_back({line,std::string(a[0]),spec});
        }else if(key=="power-field"){
            std::array<std::string_view,8> a;BorgPowerField spec;
            if(power_fields.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&spec.frame)||!number(a[2],8,600,&spec.radius)||!number(a[3],1,600,&spec.ticks)||
               !scalar(a[4],-500,500,&spec.forward)||!scalar(a[5],-300,500,&spec.height)||
               !number(a[6],100,300,&spec.damage_percent)||!number(a[7],100,200,&spec.visual_percent))
                return fail("invalid power-field binding");
            power_fields.push_back({line,std::string(a[0]),spec});
        }else if(key=="blast-accuracy"){
            std::array<std::string_view,3> a;BorgBlastAccuracy spec;
            if(accuracy.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,300,&spec.ticks)||!scalar(a[2],.01f,.45f,&spec.radians))
                return fail("invalid blast-accuracy binding");
            accuracy.push_back({line,std::string(a[0]),spec});
        }else if(key=="accuracy-sensitive"){
            if(accuracy_sensitive.size()>=kBorgBattleAttacks||!id(value))return fail("invalid accuracy-sensitive binding");
            accuracy_sensitive.emplace_back(line,std::string(value));
        }else if(key=="blast-ink"){
            std::array<std::string_view,4> a;BorgInkOverlay spec;u16 coverage=0,opacity=0;
            if(ink.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,300,&spec.ticks)||!number(a[2],10,80,&coverage)||!number(a[3],1,255,&opacity))
                return fail("invalid blast-ink binding");
            spec.coverage=u8(coverage);spec.opacity=u8(opacity);ink.push_back({line,std::string(a[0]),spec});
        }else if(key=="blast-smoke"){
            std::array<std::string_view,4> a;BorgSmoke spec;
            if(smoke.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],8,600,&spec.radius)||!number(a[2],1,600,&spec.ticks)||
               (a[3]!="visual"&&a[3]!="block-aim"))return fail("invalid blast-smoke binding");
            spec.block_aim=a[3]=="block-aim";smoke.push_back({line,std::string(a[0]),spec});
        }else if(key=="impact-pattern-timing"){
            std::array<std::string_view,4> a;ImpactTimingRef r{line,{}};
            if(impact_timings.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,120,&r.trail)||!number(a[2],0,120,&r.hazard)||!number(a[3],0,60,&r.query)||
               !(r.trail||r.hazard||r.query))return fail("invalid impact-pattern-timing binding");
            r.projectile=a[0];impact_timings.push_back(std::move(r));
        }else if(key=="impact-pattern-space"){
            std::array<std::string_view,2> a;
            if(impact_world_space.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||a[1]!="world")
                return fail("invalid impact-pattern-space binding");
            impact_world_space.emplace_back(line,std::string(a[0]));
        }else if(key=="impact-trail"){
            std::array<std::string_view,10> a;BorgImpactTrail spec;
            if(impact_trails.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!impact_pattern(a,spec)||
               !number(a[8],1,180,&spec.mark_size)||!number(a[9],1,30,&spec.mark_ticks))
                return fail("invalid impact-trail binding");
            impact_trails.push_back({line,std::string(a[0]),spec});
        }else if(key=="impact-hazard"){
            std::array<std::string_view,12> a;BorgImpactHazard spec;
            if(impact_hazards.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!impact_pattern(a,spec)||
               !number(a[8],1,180,&spec.hit_radius)||!number(a[9],0,600,&spec.height)||
               !number(a[10],1,60,&spec.ticks)||!number(a[11],1,10000,&spec.damage))
                return fail("invalid impact-hazard binding");
            impact_hazards.push_back({line,std::string(a[0]),spec});
        }else if(key=="impact-area"||key=="impact-area-scaled"){
            std::array<std::string_view,8> a;BorgImpactArea spec;
            const bool scaled=key=="impact-area-scaled";
            auto& clock=spec.clock;
            if(scaled){
                if(!split_fields(value,&a)||!scalar(a[2],1,1200,&clock.base_radius)||
                   !scalar(a[3],0,8,&clock.value)||!scalar(a[4],.0001f,8,&clock.gain)||
                   !scalar(a[5],.0001f,8,&clock.cap))return fail("invalid impact-area-scaled binding");
            }else{
                std::array<std::string_view,7> linear;
                if(!split_fields(value,&linear)||!scalar(linear[2],0,1200,&clock.value)||
                   !scalar(linear[3],.01f,100,&clock.gain)||!scalar(linear[4],.01f,1200,&clock.cap))
                    return fail("invalid impact-area binding");
                a[0]=linear[0];a[1]=linear[1];a[6]=linear[5];a[7]=linear[6];
            }
            if(impact_areas.size()>=kBorgBattleAttacks||!id(a[0])||
               (a[1]!="actor"&&a[1]!="floor"&&a[1]!="stage"&&a[1]!="impact")||
               !borg_placement_area_clock_valid(clock)||!number(a[6],1,60,&spec.queries)||!number(a[7],1,10000,&spec.damage))
                return fail("invalid impact-area binding");
            spec.trigger=a[1]=="actor"?BorgBlastTrigger::Actor:a[1]=="floor"?BorgBlastTrigger::Floor:
                         a[1]=="stage"?BorgBlastTrigger::Stage:BorgBlastTrigger::Impact;
            impact_areas.push_back({line,std::string(a[0]),spec});
        }else if(key=="area-visual-key"){
            std::array<std::string_view,8> a;BorgAreaVisualKey sample;u16 record=0;
            if(area_keys.size()>=kBorgBattleAttacks*kBorgAreaLayers*16||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,255,&record)||(a[2]!="static"&&a[2]!="material-zero")||
               !number(a[3],0,119,&sample.age)||!scalar(a[7],0,1,&sample.alpha))return fail("invalid area visual key");
            for(unsigned axis=0;axis<3;++axis)
                if(!scalar(a[4+axis],.001f,4,&sample.scale[axis]))return fail("invalid area visual scale");
            area_keys.push_back({line,std::string(a[0]),record,a[2]=="material-zero",sample});
        }else if(key=="impact-area-sound"){
            std::array<std::string_view,2> a;
            if(impact_area_sounds.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !borg_package_asset_path_valid(a[1]))return fail("invalid area sound");
            impact_area_sounds.push_back({line,std::string(a[0]),std::string(a[1])});
        }else if(key=="impact-area-shapes"){
            std::array<std::string_view,2> a;
            if(impact_area_shapes.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||a[1]!="shared")
                return fail("invalid impact-area-shapes binding");
            impact_area_shapes.emplace_back(line,std::string(a[0]));
        }else if(key=="impact-children"){
            std::array<std::string_view,4> a;BorgImpactChildren spec;
            if(impact_children.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!id(a[1])||
               (a[2]!="actor"&&a[2]!="floor"&&a[2]!="stage")||(a[3]!="forward"&&a[3]!="radial"))
                return fail("invalid impact-children binding");
            spec.lane=a[2]=="actor"?BorgImpactLane::Actor:a[2]=="floor"?BorgImpactLane::Floor:BorgImpactLane::Stage;
            spec.radial=a[3]=="radial";impact_children.push_back({line,std::string(a[0]),std::string(a[1]),spec});
        }else if(key=="flight-children"){
            std::array<std::string_view,5> a;BorgFlightChildren spec;u16 count=0;
            if(flight_children.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!id(a[1])||
               !number(a[2],1,598,&spec.first)||!number(a[3],1,598,&spec.interval)||!number(a[4],1,8,&count))
                return fail("invalid flight-children binding");
            spec.count=u8(count);flight_children.push_back({line,std::string(a[0]),std::string(a[1]),spec});
        }else if(key=="blast-children"){
            std::array<std::string_view,2> a;
            if(blast_children.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!id(a[1]))
                return fail("invalid blast-children binding");
            blast_children.push_back({line,std::string(a[0]),std::string(a[1])});
        }else if(key=="bomb-fuse-tail"){
            std::array<std::string_view,2> a;u16 ticks=0;
            if(fuse_tails.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!number(a[1],1,120,&ticks))
                return fail("invalid bomb-fuse-tail binding");
            fuse_tails.push_back({line,std::string(a[0]),ticks});
        }else if(key=="bomb-attraction"){
            std::array<std::string_view,4> a;BorgBombAttraction spec;
            if(attractions.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,1800,&spec.radius)||!scalar(a[2],.125f,8,&spec.acceleration)||!scalar(a[3],spec.acceleration,32,&spec.cap))
                return fail("invalid bomb-attraction binding");
            attractions.push_back({line,std::string(a[0]),spec});
        }else if(key=="bomb-proximity"){
            std::array<std::string_view,4> a;BorgBombProximity spec;
            if(proximities.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,600,&spec.radius)||!number(a[2],0,599,&spec.arming)||
               (a[3]!="blast"&&a[3]!="retire"))return fail("invalid bomb-proximity binding");
            spec.blast=a[3]=="blast";proximities.push_back({line,std::string(a[0]),spec});
        }else if(key=="beam-sweep"){
            std::array<std::string_view,4> a;BorgBeamSweep spec;
            if(beam_sweeps.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,2400,&spec.travel)||!number(a[2],1,2399,&spec.drop)||!number(a[3],1,180,&spec.impact_radius))
                return fail("invalid beam-sweep binding");
            beam_sweeps.push_back({line,std::string(a[0]),spec});
        }else if(key=="sustained-beam"){
            std::array<std::string_view,4> a;BorgSustainedBeam spec;
            if(sustained.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],40,2400,&spec.length)||!number(a[2],1,600,&spec.interval)||!scalar(a[3],0,.25f,&spec.turn))
                return fail("invalid sustained-beam binding");
            sustained.push_back({line,std::string(a[0]),spec});
        }else if(key=="flight-capsule"){
            std::array<std::string_view,8> a;BorgAreaReceiver shape;
            shape.kind=BorgAreaReceiverKind::Capsule;
            if(flight_capsules.size()>=kBorgBattleAttacks*kBorgSwingVolumes||
               !split_fields(value,&a)||!id(a[0])||!scalar(a[7],.01f,1000,&shape.radius))
                return fail("invalid flight capsule");
            for(unsigned i=0;i<3;++i)
                if(!scalar(a[1+i],-500,500,&shape.first[i])||!scalar(a[4+i],-500,500,&shape.last[i]))
                    return fail("invalid flight capsule coordinates");
            if(!borg_area_receiver_valid(shape))return fail("invalid flight capsule axis");
            flight_capsules.emplace_back(line,std::string(a[0]),shape);
        }else if(key=="socket-retirement"){
            std::array<std::string_view,2> a;u16 visits=0;
            if(socket_returns.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,kBorgActorContactReturnLimit,&visits))return fail("invalid socket retirement");
            socket_returns.emplace_back(line,std::string(a[0]),u8(visits));
        }else if(key=="socket-guidance"){
            std::array<std::string_view,5> a;BorgBattleGuidance spec;
            auto& s=spec.socket.emplace();u16 period=0;
            auto fields=value;
            if(fields.ends_with("|warn")){fields.remove_suffix(5);s.warn=true;}
            if(guidance.size()>=kBorgBattleAttacks||!split_fields(fields,&a)||!id(a[0])||
               !scalar(a[1],.01f,180,&s.degrees)||!number(a[2],1,127,&period)||!scalar(a[3],0,10000,&s.clearance)||
               !scalar(a[4],1,40000,&s.lock_range))
                return fail("invalid socket guidance");
            s.period=u8(period);spec.target=BorgGuidanceTarget::Tracking;
            guidance.push_back({line,std::string(a[0]),spec});
        }else if(key=="guidance"){
            std::array<std::string_view,4> a;BorgBattleGuidance spec;
            if(guidance.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               (a[1]!="snapshot"&&a[1]!="tracking")||!scalar(a[2],.001f,1.f,&spec.turn)||
               !number(a[3],1,600,&spec.ticks))return fail("invalid guidance target, turn limit or window");
            spec.target=a[1]=="snapshot"?BorgGuidanceTarget::Snapshot:BorgGuidanceTarget::Tracking;
            guidance.push_back({line,std::string(a[0]),spec});
        }else if(key=="return-stock"){
            std::array<std::string_view,2> a;
            if(returns.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               (a[1]!="actor"&&a[1]!="floor"&&a[1]!="stage"&&a[1]!="expiry"&&a[1]!="remote"&&a[1]!="expiry-or-proximity"))
                return fail("invalid stock-return disposition");
            returns.push_back({line,std::string(a[0]),a[1]=="actor"?BorgProjectileReturn::Actor:
                 a[1]=="floor"?BorgProjectileReturn::Floor:a[1]=="expiry"?BorgProjectileReturn::Expiry:
                 a[1]=="expiry-or-proximity"?BorgProjectileReturn::ExpiryOrProximity:
                a[1]=="stage"?BorgProjectileReturn::Stage:BorgProjectileReturn::Remote});
        }else if(key=="projectile-placement"){
            std::array<std::string_view,3> a;u16 hp=0;
            if(placements.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               a[1]!="dual-role-v1"||!number(a[2],1,kBorgPlacementHpMax,&hp))return fail("invalid projectile-placement binding");
            placements.push_back({line,std::string(a[0]),hp});
        }else if(key=="placement-hit"){
            if(placements.size()>=kBorgBattleAttacks||!id(value))return fail("invalid placement-hit binding");
            placements.push_back({line,std::string(value),0});
        }else if(key=="placement-command"){
            std::array<std::string_view,4> a;
            if(placement_command||!split_fields(value,&a)||a[0]!="x"||!id(a[1])||!id(a[2])||a[3]!="first-placed-v1")
                return fail("invalid placement-command binding");
            placement_command=PlacementCommandRef{line,std::string(a[1]),std::string(a[2])};
        }else if(key=="placement-terminal-area"){
            std::array<std::string_view,7> a;BorgPlacementTerminalArea spec;
            auto& clock=spec.clock;
            std::optional<BorgPlacementAreaTrigger> trigger;
            if(placement_areas.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !(trigger=borg_placement_area_trigger(a[1]))||!scalar(a[2],0,1200,&clock.value)||
               !scalar(a[3],.01f,100,&clock.gain)||!scalar(a[4],.01f,1200,&clock.cap)||!borg_placement_area_clock_valid(clock)||
               !number(a[5],1,60,&spec.queries)||!number(a[6],1,10000,&spec.damage))
                return fail("invalid placement-terminal-area binding");
            spec.trigger=*trigger;
            placement_areas.push_back({line,std::string(a[0]),spec});
        }else if(key=="placement-terminal-area-scaled"){
            std::array<std::string_view,8> a;BorgPlacementTerminalArea spec;
            auto& clock=spec.clock;
            std::optional<BorgPlacementAreaTrigger> trigger;
            if(placement_areas.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !(trigger=borg_placement_area_trigger(a[1]))||!scalar(a[2],1,1200,&clock.base_radius)||
               !scalar(a[3],0,8,&clock.value)||!scalar(a[4],.0001f,8,&clock.gain)||!scalar(a[5],.0001f,8,&clock.cap)||
               !borg_placement_area_clock_valid(clock)||!number(a[6],1,60,&spec.queries)||!number(a[7],1,10000,&spec.damage))
                return fail("invalid placement-terminal-area-scaled binding");
            spec.trigger=*trigger;
            placement_areas.push_back({line,std::string(a[0]),spec});
        }else if(key=="placement-sounds"){
            std::array<std::string_view,3> a;
            if(placement_sounds||!split_fields(value,&a)||!id(a[0])||
               !borg_package_asset_path_valid(a[1])||!borg_package_asset_path_valid(a[2]))
                return fail("invalid or duplicate placement sounds");
            placement_sounds=PlacementSoundRef{line,std::string(a[0]),{std::string(a[1]),std::string(a[2])}};
        }else if(key=="placement-terminal-area-tail"){
            std::array<std::string_view,2> a;u16 delay=0;
            if(placement_area_tails.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],2,kBorgPlacementAreaTailMax,&delay))return fail("invalid placement-terminal-area-tail binding");
            placement_area_tails.push_back({line,std::string(a[0]),delay});
        }else if(key=="placement-terminal-area-hit"){
            std::array<std::string_view,3> a;u16 damage=0;
            if(placement_area_hits.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               a[1]!="owned"||!number(a[2],1,kBorgPlacementHpMax,&damage))return fail("invalid placement-terminal-area-hit binding");
            placement_area_hits.push_back({line,std::string(a[0]),damage});
        }else if(key=="placement-terminal-area-friendly"){
            std::array<std::string_view,3> a;BorgPlacementAreaFriendly friendly;
            if(placement_area_friendly.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,10000,&friendly.self_damage)||!number(a[2],0,10000,&friendly.ally_damage)||!friendly.enabled())
                return fail("invalid placement-terminal-area-friendly binding");
            placement_area_friendly.push_back({line,std::string(a[0]),friendly});
        }else if(key=="placement-terminal-area-body"){
            std::array<std::string_view,2> a;
            if(placement_area_bodies.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||a[1]!="pose-v1")
                return fail("invalid placement-terminal-area-body binding");
            placement_area_bodies.push_back({line,std::string(a[0])});
        }else if(key=="placement-terminal-area-amount"){
            std::array<std::string_view,5> a;
            BorgPlacementAreaAmount amount;
            if(placement_area_amounts.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               a[1]!="ordered-v1"||!scalar(a[2],0,16,&amount.carrier_relative)||
               (a[3]!="tier"&&a[3]!="tier-exempt")||(a[4]!="quarter"&&a[4]!="quarter-exempt"))
                return fail("invalid placement-terminal-area-amount binding");
            amount.tier_exempt=a[3]=="tier-exempt";amount.quarter_exempt=a[4]=="quarter-exempt";
            placement_area_amounts.push_back({line,std::string(a[0]),amount});
        }else if(key=="placement-terminal-area-reaction"){
            std::array<std::string_view,7> fixed;
            std::array<std::string_view,8> origin;
            const bool from_origins=split_fields(value,&origin);
            const auto* a=from_origins?origin.data():fixed.data();
            constexpr auto invalid="invalid placement-terminal-area-reaction binding";
            if(placement_area_reactions.size()>=kBorgBattleAttacks||
               (!from_origins&&!split_fields(value,&fixed))||
               a[1]!=(from_origins?"above-floor-origin-v1":"above-floor-v1"))
                return fail(invalid);
            BorgPlacementAreaReaction spec;
            if(from_origins){
                auto& offsets=spec.origin_angles.emplace();
                if(!signed_byte(a[3],&offsets.yaw)||!signed_byte(a[4],&offsets.pitch))return fail(invalid);
            }else if(!scalar(a[3],1,89,&spec.elevation))return fail(invalid);
            const unsigned rate=from_origins?5:4;
            if(!id(a[0])||!scalar(a[2],1,80,&spec.magnitude)||!scalar(a[rate],0,10,&spec.planar_loss)||
               !scalar(a[rate+1],.25f,10,&spec.gravity)||!scalar(a[rate+2],1,80,&spec.max_fall_speed))return fail(invalid);
            placement_area_reactions.push_back({line,std::string(a[0]),spec});
        }else if(key=="placement-terminal-area-reaction-pose"){
            std::array<std::string_view,3> a;
            u16 ticks=0;
            if(placement_area_reaction_poses.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               a[1]!="retained-local-v1"||!number(a[2],1,kBorgAreaRetainedPoseMax,&ticks))
                return fail("invalid placement-terminal-area-reaction-pose binding");
            placement_area_reaction_poses.push_back({line,std::string(a[0]),u8(ticks)});
        }else if(key=="push-weight"){
            if(next.push_weight||!scalar(value,0,1e7f,&next.push_weight.emplace()))return fail("invalid or duplicate push weight");
        }else if(key=="stage-body"){
            std::array<std::string_view,3> a;BorgStageBody spec;
            if(next.stage_body||!split_fields(value,&a)||!scalar(a[0],-500,500,&spec.sole)||
               !scalar(a[1],1,100000,&spec.limit)||!scalar(a[2],.01f,1000,&spec.query_height))
                return fail("invalid or duplicate stage body");
            next.stage_body=spec;
        }else if(key=="push-sphere"||key=="push-capsule"||key=="wall-sphere"){
            std::array<std::string_view,5> sphere;
            std::array<std::string_view,8> capsule;
            const bool segment=key=="push-capsule",wall=key=="wall-sphere";
            auto& parts=wall?next.wall_spheres:next.push_volumes;
            if(parts.size()>=(wall?kBorgWallSpheres:kBorgAreaReceivers)||
               !(segment?split_fields(value,&capsule):split_fields(value,&sphere)))return fail("invalid body volume extent");
            const auto* a=segment?capsule.data():sphere.data();
            BorgAreaReceiver shape;u16 bone=0;
            if(wall&&a[0]=="root")shape.collider_root_y=0;
            else if(!number(a[0],0,31,&bone))return fail("invalid body volume bone");
            shape.bone=u8(bone);
            for(unsigned i=0;i<3;++i)
                if(!scalar(a[i+1],-500,500,&shape.first[i])||
                   (segment&&!scalar(a[i+4],-500,500,&shape.last[i])))return fail("invalid body volume point");
            if(segment)shape.kind=BorgAreaReceiverKind::Capsule;
            if(!scalar(a[segment?7:4],.01f,1000,&shape.radius)||!borg_area_receiver_valid(shape))
                return fail("invalid body volume geometry");
            parts.push_back(shape);
        }else if(key=="area-receiver-sphere"||key=="area-receiver-capsule"||key=="area-receiver-root-sphere"){
            std::array<std::string_view,6> sphere;
            std::array<std::string_view,9> capsule;
            const bool segment=key=="area-receiver-capsule";
            if(next.area_receivers.size()>=kBorgAreaReceivers||
               !(segment?split_fields(value,&capsule):split_fields(value,&sphere)))return fail("invalid area receiver extent");
            const auto* a=segment?capsule.data():sphere.data();
            BorgAreaReceiver shape;
            if(key=="area-receiver-root-sphere"){
                f32 offset=0;
                if(!scalar(a[0],-500,500,&offset))return fail("invalid area receiver collider-root offset");
                shape.collider_root_y=offset;
            }else{
                u16 bone=0;
                if(!number(a[0],0,31,&bone))return fail("invalid area receiver bone");
                shape.bone=u8(bone);
            }
            for(unsigned i=0;i<3;++i)
                if(!scalar(a[i+1],-500,500,&shape.first[i])||
                   (segment&&!scalar(a[i+4],-500,500,&shape.last[i])))return fail("invalid area receiver point");
            if(segment)shape.kind=BorgAreaReceiverKind::Capsule;
            const unsigned radius=segment?7:4;
            if(!scalar(a[radius],.01f,1000,&shape.radius)||!scalar(a[radius+1],0,1000,&shape.broad_padding)||
               !borg_area_receiver_valid(shape))return fail("invalid area receiver geometry");
            next.area_receivers.push_back(shape);
        }else if(key=="placement-shape"){
            std::array<std::string_view,3> a;f32 threshold=0;
            if(placement_shapes.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               a[1]!="swept-sphere-v1"||!scalar(a[2],.01f,32.f,&threshold))
                return fail("invalid placement-shape binding");
            placement_shapes.push_back({line,std::string(a[0]),threshold});
        }else if(key=="placement-flight"){
            std::array<std::string_view,8> a;BorgPlacementFlight spec;
            if(placement_flights.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               a[1]!="speed-first-bob-v1"||!scalar(a[2],.01f,20.f,&spec.deceleration)||
               !number(a[3],0,65535,&spec.initial_phase)||!number(a[4],1,4096,&spec.phase_step)||
               !scalar(a[5],.01f,300.f,&spec.amplitude)||!scalar(a[6],0,500.f,&spec.floor_margin)||
               !scalar(a[7],.001f,10.f,&spec.anchor_fall))return fail("invalid placement-flight binding");
            placement_flights.push_back({line,std::string(a[0]),spec});
        }else if(key=="placement-launch"||key=="placement-launch-even"){
            std::array<std::string_view,7> a;BorgBattlePlacementLaunch spec;
            u16 point=0,direction=0;
            if(placement_launches.size()>=2*kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,31,&point)||!number(a[5],0,31,&direction)||
               a[6].empty()||a[6].size()>6)return fail("invalid placement-launch binding");
            for(unsigned i=0;i<3;++i)if(!scalar(a[i+2],-500,500,&spec.local_point[i]))
                return fail("invalid placement-launch point");
            int yaw=0;
            const auto [end,err]=std::from_chars(a[6].data(),a[6].data()+a[6].size(),yaw);
            if(err!=std::errc{}||end!=a[6].data()+a[6].size()||yaw< -32768||yaw>32767)
                return fail("invalid placement-launch yaw");
            spec.point_bone=u8(point);spec.direction_bone=u8(direction);spec.yaw=s16(yaw);
            placement_launches.push_back({line,std::string(a[0]),spec,key=="placement-launch-even"});
        }else if(key=="projectile-speed-ramp"||key=="projectile-spatial-ramp"){
            std::array<std::string_view,3> a;BorgProjectileSpeedRamp ramp;
            ramp.spatial=key=="projectile-spatial-ramp";
            if(speed_ramps.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],.01f,20.f,&ramp.gain)||!scalar(a[2],1.f,ramp.spatial?160.f:140.f,&ramp.cap))
                return fail("invalid projectile-speed-ramp");
            speed_ramps.push_back({line,std::string(a[0]),ramp});
        }else if(key=="ballistic-aim"){
            std::array<std::string_view,2> a;f32 cap=0;
            if(ballistic_aims.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],.01f,1.4f,&cap))
                return fail("invalid ballistic-aim binding");
            ballistic_aims.push_back({line,std::string(a[0]),cap});
        }else if(key=="ballistic-gravity-refit"){
            std::array<std::string_view,5> a;BorgProjectileGravityRefit spec;
            if(gravity_refits.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,60,&spec.interval)||!scalar(a[2],0,8,&spec.minimum)||
               !scalar(a[3],spec.minimum,8,&spec.maximum)||!scalar(a[4],.01f,8,&spec.step))
                return fail("invalid ballistic-gravity-refit binding");
            gravity_refits.push_back({line,std::string(a[0]),spec});
        }else if(key=="size-contact"){
            std::array<std::string_view,2> a;s16 steps=0;
            if(size_contacts.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !signed_half(a[1],&steps)||steps<-2||steps>2||!steps)return fail("invalid size contact");
            size_contacts.push_back({line,std::string(a[0]),s8(steps)});
        }else if(key=="size-carrier"){
            std::array<std::string_view,8> a;BorgSizeCarrier spec;
            u16 refresh=0,hold=0;
            if(size_carriers.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||a[1]!="sphere-sweep-v1"||
               !scalar(a[2],.01f,140.f,&spec.max_speed)||!scalar(a[3],.01f,20.f,&spec.gain)||
               !scalar(a[4],0,45,&spec.turn_degrees)||!number(a[5],1,60,&refresh)||
               !scalar(a[6],0,1000,&spec.stop_clearance)||!number(a[7],1,kBorgActorContactReturnLimit,&hold))
                return fail("invalid size-carrier binding");
            spec.refresh_period=u8(refresh);spec.return_visits=u8(hold);
            size_carriers.push_back({line,std::string(a[0]),spec});
        }else if(key=="size-recipient-effect"){
            std::array<std::string_view,13> a;BorgSizeRecipientEffect spec;
            u16 bone=0,delay=0,first_life=0,second_life=0;
            if(size_recipient_effects.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||a[1]!="two-wave-v1"||
               !number(a[2],0,31,&bone)||!number(a[6],0,255,&spec.first_record)||!number(a[7],0,255,&spec.second_record)||
               !number(a[8],1,400,&spec.scale_percent)||!number(a[9],1,127,&delay)||
               !number(a[10],delay,127,&first_life)||!number(a[11],1,127,&second_life)||!scalar(a[12],1,200,&spec.side))
                return fail("invalid size-recipient-effect binding");
            for(unsigned i=0;i<3;++i)if(!scalar(a[i+3],-500,500,&spec.local[i]))return fail("invalid recipient effect offset");
            spec.bone=u8(bone);spec.delay=u8(delay);spec.first_life=u8(first_life);spec.second_life=u8(second_life);
            size_recipient_effects.push_back({line,std::string(a[0]),spec});
        }else if(key=="actor-contact"){
            std::array<std::string_view,2> a;
            if(passes.size()>=kBorgBattleAttacks)return fail("too many actor-contact policies");
            if(split_fields(value,&a)&&id(a[0])&&(a[1]=="ignore"||a[1]=="continue-once-per-actor"))
                passes.push_back({line,std::string(a[0]),a[1]=="continue-once-per-actor",0});
            else{
                std::array<std::string_view,3> hold;u16 visits=0;
                if(!split_fields(value,&hold)||!id(hold[0])||hold[1]!="stop-and-hold-slot"||
                   !number(hold[2],1,kBorgActorContactReturnLimit,&visits))
                    return fail("unsupported actor-contact policy");
                passes.push_back({line,std::string(hold[0]),false,u8(visits)});
            }
        }else if(key=="action-sound"){
            std::array<std::string_view,2> a;
            if(!split_fields(value,&a)||!id(a[0])||!borg_package_asset_path_valid(a[1]))
                return fail("invalid action-sound move or path");
            action_sounds.push_back({line,{std::string(a[0]),std::string(a[1])}});
        }else if(key=="contact-sound-band"){
            u16 band=0;
            if(next.contact_sound_band||!number(value,0,kBorgContactSoundBands-1,&band))
                return fail("invalid or duplicate contact sound band");
            next.contact_sound_band=u8(band);
        }else if(key=="contact-sound"){
            std::array<std::string_view,5> a;u16 band=0,lane=0;
            if(contact_sounds.size()>=kBorgBattleMoves*kBorgContactSoundBands||!split_fields(value,&a)||
               !id(a[0])||!number(a[1],0,kBorgContactSoundBands-1,&band)||
               !number(a[2],0,kBorgContactSoundLanes-1,&lane)||
               !borg_package_asset_path_valid(a[3])||!borg_package_asset_path_valid(a[4]))
                return fail("invalid contact sound move, band, lane or path");
            contact_sounds.push_back({line,std::string(a[0]),u8(band),
                                      {u8(lane),{std::string(a[3]),std::string(a[4])}}});
        }else if(key=="ground-entry-sound"){
            std::array<std::string_view,2> a;
            if(!split_fields(value,&a)||!borg_package_asset_path_valid(a[1]))return fail("invalid ground entry sound path");
            const auto cue=std::find(kBorgGroundEntries.begin(),kBorgGroundEntries.end(),a[0]);
            if(cue==kBorgGroundEntries.end())return fail("unknown ground entry sound trigger");
            auto& path=next.ground_entry_sound[cue-kBorgGroundEntries.begin()];
            if(!path.empty())return fail("duplicate ground entry sound");
            path=a[1];
        }else if(key=="movement-sound"){
            std::array<std::string_view,2> a;
            if(!split_fields(value,&a)||!borg_package_asset_path_valid(a[1]))return fail("invalid movement-sound path");
            const auto cue=std::find(kBorgMovementCueNames.begin(),kBorgMovementCueNames.end(),a[0]);
            if(cue==kBorgMovementCueNames.end())return fail("unknown movement sound trigger");
            auto& sound=next.movement_sound[cue-kBorgMovementCueNames.begin()];
            if(!sound.empty())return fail("duplicate movement sound binding");
            sound=a[1];
        }else if(key=="movement-effect"){
            std::array<std::string_view,9> a;BorgMovementFx spec;u16 bone=0,life=0;
            if(next.movement_fx.size()>=kBorgBattleMovementFx||!split_fields(value,&a)||!id(a[0])||
               index(next.movement_fx,a[0])!=next.movement_fx.size()||
               (a[1]!="takeoff"&&a[1]!="air-jump"&&a[1]!="landing"&&a[1]!="rise")||
               (a[2]!="jet"&&a[2]!="puff")||!number(a[3],0,31,&bone)||
               !scalar(a[4],-500,500,&spec.local[0])||!scalar(a[5],-500,500,&spec.local[1])||
               !scalar(a[6],-500,500,&spec.local[2])||!number(a[7],1,180,&spec.size)||!number(a[8],0,60,&life))
                return fail("invalid movement-effect binding");
            spec.id=a[0];spec.event=a[1]=="takeoff"?BorgMovementCue::Takeoff:a[1]=="air-jump"?BorgMovementCue::AirJump:
                a[1]=="landing"?BorgMovementCue::Landing:BorgMovementCue::Rise;
            spec.style=a[2]=="jet"?BorgMovementLook::Jet:BorgMovementLook::Puff;spec.bone=u8(bone);spec.duration=u8(life);
            next.movement_fx.push_back(std::move(spec));
        }else if(key=="release-sound"){
            std::array<std::string_view,3> a;u16 frame=0;
            if(release_sounds.size()>=kBorgReleaseSounds||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,600,&frame)||!borg_package_asset_path_valid(a[2]))return fail("invalid release sound binding");
            release_sounds.push_back({line,std::string(a[0]),std::string(a[2]),frame});
        }else if(key=="launch-sound"){
            std::array<std::string_view,2> a;
            if(launch_sounds.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!borg_package_asset_path_valid(a[1]))
                return fail("invalid launch-sound projectile or path");
            launch_sounds.push_back({line,std::string(a[0]),std::string(a[1])});
        }else if(key=="origin"){
            std::array<std::string_view,6> a;BorgBattleSocket spec;u16 bone=0;
            if(sockets.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!number(a[1],0,31,&bone)||
               !scalar(a[2],-500,500,&spec.local[0])||!scalar(a[3],-500,500,&spec.local[1])||!scalar(a[4],-500,500,&spec.local[2])||
               (a[5]!="fixed"&&a[5]!="target-height"))
                return fail("invalid launch bone or local offset");
            spec.bone=u8(bone);spec.aim_height=a[5]=="target-height";sockets.push_back({line,std::string(a[0]),spec});
        }else if(key=="projectile-animation"){
            std::array<std::string_view,4> a;BorgProjectileAnimation spec;u16 pulse=0;
            if(animations.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],-2,2,&spec.spin)||!number(a[2],0,240,&spec.pulse_period)||!number(a[3],0,75,&pulse)||
               (bool(spec.pulse_period)!=bool(pulse)))return fail("invalid projectile animation");
            spec.pulse_percent=u8(pulse);animations.push_back({line,std::string(a[0]),spec});
        }else if(key=="part-motion"){
            std::array<std::string_view,5> a;BorgBattlePartMotion spec;u16 bone=0;
            if(part_motions.size()>=kBorgBattleMoves*kBorgBattlePartAnimations||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,31,&bone)||!clip(a[2],&spec.clip)||!number(a[3],0,600,&spec.first)||
               !number(a[4],2,240,&spec.count))return fail("invalid part-motion binding");
            spec.bone=u8(bone);part_motions.push_back({line,std::string(a[0]),spec});
        }else if(key=="part-spin"){
            std::array<std::string_view,5> a;BorgBattlePartSpin spec;u16 bone=0;
            if(spins.size()>=kBorgBattleMoves*kBorgBattlePartAnimations||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,31,&bone)||(a[2]!="x"&&a[2]!="y"&&a[2]!="z")||
               !number(a[3],2,240,&spec.period)||(a[4]!="forward"&&a[4]!="reverse"))
                return fail("invalid part-spin bone, axis or period");
            spec.bone=u8(bone);spec.axis=a[2]=="x"?0:a[2]=="y"?1:2;spec.reverse=a[4]=="reverse";
            spins.push_back({line,std::string(a[0]),spec});
        }else if(key=="part-swap-bone"){
            std::array<std::string_view,3> a;u16 bone=0;
            if(part_bones.size()>=kBorgBattleMoves*kBorgBattlePartSlots||!split_fields(value,&a)||
               !id(a[0])||!id(a[1])||!number(a[2],0,31,&bone))return fail("invalid part-swap-bone binding");
            part_bones.push_back({line,std::string(a[0]),std::string(a[1]),u8(bone)});
        }else if(key=="part-hierarchy"){
            u16 record=0;
            if(next.static_part_hierarchies.size()>=kBorgBattlePartRecords||!number(value,1,255,&record)||
               std::find(next.static_part_hierarchies.begin(),next.static_part_hierarchies.end(),record)!=next.static_part_hierarchies.end())
                return fail("invalid or duplicate static part hierarchy");
            next.static_part_hierarchies.push_back(record);
        }else if(key=="part-mount-spin"){
            std::array<std::string_view,4> a;BorgBattlePartSpin spin;
            if(mount_spins.size()>=kBorgBattlePartSlots||!split_fields(value,&a)||!id(a[0])||
               (a[1]!="x"&&a[1]!="y"&&a[1]!="z")||!number(a[2],2,240,&spin.period)||(a[3]!="forward"&&a[3]!="reverse"))
                return fail("invalid part mount spin");
            spin.axis=a[1]=="x"?0:a[1]=="y"?1:2;spin.reverse=a[3]=="reverse";
            mount_spins.push_back({line,std::string(a[0]),spin});
        }else if(key=="part-basis"){
            std::array<std::string_view,2> a;
            constexpr std::array bases{"bone","world-zyx","bone-zyx","parent-aligned","parent-average"};
            if(part_bases.size()>=kBorgBattlePartSlots||!split_fields(value,&a)||!id(a[0]))
                return fail("invalid part-basis");
            const auto basis=std::find(bases.begin()+1,bases.end(),a[1]);
            if(basis==bases.end())return fail("invalid part-basis");
            part_bases.push_back({line,std::string(a[0]),BorgPartBasis(basis-bases.begin())});
        }else if(key=="part-turn-start"){
            std::array<std::string_view,4> a;std::array<s16,3> start{};
            if(turn_starts.size()>=kBorgBattlePartSlots||!split_fields(value,&a)||!id(a[0]))return fail("invalid turn start");
            for(unsigned i=0;i<3;++i)if(!signed_half(a[i+1],&start[i]))return fail("invalid turn start angle");
            if(start==std::array<s16,3>{})return fail("redundant turn start");
            turn_starts.push_back({line,std::string(a[0]),start});
        }else if(key=="part-placement"){
            std::array<std::string_view,3> a;BorgPlacementPart rule;
            if(placement_parts.size()>=2||!split_fields(value,&a)||!id(a[0])||(a[1]!="odd"&&a[1]!="even")||
               !scalar(a[2],.001f,1,&rule.growth))return fail("invalid part-placement binding");
            rule.parity=u8(a[1]=="odd");
            placement_parts.push_back({line,std::string(a[0]),rule});
        }else if(key=="part-turn"){
            std::array<std::string_view,4> a;std::array<u16,3> step{};
            if(part_turns.size()>=kBorgBattlePartSlots||!split_fields(value,&a)||!id(a[0]))return fail("invalid part-turn slot");
            for(unsigned axis=0;axis<3;++axis)
                if(!number(a[1+axis],0,8192,&step[axis]))return fail("invalid part-turn step");
            if(step==std::array<u16,3>{})return fail("part-turn requires a nonzero step");
            part_turns.push_back({line,std::string(a[0]),step});
        }else if(key=="part-pose"||key=="part-swap-pose"){
            std::array<std::string_view,7> a;
            std::array<std::string_view,8> b;
            const bool swap=key=="part-swap-pose";
            if(part_poses.size()>=(kBorgBattleMoves+1)*kBorgBattlePartSlots||
               !(swap?split_fields(value,&b):split_fields(value,&a)))return fail("invalid part-pose fields");
            const auto* fields=swap?b.data()+1:a.data();
            if(!id(fields[0])||(swap&&!id(b[0])))return fail("invalid part-pose target");
            BorgBattlePartPose pose;
            for(unsigned axis=0;axis<3;++axis)
                if(!scalar(fields[1+axis],-1000,1000,&pose.offset[axis])||!scalar(fields[4+axis],-180,180,&pose.degrees[axis]))
                    return fail("invalid part-pose offset or angle");
            part_poses.push_back({line,swap?std::string(b[0]):std::string{},std::string(fields[0]),pose});
        }else if(key=="part-material"){
            std::array<std::string_view,5> a;BorgBattlePartMaterial spec;
            if(next.part_materials.size()>=kBorgBattlePartRecords||!split_fields(value,&a)||
               !number(a[0],1,255,&spec.record)||!number(a[1],0,255,&spec.clip)||
               !number(a[2],0,600,&spec.first)||!number(a[3],spec.first,600,&spec.last)||
               (a[4]!="once"&&a[4]!="loop"&&a[4]!="sample"))return fail("invalid part-material binding");
            spec.playback=a[4]=="loop"?BorgPartMaterialPlayback::Loop:a[4]=="sample"?BorgPartMaterialPlayback::Sample:BorgPartMaterialPlayback::Once;
            next.part_materials.push_back(spec);
        }else if(key=="part-record"){
            std::array<std::string_view,3> a;BorgBattlePartSlot part;u16 bone=0;
            if(next.part_slots.size()>=kBorgBattlePartSlots||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,31,&bone)||!number(a[2],0,255,&part.record))
                return fail("invalid part-record slot");
            part.id=a[0];part.bone=u8(bone);next.part_slots.push_back(std::move(part));
        }else if(key=="part-swap"){
            std::array<std::string_view,5> a;BorgBattlePartSwap spec;
            std::string_view stock;
            auto fields=value;
            if(std::count(value.begin(),value.end(),'|')==5){
                const auto last=value.rfind('|');
                stock=value.substr(last+1);fields=value.substr(0,last);
                if(!id(stock))return fail("invalid part-swap stock");
            }
            if(swaps.size()>=kBorgBattleMoves*kBorgBattlePartSlots||!split_fields(fields,&a)||!id(a[0])||!id(a[1])||
               !number(a[2],0,600,&spec.first)||!number(a[3],spec.first,600,&spec.last)||!number(a[4],0,255,&spec.record))
                return fail("invalid part-swap window");
            swaps.push_back({line,std::string(a[0]),std::string(a[1]),spec,std::string(stock)});
        }else if(key=="part-scroll"){
            std::array<std::string_view,5> a;BorgBattlePartScroll spec;u16 bone=0;
            if(scrolls.size()>=kBorgBattleMoves*kBorgBattlePartAnimations||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,31,&bone)||(a[2]!="u"&&a[2]!="v")||!number(a[3],2,240,&spec.period)||
               (a[4]!="forward"&&a[4]!="reverse"))return fail("invalid part-scroll binding");
            spec.bone=u8(bone);spec.axis=a[2]=="u"?0:1;spec.reverse=a[4]=="reverse";
            scrolls.push_back({line,std::string(a[0]),spec});
        }else if(key=="impact-sound"){
            std::array<std::string_view,3> a;
            if(impact_sounds.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               (a[1]!="actor"&&a[1]!="floor"&&a[1]!="stage")||!borg_package_asset_path_valid(a[2]))
                return fail("invalid impact sound");
            const auto lane=a[1]=="floor"?BorgImpactLane::Floor:a[1]=="stage"?BorgImpactLane::Stage:BorgImpactLane::Actor;
            impact_sounds.push_back({line,std::string(a[0]),{lane,std::string(a[2])}});
        }else if(key=="trail-atlas"){
            std::array<std::string_view,2> paths;
            if(!next.trail_atlas.empty()||!split_fields(value,&paths)||!borg_package_asset_path_valid(paths[0])||
               !borg_package_asset_path_valid(paths[1])||paths[0]==paths[1])return fail("invalid or duplicate trail atlas");
            next.trail_atlas=paths[0];next.trail_pictures=paths[1];
        }else if(key=="impact-record-bank"){
            if(!next.impact_record_bank.empty()||!borg_package_asset_path_valid(value))return fail("invalid or duplicate impact record archive");
            next.impact_record_bank=value;
        }else if(key=="area-visual-split-bank"){
            if(!next.area_visual_split_bank.empty()||!borg_package_asset_path_valid(value))
                return fail("invalid or duplicate split area archive");
            next.area_visual_split_bank=value;
        }else if(key=="contact-impact-receive"){
            if(next.contact_impact_receive||value!="normal")return fail("invalid or duplicate contact impact receiver");
            next.contact_impact_receive=true;
        }else if(key=="contact-impact"){
            std::array<std::string_view,5> a;u16 team=0;BorgContactImpactLayer spec;
            if(contact_impacts.size()>=kBorgBattleMoves*2*kBorgContactImpactLayers||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,1,&team)||!number(a[2],1,255,&spec.record)||
               !number(a[3],1,400,&spec.scale_percent)||!number(a[4],1,120,&spec.ticks))
                return fail("invalid contact impact layer");
            contact_impacts.push_back({line,std::string(a[0]),u8(team),spec});
        }else if(key=="contact-pose-hold-receive"){
            if(next.contact_pose_hold_receive||value!="normal")return fail("invalid or duplicate contact pose hold receiver");
            next.contact_pose_hold_receive=true;
        }else if(key=="contact-pose-hold"){
            std::array<std::string_view,3> a;u16 ticks=0;
            if(contact_pose_holds.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,kBorgContactPoseHoldMax,&ticks)||(a[2]!="receiver"&&a[2]!="bodies"))
                return fail("invalid contact pose hold");
            contact_pose_holds.push_back({line,std::string(a[0]),{u8(ticks),a[2]=="bodies"}});
        }else if(key=="impact-record-growth"){
            std::array<std::string_view,2> a;u16 end=0;
            if(impact_record_growth.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!number(a[1],1,400,&end))
                return fail("invalid impact record growth");
            impact_record_growth.push_back({line,std::string(a[0]),end});
        }else if(key=="impact-record"){
            std::array<std::string_view,5> a;BorgImpactRecord spec;
            if(impact_records.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               (a[1]!="actor"&&a[1]!="floor"&&a[1]!="stage")||!number(a[2],1,255,&spec.record)||
               !number(a[3],1,400,&spec.scale_percent)||!number(a[4],1,120,&spec.ticks))return fail("invalid impact record");
            spec.lane=a[1]=="floor"?BorgImpactLane::Floor:a[1]=="stage"?BorgImpactLane::Stage:BorgImpactLane::Actor;
            impact_records.push_back({line,std::string(a[0]),spec});
        }else if(key=="projectile-record-trail"){
            std::array<std::string_view,5> a;BorgProjectileRecordTrail spec;u16 count=0,interval=0;
            if(record_trails.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,31,&spec.record)||!number(a[2],1,kBorgProjectileTrailSamples,&count)||
               !number(a[3],1,30,&interval)||!number(a[4],1,400,&spec.scale_percent))
                return fail("invalid projectile record trail");
            spec.count=u8(count);spec.interval=u8(interval);
            record_trails.push_back({line,std::string(a[0]),spec});
        }else if(key=="projectile-team-material"){
            std::array<std::string_view,3> a;std::array<u16,2> times;
            if(team_materials.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,255,&times[0])||!number(a[2],0,255,&times[1])||times[0]==times[1])
                return fail("invalid friendly/opposing projectile material times");
            team_materials.push_back({line,std::string(a[0]),times});
        }else if(key=="projectile-spin-record"||key=="projectile-yaw-record"){
            std::array<std::string_view,4> a;BorgProjectileRecordLook spec;
            spec.launch_yaw=key=="projectile-yaw-record";
            if(record_looks.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,31,&spec.record)||!number(a[2],1,400,&spec.scale_percent)||
               !signed_half(a[3],&spec.spin_y)||!spec.spin_y)return fail("invalid spinning projectile record");
            record_looks.push_back({line,std::string(a[0]),spec});
        }else if(key=="projectile-record"||key=="projectile-heading-record"){
            std::array<std::string_view,3> a;BorgProjectileRecordLook spec;
            spec.velocity_basis=key=="projectile-heading-record";
            if(record_looks.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,31,&spec.record)||!number(a[2],1,400,&spec.scale_percent))
                return fail("invalid projectile record");
            record_looks.push_back({line,std::string(a[0]),spec});
        }else if(key=="look"){
            std::array<std::string_view,5> a;BorgProjectileLook spec;u16 r=0,g=0,b=0;
            if(looks.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!number(a[1],1,180,&spec.size)||
               !number(a[2],0,255,&r)||!number(a[3],0,255,&g)||!number(a[4],0,255,&b))
                return fail("invalid projectile visual size or color");
            spec.rgb={u8(r),u8(g),u8(b)};looks.push_back({line,std::string(a[0]),spec});
        }else if(key=="empty-anchors"){
            std::array<std::string_view,2> a;
            if(anchor_fallbacks.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!id(a[1]))
                return fail("invalid empty-anchor fallback");
            anchor_fallbacks.push_back({line,std::string(a[0]),std::string(a[1])});
        }else if(key=="plant-anchor"){
            std::array<std::string_view,2> a;
            if(stage_anchors.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||!id(a[1]))
                return fail("invalid stage anchor binding");
            stage_anchors.push_back({line,std::string(a[0]),std::string(a[1])});
        }else if(key=="on-hit"){
            std::array<std::string_view,4> modifier;
            std::array<std::string_view,3> pull;
            u16 amount=0,ticks=0;
            if(hits.size()>=kBorgBattleAttacks*2)return fail("hit-effect budget");
            if(split_fields(value,&modifier)&&id(modifier[0])&&modifier[1]=="walk-speed"&&
               number(modifier[2],25,200,&amount)&&number(modifier[3],1,600,&ticks))
                hits.push_back({line,std::string(modifier[0]),false,amount,ticks});
            else if(split_fields(value,&pull)&&id(pull[0])&&pull[1]=="pull-self"&&number(pull[2],1,kBorgBattlePullUnits,&amount))
                hits.push_back({line,std::string(pull[0]),true,amount,0});
            else if(split_fields(value,&modifier)&&id(modifier[0])&&modifier[1]=="rewind-recipient"&&id(modifier[2])&&
                    number(modifier[3],1,16,&amount)&&rewind_hits.size()<kBorgBattleAttacks)
                rewind_hits.push_back({line,std::string(modifier[0]),std::string(modifier[2]),u8(amount)});
            else return fail("unsupported or invalid hit effect");
        }else if(key=="move"){
            std::array<std::string_view,6> a;BorgBattleMove m;
            if(!split_fields(value,&a)||!id(a[0])||index(next.moves,a[0])!=next.moves.size()||next.moves.size()>=kBorgBattleMoves||
               (a[1]!="b"&&a[1]!="x")||!number(a[2],0,1024,&m.priority)||
               (a[3]!="any"&&a[3]!="grounded"&&a[3]!="airborne")||!number(a[4],2,600,&m.duration)||
               (a[5]!="none"&&!clip(a[5],&m.clip))||
               std::any_of(next.moves.begin(),next.moves.end(),[&](const auto& move){return move.priority==m.priority;}))
                return fail("invalid move or ambiguous priority");
            m.id=a[0];m.button=a[1]=="b"?BorgBattleButton::B:BorgBattleButton::X;
            m.static_pose=a[5]=="none";
            m.context=a[3]=="grounded"?BorgBattleContext::Grounded:a[3]=="airborne"?BorgBattleContext::Airborne:BorgBattleContext::Any;
            next.moves.push_back(std::move(m));
        }else if(key=="melee"){
            std::array<std::string_view,8> a;BorgBattleMelee shape;
            if(melee.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&shape.first)||!number(a[2],shape.first,599,&shape.last)||
               !scalar(a[3],1,220,&shape.reach)||!scalar(a[4],1,40,&shape.radius)||
               !scalar(a[5],-200,200,&shape.height)||!scalar(a[6],1,100,&shape.half_height)||
               !number(a[7],1,10000,&shape.damage))return fail("invalid melee window or geometry");
            melee.push_back({line,std::string(a[0]),shape});
        }else if(key=="contact-power"){
            std::array<std::string_view,2> a;u16 base=0;
            if(contact_powers.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,10000,&base))return fail("invalid contact power");
            contact_powers.push_back({line,std::string(a[0]),base});
        }else if(key=="contact-minimum"){
            std::array<std::string_view,2> a;
            if(contact_minimum_hp.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||a[1]!="1")
                return fail("contact-minimum needs a move and one HP");
            contact_minimum_hp.emplace_back(line,std::string(a[0]));
        }else if(key=="contact-tier"){
            std::array<std::string_view,3> a;u16 charge=0;
            if(contact_tiers.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,255,&charge)||(a[2]!="scale"&&a[2]!="bypass"))
                return fail("invalid contact tier");
            contact_tiers.push_back({line,std::string(a[0]),{u8(charge),a[2]=="scale"}});
        }else if(key=="contact-tier-reset"){
            std::array<std::string_view,2> a;u16 wear=0;
            if(contact_tier_reset_wear.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,255,&wear))return fail("invalid contact tier reset wear");
            contact_tier_reset_wear.push_back({line,std::string(a[0]),u8(wear)});
        }else if(key=="aim-lock"){
            std::array<std::string_view,2> a;u16 frame=0;
            if(aim_locks.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!number(a[1],0,599,&frame))
                return fail("invalid aim-lock marker");
            aim_locks.push_back({line,std::string(a[0]),frame});
        }else if(key=="pose-walk-aim"){
            std::array<std::string_view,9> a;BorgWalkAimPose spec;
            if(walk_aims.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !clip(a[1],&spec.clips[0])||!clip(a[2],&spec.clips[1])||!clip(a[3],&spec.clips[2])||
               !number(a[4],1,255,&spec.upper_blend)||!number(a[5],1,255,&spec.lower_blend)||
               !number(a[6],1,255,&spec.return_blend)||!number(a[7],1,16384,&spec.turn)||
               !number(a[8],16384,32767,&spec.limit))return fail("invalid walking aim pose");
            walk_aims.push_back({line,std::string(a[0]),spec});
        }else if(key=="throw-aim"){
            std::array<std::string_view,5> a;BorgThrowAim spec;
            auto fields=value;
            if(fields.ends_with("|retain")){fields.remove_suffix(7);spec.retain=true;}
            if(throw_aims.size()>=kBorgBattleMoves||!split_fields(fields,&a)||!id(a[0])||
               (a[1]!="-x"&&a[1]!="+x")||!scalar(a[2],1,180,&spec.degrees)||
               !number(a[3],1,32767,&spec.stationary_turn)||!number(a[4],1,120,&spec.budget))
                return fail("invalid throw aim");
            spec.negative_x=a[1]=="-x";
            throw_aims.push_back({line,std::string(a[0]),spec});
        }else if(key=="pose-both"){
            std::array<std::string_view,2> a;u16 duration=0;
            if(both_blends.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,255,&duration))return fail("invalid two-lane pose");
            both_blends.push_back({line,std::string(a[0]),duration});
        }else if(key=="pose-start"){
            std::array<std::string_view,2> a;u16 frame=0;
            if(starts.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!number(a[1],1,600,&frame))
                return fail("invalid pose start");
            starts.push_back({line,std::string(a[0]),frame});
        }else if(key=="pose-followup"){
            std::array<std::string_view,4> a;BorgBattlePoseFollowup spec;
            if(pose_followups.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&spec.frame)||!clip(a[2],&spec.clip)||!number(a[3],0,600,&spec.start))
                return fail("invalid pose follow-up");
            pose_followups.push_back({line,std::string(a[0]),spec});
        }else if(key=="pose-segment"){
            std::array<std::string_view,4> a;BorgBattlePoseSegment spec;
            if(!split_fields(value,&a)){
                std::array<std::string_view,6> extended;
                if(!split_fields(value,&extended)||(extended[4]!="hold"&&extended[4]!="advance")||
                   !number(extended[5],1,255,&spec.blend))return fail("invalid pose segment blend");
                spec.hold=extended[4]=="hold";
                std::copy_n(extended.begin(),4,a.begin());
            }
            if(pose_segments.size()>=kBorgBattleMoves*kBorgBattlePoseSegments||!id(a[0])||
               !number(a[1],0,599,&spec.start)||!clip(a[2],&spec.clip)||!number(a[3],0,600,&spec.start_frame))
                return fail("invalid pose segment");
            pose_segments.push_back({line,std::string(a[0]),spec});
        }else if(key=="shot-aim"){
            std::array<std::string_view,4> a;BorgShotAim spec;u16 joint=0;
            if(shot_aims.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,31,&joint)||!number(a[2],1,16384,&spec.turn)||!scalar(a[3],0,1,&spec.damping))
                return fail("invalid shot aim");
            spec.joint=u8(joint);shot_aims.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="shot-phases"){
            std::array<std::string_view,9> a;BorgShotPhases spec;
            if(shot_phases.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,600,&spec.turn_budget)||!number(a[5],1,600,&spec.fall_ticks)||
               !number(a[6],0,120,&spec.landing_recovery)||!scalar(a[7],.01f,8,&spec.gravity)||
               !scalar(a[8],0,1,&spec.retention))return fail("invalid shot phases");
            for(unsigned k=0;k<3;++k)if(!number(a[k+2],1,600,&spec.ends[k]))return fail("invalid shot clip end");
            shot_phases.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="shot-travel"){
            std::array<std::string_view,6> a;BorgShotTravel spec;
            if(shot_travel.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[4],.01f,140,&spec.fall_limit)||!scalar(a[5],.01f,4000,&spec.height))
                return fail("invalid shot travel");
            for(unsigned j=1;j<=3;++j)if(a[j]!="0"&&a[j]!="1")return fail("invalid shot travel context");
            spec.moving=a[1]=="1";spec.stepping=a[2]=="1";spec.airborne=a[3]=="1";
            shot_travel.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="shot-trail"){
            std::array<std::string_view,2> a;f32 speed=0;
            if(shot_trails.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!scalar(a[1],0,140,&speed))
                return fail("invalid shot trail");
            shot_trails.emplace_back(line,std::string(a[0]),speed);
        }else if(key=="full-body-action"){
            if(full_body_actions.size()>=kBorgBattleMoves||!id(value))return fail("invalid full-body action");
            full_body_actions.emplace_back(line,std::string(value));
        }else if(key=="attached-swing"){
            std::array<std::string_view,3> a;BorgAttachedSwing spec;
            if(attached_swings.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,127,&spec.extra_visits)||(a[2]!="none"&&!borg_package_asset_path_valid(a[2])))
                return fail("invalid attached swing");
            if(a[2]!="none")spec.hit_sound=a[2];
            attached_swings.emplace_back(line,std::string(a[0]),std::move(spec));
        }else if(key=="swing-volume"){
            std::array<std::string_view,12> a;
            BorgSwingVolume v;u16 bone=0,first=0;
            if(!split_fields(value,&a)){
                std::array<std::string_view,13> extended;
                u16 repeat=0;
                if(!split_fields(value,&extended)||!number(extended.back(),1,127,&repeat))
                    return fail("invalid swing repeat interval");
                std::copy_n(extended.begin(),a.size(),a.begin());
                v.repeat_ticks=u8(repeat);
            }
            if(swings.size()>=kBorgBattleMoves*kBorgBattleMeleeWindows*kBorgSwingVolumes||
               !id(a[0])||!number(a[1],1,599,&first)||
               !number(a[2],first,599,&v.last)||!number(a[4],0,31,&bone)||
               !scalar(a[11],.01f,1000,&v.shape.radius))return fail("invalid swing volume");
            v.shape.bone=u8(bone);
            if(a[3]=="capsule")v.shape.kind=BorgAreaReceiverKind::Capsule;
            else if(a[3]=="placed-sphere")v.placed=true;
            else if(a[3]!="sphere")return fail("unsupported swing volume kind");
            for(unsigned i=0;i<3;++i)
                if(!scalar(a[5+i],-500,500,&v.shape.first[i])||!scalar(a[8+i],-500,500,&v.shape.last[i]))
                    return fail("invalid swing coordinates");
            if(!borg_area_receiver_valid(v.shape))return fail("invalid swing geometry");
            swings.push_back({line,std::string(a[0]),first,v});
        }else if(key=="melee-window"){
            std::array<std::string_view,8> a;BorgBattleMelee shape;
            if(extra_melees.size()>=kBorgBattleMoves*kBorgBattleMeleeWindows||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&shape.first)||!number(a[2],shape.first,599,&shape.last)||
               !scalar(a[3],1,220,&shape.reach)||!scalar(a[4],1,240,&shape.radius)||
               !scalar(a[5],-200,200,&shape.height)||!scalar(a[6],1,220,&shape.half_height)||
               !number(a[7],1,10000,&shape.damage))return fail("invalid extra melee window");
            extra_melees.push_back({line,std::string(a[0]),shape});
        }else if(key=="melee-sphere"){
            std::array<std::string_view,7> a;BorgBattleMelee shape;
            if(extra_melees.size()>=kBorgBattleMoves*kBorgBattleMeleeWindows||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&shape.first)||!number(a[2],shape.first,599,&shape.last)||
               !scalar(a[3],1,240,&shape.radius)||!scalar(a[4],-200,200,&shape.height)||
               !scalar(a[5],1,240,&shape.half_height)||!number(a[6],1,10000,&shape.damage))
                return fail("invalid centered melee sphere");
            shape.centered=true;shape.reach=1;
            extra_melees.push_back({line,std::string(a[0]),shape});
        }else if(key=="combo-next"){
            std::array<std::string_view,3> a;
            if(combo_nexts.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!id(a[1]))
                return fail("invalid combo-next");
            ComboNextRef ref{line,std::string(a[0]),std::string(a[1]),0};
            if(!number(a[2],0,599,&ref.open))return fail("invalid combo-next open tick");
            combo_nexts.push_back(ref);
        }else if(key=="combo-next-hit"){
            std::array<std::string_view,3> a;
            if(combo_nexts.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!id(a[1]))
                return fail("invalid combo-next-hit");
            ComboNextRef ref{line,std::string(a[0]),std::string(a[1]),0,true};
            if(!number(a[2],0,599,&ref.open))return fail("invalid combo-next-hit open tick");
            combo_nexts.push_back(ref);
        }else if(key=="chain-only"){
            if(chain_only.size()>=kBorgBattleMoves||!id(value))return fail("invalid chain-only move");
            chain_only.emplace_back(line,std::string(value));
        }else if(key=="move-drive"){
            std::array<std::string_view,7> a;BorgBattleMoveDrive spec;
            if(move_drives.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,599,&spec.first)||!number(a[2],0,599,&spec.accelerate_ticks)||
               !number(a[3],0,599,&spec.decay_ticks)||!scalar(a[4],.01f,60,&spec.accel)||
               !scalar(a[5],1,140,&spec.cap)||!scalar(a[6],0,.99f,&spec.decay)||
               (!spec.accelerate_ticks&&!spec.decay_ticks))return fail("invalid move-drive");
            move_drives.push_back({line,std::string(a[0]),spec});
        }else if(key=="move-drive-decay-share"){
            std::array<std::string_view,2> a;f32 share=1;
            if(move_drive_shares.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],.01f,.99f,&share))return fail("invalid move-drive decay share");
            move_drive_shares.emplace_back(line,std::string(a[0]),share);
        }else if(key=="step-strike"){
            std::array<std::string_view,13> a;BorgStepStrike spec;
            if(step_strikes.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,16384,&spec.turn)||!number(a[2],2,120,&spec.aim_ticks)||
               !number(a[3],1,120,&spec.way_ticks)||!number(a[4],1,120,&spec.travel)||
               !scalar(a[5],0,1200,&spec.reach)||!scalar(a[6],.01f,140,&spec.speed)||
               !scalar(a[7],0,1,&spec.damping)||!number(a[8],1,120,&spec.spin_ticks)||
               !scalar(a[9],0,1,&spec.share)||!number(a[10],1,599,&spec.mark)||
               !number(a[11],1,599,&spec.restart)||!number(a[12],1,599,&spec.brake))
                return fail("invalid step strike");
            step_strikes.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="landing-strike"||key=="chain-strike"){
            const bool landing=key=="landing-strike";
            std::array<std::string_view,13> a{};BorgDrivenStrike spec;
            if(!landing){
                std::array<std::string_view,12> fields;
                if(!split_fields(value,&fields))return fail("invalid chain strike");
                std::copy(fields.begin(),fields.end(),a.begin());
            }
            if(driven_strikes.size()>=kBorgBattleMoves||(landing&&!split_fields(value,&a))||!id(a[0])||
               !number(a[1],1,16384,&spec.turn)||!number(a[2],0,120,&spec.aim_ticks)||
               !number(a[3],1,120,&spec.way_ticks)||!scalar(a[4],.01f,8,&spec.drive)||
               !scalar(a[5],0,8,&spec.blind_share)||!scalar(a[6],.01f,140,&spec.cap)||
               !scalar(a[7],0,1200,&spec.near_reach)||!scalar(a[8],0,1,&spec.damping)||
               !scalar(a[9],0,1,&spec.near_damping)||!number(a[10],0,599,&spec.stop_aim)||
               (landing?(!number(a[11],1,599,&spec.brake)||!scalar(a[12],-1,-.001f,&spec.acceleration_share)):
                        !number(a[11],0,599,&spec.renew)))
                return fail("invalid driven strike");
            driven_strikes.emplace_back(line,std::string(a[0]),spec,landing);
        }else if(key=="air-strike-ring-key"||key=="air-dash-ring-key"){
            std::string_view move,fields=value;
            if(key=="air-strike-ring-key"){
                const auto sep=value.find('|');
                move=value.substr(0,sep);
                if(sep==value.npos||!id(move))return fail("invalid air strike ring owner");
                fields.remove_prefix(sep+1);
            }
            std::array<std::string_view,5> a;u16 joint=0,record=0;BorgAreaVisualKey sample;
            if(ring_keys.size()>=16*(kBorgBattleMoves+1)||!split_fields(fields,&a)||
               !number(a[0],0,31,&joint)||!number(a[1],1,127,&record)||!number(a[2],0,120,&sample.age)||
               !scalar(a[3],.001f,8,&sample.scale[0])||!scalar(a[4],0,1,&sample.alpha))
                return fail("invalid air ring key");
            sample.scale.fill(sample.scale[0]);
            ring_keys.emplace_back(line,std::string(move),u8(joint),record,sample);
        }else if(key=="air-strike"){
            std::array<std::string_view,17> a;BorgAirStrike spec;u16 joint=0;
            auto fields=value;
            if(fields.ends_with("|boost")){fields.remove_suffix(6);spec.during_dash=true;}
            if(air_strikes.size()>=kBorgBattleMoves||!split_fields(fields,&a)||!id(a[0])||
               !number(a[1],1,31,&joint)||!number(a[2],1,16384,&spec.turn)||
               !number(a[3],1,120,&spec.aim_ticks)||!number(a[4],1,120,&spec.travel)||
               !scalar(a[5],.01f,140,&spec.cap)||!scalar(a[6],0,1200,&spec.gap)||
               !scalar(a[7],0,1,&spec.share)||!scalar(a[8],0,1,&spec.damping)||!scalar(a[9],0,1,&spec.glide)||
               !number(a[10],1,599,&spec.hold)||!number(a[11],1,599,&spec.renew)||!number(a[12],1,599,&spec.fall)||
               !scalar(a[13],.01f,8,&spec.gravity)||!scalar(a[14],.01f,140,&spec.fall_limit)||
               !scalar(a[15],.01f,4000,&spec.height)||!number(a[16],0,120,&spec.recovery))
                return fail("invalid air strike");
            spec.joint=u8(joint);air_strikes.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="strike-slide"){
            std::array<std::string_view,8> a;BorgStrikeSlide s;
            if(slides.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],.001f,1,&s.gain)||!scalar(a[2],.01f,140,&s.cap)||!scalar(a[3],0,180,&s.turn)||
               !scalar(a[4],0,2000,&s.near_distance)||!scalar(a[5],0,1,&s.damping)||
               !scalar(a[6],0,1,&s.near_damping)||!number(a[7],0,599,&s.renew))return fail("invalid strike-slide");
            s.turn*=.017453292519943295f;
            slides.emplace_back(line,std::string(a[0]),s);
        }else if(key=="rush"){
            std::array<std::string_view,13> a;BorgRush r;
            if(rushes.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&r.start)||!number(a[2],1,599,&r.travel)||!scalar(a[3],.01f,140,&r.speed)||
               !number(a[4],1,599,&r.brake)||!scalar(a[5],0,1,&r.share)||!number(a[6],r.brake,599,&r.through)||
               !scalar(a[7],0,1,&r.hit_share)||!scalar(a[8],0,50,&r.lift)||!scalar(a[9],0,1,&r.damping)||
               !number(a[10],1,r.start,&r.aim_ticks)||!scalar(a[11],0,180,&r.turn)||!scalar(a[12],0,1,&r.glide))
                return fail("invalid rush");
            r.turn*=.017453292519943295f;
            rushes.emplace_back(line,std::string(a[0]),r);
        }else if(key=="rush-aim"){
            std::array<std::string_view,3> a;BorgRushAim spec;u16 joint=0;
            auto fields=value;
            if(fields.ends_with("|momentum")){fields.remove_suffix(9);spec.momentum=true;}
            if(rush_aims.size()>=kBorgBattleMoves||!split_fields(fields,&a)||!id(a[0])||
               !number(a[1],1,31,&joint)||!scalar(a[2],1,40000,&spec.range))return fail("invalid rush aim");
            spec.joint=u8(joint);rush_aims.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="rush-rest"){
            std::array<std::string_view,5> a;BorgRushRest spec;
            if(rush_tails.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&spec.land_mark)||!number(a[2],spec.land_mark+1,600,&spec.end_frame)||
               !scalar(a[3],.01f,8,&spec.gravity)||!number(a[4],0,120,&spec.recovery))return fail("invalid rush rest");
            rush_tails.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="rush-flash"){
            std::array<std::string_view,5> a;BorgRushFlash spec;
            if(rush_flashes.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,600,&spec.duration))return fail("invalid rush flash");
            for(unsigned k=0;k<3;++k){
                u16 component=0;
                if(!number(a[2+k],0,255,&component))return fail("invalid rush flash color");
                spec.rgb[k]=u8(component);
            }
            rush_flashes.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="rush-hit-camera"){
            std::array<std::string_view,8> a;BorgDuelCamera spec;
            if(rush_cameras.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,600,&spec.ticks)||!scalar(a[2],.01f,100,&spec.reach)||
               !signed_half(a[3],&spec.pitch))return fail("invalid rush hit camera");
            for(unsigned k=0;k<4;++k)
                if(!signed_half(a[4+k],&spec.starts[k]))return fail("invalid duel camera angle");
            rush_cameras.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="rush-pulses"){
            if(rush_pulses.size()>=kBorgBattleMoves||!id(value))return fail("invalid rush pulses");
            rush_pulses.emplace_back(line,std::string(value));
        }else if(key=="rush-pass-bodies"){
            if(rush_passes.size()>=kBorgBattleMoves||!id(value))return fail("invalid rush body pass");
            rush_passes.emplace_back(line,std::string(value));
        }else if(key=="move-approach"){
            std::array<std::string_view,6> a;BorgBattleMoveApproach spec;f32 turn=0;
            if(move_approaches.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],0,599,&spec.first)||!number(a[2],1,599,&spec.ticks)||
               !scalar(a[3],.01f,140,&spec.speed)||!scalar(a[4],0,2000,&spec.stop_distance)||
               !scalar(a[5],0,180,&turn))return fail("invalid move-approach");
            spec.turn=turn*0.017453292519943295f;
            move_approaches.emplace_back(line,std::string(a[0]),spec);
        }else if(key=="slash-arc"){
            BorgBattleSlashArc spec;u16 joint=0,r=0,g=0,b=0,segments=0;std::string move_id;
            const auto pipes=std::count(value.begin(),value.end(),'|');
            if(pipes==13){
                std::array<std::string_view,14> a;
                if(slash_arcs.size()>=kBorgBattleMoves*kBorgBattleSlashArcs||!split_fields(value,&a)||!id(a[0])||
                   !number(a[1],0,599,&spec.first)||!number(a[2],spec.first,599,&spec.last)||
                   !number(a[3],1,31,&joint)||
                   !scalar(a[4],-500,500,&spec.start[0])||!scalar(a[5],-500,500,&spec.start[1])||!scalar(a[6],-500,500,&spec.start[2])||
                   !scalar(a[7],-500,500,&spec.end[0])||!scalar(a[8],-500,500,&spec.end[1])||!scalar(a[9],-500,500,&spec.end[2])||
                   !number(a[10],0,255,&r)||!number(a[11],0,255,&g)||!number(a[12],0,255,&b)||
                   !number(a[13],2,16,&segments))return fail("invalid slash-arc");
                move_id=std::string(a[0]);
            }else if(pipes==18){
                // Full source record: legacy columns plus source opacity,
                // picture key, blend, follows-unit and lies-across flags.
                std::array<std::string_view,19> a;u16 picture=0,follows=0,across=0;
                if(slash_arcs.size()>=kBorgBattleMoves*kBorgBattleSlashArcs||!split_fields(value,&a)||!id(a[0])||
                   !number(a[1],0,599,&spec.first)||!number(a[2],spec.first,599,&spec.last)||
                   !number(a[3],1,31,&joint)||
                   !scalar(a[4],-500,500,&spec.start[0])||!scalar(a[5],-500,500,&spec.start[1])||!scalar(a[6],-500,500,&spec.start[2])||
                   !scalar(a[7],-500,500,&spec.end[0])||!scalar(a[8],-500,500,&spec.end[1])||!scalar(a[9],-500,500,&spec.end[2])||
                   !number(a[10],0,255,&r)||!number(a[11],0,255,&g)||!number(a[12],0,255,&b)||
                   !number(a[13],2,16,&segments)||!scalar(a[14],0,1,&spec.opacity)||
                   !number(a[15],0,4095,&picture)||!number(a[17],0,1,&follows)||!number(a[18],0,1,&across))
                    return fail("invalid extended slash-arc");
                if(a[16]=="alpha")spec.blend=BorgBattleTrailBlend::Alpha;
                else if(a[16]=="additive")spec.blend=BorgBattleTrailBlend::Additive;
                else if(a[16]=="subtract")spec.blend=BorgBattleTrailBlend::Subtract;
                else return fail("invalid slash-arc trail blend");
                spec.picture=picture;spec.follows_unit=follows!=0;spec.lies_across=across!=0;
                move_id=std::string(a[0]);
            }else return fail("invalid slash-arc field count");
            spec.joint=u8(joint);spec.r=u8(r);spec.g=u8(g);spec.b=u8(b);spec.segments=u8(segments);
            slash_arcs.push_back({line,std::move(move_id),spec});
        }else if(key=="pose-loop-window"){
            std::array<std::string_view,2> a;
            if(pose_loop_windows.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||a[1]!="authored-bit")
                return fail("invalid pose loop window");
            pose_loop_windows.emplace_back(line,std::string(a[0]));
        }else if(key=="anchor-return"){
            std::array<std::string_view,2> a;
            if(anchor_returns.size()>=kBorgBattleAnchorSets||!split_fields(value,&a)||!id(a[0])||a[1]!="on-reach")
                return fail("invalid anchor-return binding");
            anchor_returns.emplace_back(line,std::string(a[0]));
        }else if(key=="anchor-fence"){
            std::array<std::string_view,4> a;BorgAnchorFence spec;
            if(anchor_fences.size()>=kBorgBattleAnchorSets||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,120,&spec.radius)||!number(a[2],1,10000,&spec.damage)||!number(a[3],1,600,&spec.ticks))
                return fail("invalid anchor-fence binding");
            anchor_fences.push_back({line,std::string(a[0]),spec});
        }else if(key=="fence-recoil"){
            std::array<std::string_view,2> a;u16 amount=0;
            if(fence_recoils.size()>=kBorgBattleAnchorSets||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,40,&amount))return fail("invalid fence-recoil binding");
            fence_recoils.emplace_back(std::string(a[0]),u8(amount));
        }else if(key=="place-anchor-offset"){
            std::array<std::string_view,4> a;AnchorOffsetRef r{line,{},0,0,0};
            if(anchor_offsets.size()>=kBorgBattleMoves*kBorgBattleAnchors||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&r.frame)||!scalar(a[2],-400,400,&r.forward)||!scalar(a[3],-120,400,&r.height))
                return fail("invalid place-anchor-offset binding");
            r.move=a[0];anchor_offsets.push_back(std::move(r));
        }else if(key=="anchor-set"){
            std::array<std::string_view,2> a;u16 cap=0;
            if(next.anchor_sets.size()>=kBorgBattleAnchorSets||!split_fields(value,&a)||!id(a[0])||
               index(next.anchor_sets,a[0])!=next.anchor_sets.size()||!number(a[1],1,kBorgBattleAnchors,&cap))
                return fail("invalid or duplicate anchor set");
            next.anchor_sets.push_back({std::string(a[0]),u8(cap)});
        }else if(key=="place-anchor"||key=="rewind"){
            std::array<std::string_view,5> place;std::array<std::string_view,4> rewind;
            BorgBattleAnchorMarker marker;u16 amount=0;
            if(anchors.size()>=kBorgBattleMoves*kBorgBattleAnchors)return fail("anchor marker budget");
            if(key=="place-anchor"&&split_fields(value,&place)&&id(place[0])&&number(place[1],1,599,&marker.frame)&&id(place[2])&&
               (id(place[3])||place[3]=="none")&&number(place[4],0,99,&amount)&&((place[3]=="none")==(amount==0))){
                marker.cost=u8(amount);
                anchors.push_back({line,std::string(place[0]),std::string(place[2]),std::string(place[3]),marker});
            }else if(key=="rewind"&&split_fields(value,&rewind)&&id(rewind[0])&&number(rewind[1],1,599,&marker.frame)&&
                     id(rewind[2])&&number(rewind[3],1,16,&amount)){
                marker.rewind_speed=u8(amount);
                anchors.push_back({line,std::string(rewind[0]),std::string(rewind[2]),"",marker});
            }else return fail("invalid anchor marker");
        }else if(key=="emitter"){
            std::array<std::string_view,7> a;BorgBattleEmitter spec;
            if(emitters.size()>=kBorgBattleEmitters||!split_fields(value,&a)||!id(a[0])||!id(a[1])||!id(a[2])||
               !scalar(a[3],-120,120,&spec.side)||!scalar(a[4],0,240,&spec.height)||
               !scalar(a[5],0,180,&spec.behind)||!number(a[6],1,600,&spec.lifetime))
                return fail("invalid emitter identity, anchor or lifetime");
            spec.id=a[0];emitters.push_back({line,std::string(a[1]),std::string(a[2]),std::move(spec)});
        }else if(key=="deploy-emitter"){
            std::array<std::string_view,3> a;u16 frame=0;
            if(deployments.size()>=kBorgBattleMoves*kBorgBattleEmitters||!split_fields(value,&a)||
               !id(a[0])||!number(a[1],1,599,&frame)||!id(a[2]))return fail("invalid emitter deployment marker");
            deployments.push_back({line,std::string(a[0]),std::string(a[2]),frame});
        }else if(key=="guard"){
            std::array<std::string_view,6> a;BorgBattleGuard spec;u16 contacts=0;
            if(guards.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&spec.first)||!number(a[2],spec.first,599,&spec.last)||
               !scalar(a[3],.01f,3.141593f,&spec.half_angle)||!number(a[4],1,16,&contacts)||
               (a[5]!="shots"&&a[5]!="melee"&&a[5]!="direct"&&a[5]!="all"))
                return fail("invalid guard window, facing, contact budget or mask");
            spec.contacts=u8(contacts);spec.mask=a[5]=="shots"?1:a[5]=="melee"?2:a[5]=="direct"?3:7;
            guards.push_back({line,std::string(a[0]),spec});
        }else if(key=="range"){
            std::array<std::string_view,2> a;f32 distance=0;
            if(ranges.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!scalar(a[1],1,1200,&distance))
                return fail("invalid range gate");
            ranges.push_back({line,std::string(a[0]),distance});
        }else if(key=="activation"){
            std::array<std::string_view,4> a;u16 low=0,high=0;
            if(inputs.size()>=kBorgBattleMoves*2||!split_fields(value,&a)||!id(a[0]))return fail("invalid activation");
            if(a[1]=="release-window"&&number(a[2],0,kBorgBattleHoldTicks,&low)&&number(a[3],low,kBorgBattleHoldTicks,&high))
                inputs.push_back({line,std::string(a[0]),BorgBattleActivation::ReleaseWindow,low,high});
            else if((a[1]=="tap"||a[1]=="double-tap")&&number(a[2],1,60,&low)&&number(a[3],1,60,&high))
                inputs.push_back({line,std::string(a[0]),a[1]=="tap"?BorgBattleActivation::Tap:BorgBattleActivation::DoubleTap,low,high});
            else return fail("invalid activation window");
        }else if(key=="repeat"){
            std::array<std::string_view,2> a;u16 cycles=0;
            if(inputs.size()>=kBorgBattleMoves*2||!split_fields(value,&a)||!id(a[0])||!number(a[1],2,kBorgBattleRepeatCycles,&cycles))
                return fail("invalid held repeat cycle count");
            inputs.push_back({line,std::string(a[0]),BorgBattleActivation::Press,cycles,0});
        }else if(key=="held-fire"){
            std::array<std::string_view,8> a;BorgBattleHeldFire spec;u16 cost=0;
            if(held_fire.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               (!id(a[1])&&a[1]!="none")||!number(a[2],0,99,&cost)||((a[1]=="none")!=(cost==0))||!id(a[3])||
               !number(a[4],1,600,&spec.warmup)||!number(a[5],1,600,&spec.slow_interval)||
               !number(a[6],1,spec.slow_interval,&spec.fast_interval)||!number(a[7],0,600,&spec.cooldown))
                return fail("invalid held-fire stock, cadence or cooldown");
            spec.cost=u8(cost);held_fire.push_back({line,std::string(a[0]),std::string(a[1]),std::string(a[3]),spec});
        }else if(key=="detonation-policy"){
            std::array<std::string_view,2> a;
            if(first_detonations.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||a[1]!="first-eligible")
                return fail("invalid detonation-policy");
            first_detonations.emplace_back(line,std::string(a[0]));
        }else if(key=="detonate"){
            std::array<std::string_view,4> a;u16 frame=0;
            if(detonations.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!number(a[1],1,599,&frame)||
               !id(a[2])||(a[3]!="any"&&a[3]!="landed"))return fail("invalid detonation marker or selector");
            detonations.push_back({line,std::string(a[0]),std::string(a[2]),frame,a[3]=="landed"});
        }else if(key=="turning-volley"){
            std::array<std::string_view,12> a;BorgTurningVolley v;
            if(volleys.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !scalar(a[1],1,20000,&v.close_range)||!number(a[2],1,32767,&v.turn_step)||
               !number(a[3],1,120,&v.aim_budget)||!number(a[4],1,599,&v.rearm)||
               !number(a[5],1,120,&v.repeat_budget)||!clip(a[6],&v.windup)||
               !number(a[7],1,60,&v.blend)||!number(a[8],1,599,&v.windup_end)||
               !number(a[9],1,599,&v.shot_end)||!number(a[10],1,599,&v.terminal_wait)||
               !number(a[11],1,60,&v.repeat_blend))
                return fail("invalid turning-volley");
            volleys.push_back({line,std::string(a[0]),v});
        }else if(key=="release-aim-gate"){
            std::array<std::string_view,4> a;BorgReleaseAimGate g;
            if(release_gates.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,599,&g.frame)||!scalar(a[2],.01f,1.5707964f,&g.half_angle)||
               !number(a[3],1,120,&g.timeout))return fail("invalid release-aim-gate");
            release_gates.push_back({line,std::string(a[0]),g});
        }else if(key=="entry-stock"){
            std::array<std::string_view,3> a;u16 minimum=0;
            if(entry_stocks.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||!id(a[1])||
               !number(a[2],1,99,&minimum))return fail("invalid entry-stock binding");
            entry_stocks.push_back({line,std::string(a[0]),std::string(a[1]),minimum});
        }else if(key=="placement-cooldown"){
            std::array<std::string_view,2> a;u16 ticks=0;
            if(placement_cooldowns.size()>=kBorgBattleMoves||!split_fields(value,&a)||!id(a[0])||
               !number(a[1],1,kBorgPlacementCooldownTicks,&ticks))return fail("invalid placement-cooldown binding");
            placement_cooldowns.push_back({line,std::string(a[0]),ticks});
        }else if(key=="launch-heading"){
            std::array<std::string_view,2> a;
            if(body_launches.size()+bone_launches.size()>=kBorgBattleAttacks||!split_fields(value,&a)||!id(a[0])||
               (a[1]!="body"&&a[1]!="socket"))
                return fail("invalid launch-heading binding");
            if(a[1]=="body")body_launches.emplace_back(line,std::string(a[0]));
            else bone_launches.emplace_back(line,std::string(a[0]));
        }else if(key=="release-return"){
            std::array<std::string_view,3> a;u16 frame=0;
            if(release_pairs.size()>=kBorgBattleMoves*kBorgBattleReleases||!split_fields(value,&a)||
               !id(a[0])||!number(a[1],1,599,&frame)||a[2]!="all-retired")return fail("invalid release return binding");
            release_pairs.push_back({line,std::string(a[0]),frame});
        }else if(key=="release-extra"||key=="release-followup"){
            std::array<std::string_view,3> a;u16 frame=0;
            if(!split_fields(value,&a)||!id(a[0])||!id(a[2])||!number(a[1],1,599,&frame)||
               additional_releases.size()>=kBorgBattleMoves*kBorgBattleReleases*kBorgReleaseFollowups)
                return fail("invalid release follow-up binding");
            additional_releases.push_back({line,std::string(a[0]),std::string(a[2]),frame,key=="release-extra"});
        }else if(key=="release"){
            std::array<std::string_view,5> a;u16 frame=0,cost=0;
            if(!split_fields(value,&a)||!id(a[0])||(!id(a[2])&&a[2]!="none")||!id(a[4])||
               !number(a[1],1,599,&frame)||!number(a[3],0,99,&cost)||((a[2]=="none")!=(cost==0))||
               refs.size()>=kBorgBattleMoves*kBorgBattleReleases)return fail("invalid release binding");
            refs.push_back({line,std::string(a[0]),std::string(a[2]),std::string(a[4]),frame,cost});
        }else return fail("unsupported field");
    }
    if(next.variant.empty()||!has_movement||!next.health)return fail("variant, movement and health are required");
    const auto movement=next.movement;
    if(movement==BorgBattleMovement::NormalGRed){
        if(locomotion||!next.rig_prefix.empty()||!next.pose_profile.empty())return fail("G-Red adapter uses the qualified practice rig and locomotion");
    }else if(next.rig_prefix.empty()||next.pose_profile.empty()||
             locomotion!=((next.static_body()||next.cruise_entry)?0u:movement==BorgBattleMovement::Stationary?1u:next.dash_disabled?7u:15u))
        return fail("exact rig and locomotion clip bindings required");
    if(next.moves.empty()!=(movement==BorgBattleMovement::Stationary))return fail("only a stationary target has no moves");
    if(movement==BorgBattleMovement::Stationary&&(!next.stocks.empty()||!next.projectiles.empty()))return fail("stationary target cannot declare stock or attacks");
    for(const auto& [at,projectile]:body_launches){
        line=at;const auto pi=index(next.projectiles,projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].launch_body_heading||next.projectiles[pi].launch_bone_heading)
            return fail("launch-heading needs one declared projectile");
        next.projectiles[pi].launch_body_heading=true;
    }
    for(const auto& [at,projectile]:bone_launches){
        line=at;const auto pi=index(next.projectiles,projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].launch_body_heading||next.projectiles[pi].launch_bone_heading)
            return fail("launch-heading needs one declared projectile");
        next.projectiles[pi].launch_bone_heading=true;
    }
    for(const auto& [at,id]:add_on_debit_stocks){
        line=at;
        const auto stock=index(next.stocks,id);
        if(stock==next.stocks.size()||!next.stocks[stock].refill_ticks||next.stocks[stock].add_on_debit)
            return fail("stock-clock needs one timed stock pool");
        next.stocks[stock].add_on_debit=true;
    }
    for(const auto& h:hits){
        line=h.line;const auto pi=index(next.projectiles,h.projectile);
        if(pi==next.projectiles.size())return fail("unknown hit-effect projectile");
        auto& attack=next.projectiles[pi];
        if(h.pull){
            if(attack.pull_units||movement!=BorgBattleMovement::Grounded)return fail("duplicate pull or movement component does not support pulls");
            attack.pull_units=h.amount;
        }else{
            if(attack.walk_ticks)return fail("duplicate walk-speed effect");
            attack.walk_percent=h.amount;attack.walk_ticks=h.ticks;
        }
    }
    for(const auto& r:passes){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].ignore_actors||borg_has_scoped_actor_contact(next.projectiles[pi]))
            return fail("unknown projectile or duplicate actor-contact");
        auto& a=next.projectiles[pi];
        if(r.return_visits)a.actor_contact_return_visits=r.return_visits;
        else if(r.continuing)a.continue_after_actor_hit=true;
        else{
            if(a.damage||a.pull_units||a.walk_ticks)return fail("ignoring actor contact cannot also apply direct-hit effects");
            a.ignore_actors=true;
        }
    }
    for(const auto& r:size_contacts){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].size_contact_steps)
            return fail("unknown projectile or duplicate size contact");
        next.projectiles[pi].size_contact_steps=r.steps;
    }
    for(const auto& r:size_carriers){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].size_carrier)
            return fail("unknown projectile or duplicate size carrier");
        next.projectiles[pi].size_carrier=r.spec;
    }
    for(const auto& r:size_recipient_effects){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].size_recipient_effect)
            return fail("unknown projectile or duplicate recipient effect");
        next.projectiles[pi].size_recipient_effect=r.spec;
    }
    for(const auto& r:speed_ramps){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].speed_ramp)
            return fail("unknown projectile or duplicate projectile-speed-ramp");
        next.projectiles[pi].speed_ramp=r.spec;
    }
    for(const auto& r:ballistic_aims){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].ballistic_aim)
            return fail("unknown projectile or duplicate ballistic-aim");
        next.projectiles[pi].ballistic_aim=BorgProjectileBallisticAim{r.pitch_cap,{}};
    }
    for(const auto& r:gravity_refits){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].ballistic_aim||next.projectiles[pi].ballistic_aim->refit)
            return fail("ballistic-gravity-refit needs one binding to a declared ballistic aim");
        next.projectiles[pi].ballistic_aim->refit=r.spec;
    }
    for(const auto& link:rewind_hits){
        line=link.line;
        const auto pi=index(next.projectiles,link.projectile),si=index(next.anchor_sets,link.set);
        if(pi==next.projectiles.size()||si==next.anchor_sets.size())return fail("unresolved rewind carrier or anchor set");
        auto& shot=next.projectiles[pi];
        if(shot.rewind_hit||movement!=BorgBattleMovement::Grounded||shot.count!=1||shot.ignore_actors||shot.pull_units)
            return fail("recipient rewind needs one contacting carrier and no competing pull");
        shot.rewind_hit=BorgBattleRewindHit{u8(si),link.speed};
    }
    for(const auto& plant:stage_anchors){
        line=plant.line;
        const auto pi=index(next.projectiles,plant.projectile),si=index(next.anchor_sets,plant.set);
        if(pi==next.projectiles.size()||si==next.anchor_sets.size())return fail("unresolved anchor carrier or set");
        auto& shot=next.projectiles[pi];
        if(shot.plant_on_stage!=255||shot.floor!=BorgProjectileFloor::StageRetire||shot.count!=1||shot.rewind_hit)
            return fail("planting needs one separate stage-contact carrier");
        shot.plant_on_stage=u8(si);
    }
    for(const auto& f:anchor_fallbacks){
        line=f.line;
        const auto pi=index(next.projectiles,f.projectile),fi=index(next.projectiles,f.fallback);
        if(pi==next.projectiles.size()||fi==next.projectiles.size()||!next.projectiles[pi].rewind_hit||
           next.projectiles[pi].rewind_hit->fallback!=255||next.projectiles[fi].rewind_hit||next.projectiles[fi].plant_on_stage!=255)
            return fail("fallback must name a separate projectile without anchor effects");
        next.projectiles[pi].rewind_hit->fallback=u8(fi);
    }
    for(const auto& r:blasts){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].blast)return fail("unknown projectile or duplicate blast");
        const auto& a=next.projectiles[pi];
        if(!borg_blast_trigger_reachable(a,r.spec.trigger))
            return fail("blast trigger cannot occur under the projectile's contact policy");
        next.projectiles[pi].blast=r.spec;
    }
    for(const auto& r:proximities){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].proximity)return fail("unknown projectile or duplicate bomb proximity");
        next.projectiles[pi].proximity=r.spec;
    }
    for(const auto& r:attractions){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].attraction)return fail("unknown projectile or duplicate bomb attraction");
        next.projectiles[pi].attraction=r.spec;
    }
    for(const auto& r:fuse_tails){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].fuse_tail)return fail("unknown projectile or duplicate bomb fuse tail");
        next.projectiles[pi].fuse_tail=r.ticks;
    }
    for(const auto& r:blast_children){
        line=r.line;const auto pi=index(next.projectiles,r.projectile),ci=index(next.projectiles,r.child);
        if(pi==next.projectiles.size()||ci==next.projectiles.size()||next.projectiles[pi].blast_children!=255)
            return fail("unknown projectile or duplicate blast children");
        next.projectiles[pi].blast_children=u8(ci);
    }
    for(const auto& r:flight_children){
        line=r.line;const auto pi=index(next.projectiles,r.projectile),ci=index(next.projectiles,r.child);
        if(pi==next.projectiles.size()||ci==next.projectiles.size()||next.projectiles[pi].flight_children)
            return fail("unknown projectile or duplicate flight children");
        auto spec=r.spec;spec.projectile=u8(ci);next.projectiles[pi].flight_children=spec;
    }
    for(const auto& r:impact_children){
        line=r.line;const auto pi=index(next.projectiles,r.projectile),ci=index(next.projectiles,r.child);
        if(pi==next.projectiles.size()||ci==next.projectiles.size()||next.projectiles[pi].impact_children)
            return fail("unknown projectile or duplicate impact children");
        auto spec=r.spec;spec.projectile=u8(ci);next.projectiles[pi].impact_children=spec;
    }
    for(const auto& r:impact_trails){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].impact_trail)
            return fail("unknown projectile or duplicate impact trail");
        next.projectiles[pi].impact_trail=r.spec;
    }
    for(const auto& r:impact_hazards){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].impact_hazard)
            return fail("unknown projectile or duplicate impact hazard");
        next.projectiles[pi].impact_hazard=r.spec;
    }
    for(const auto& r:impact_areas){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].impact_area)
            return fail("unknown projectile or duplicate impact area");
        next.projectiles[pi].impact_area=r.spec;
    }
    for(const auto& [at,carrier]:impact_area_shapes){
        line=at;const auto pi=index(next.projectiles,carrier);
        if(pi==next.projectiles.size()||!next.projectiles[pi].impact_area||next.projectiles[pi].impact_area->shared_shape)
            return fail("impact-area-shapes needs one binding to a declared impact area");
        next.projectiles[pi].impact_area->shared_shape=true;
    }
    for(const auto& [at,carrier,path]:impact_area_sounds){
        line=at;const auto pi=index(next.projectiles,carrier);
        if(pi==next.projectiles.size()||!next.projectiles[pi].impact_area||
           !next.projectiles[pi].impact_area->bound_sound.empty())return fail("missing or duplicate impact area for sound");
        next.projectiles[pi].impact_area->bound_sound=path;
    }
    for(const auto& r:impact_timings){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size())return fail("unknown projectile in impact-pattern-timing");
        auto& a=next.projectiles[pi];
        if((r.trail&&!a.impact_trail)||((r.hazard||r.query)&&!a.impact_hazard)||
           (a.impact_trail&&a.impact_trail->first_delay)||
           (a.impact_hazard&&(a.impact_hazard->first_delay||a.impact_hazard->first_query)))
            return fail("duplicate impact-pattern-timing or undeclared impact pattern");
        if(a.impact_trail)a.impact_trail->first_delay=r.trail;
        if(a.impact_hazard){a.impact_hazard->first_delay=r.hazard;a.impact_hazard->first_query=r.query;}
    }
    for(const auto& [at,projectile]:impact_world_space){
        line=at;const auto pi=index(next.projectiles,projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].impact_world_space||
           (!next.projectiles[pi].impact_trail&&!next.projectiles[pi].impact_hazard))
            return fail("impact-pattern-space needs one binding to a declared impact pattern");
        next.projectiles[pi].impact_world_space=true;
    }
    for(const auto& r:smoke){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].smoke)return fail("unknown projectile or duplicate blast smoke");
        next.projectiles[pi].smoke=r.spec;
    }
    for(const auto& r:ink){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].ink)return fail("unknown projectile or duplicate blast ink");
        next.projectiles[pi].ink=r.spec;
    }
    for(const auto& r:accuracy){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].accuracy)return fail("unknown projectile or duplicate blast accuracy");
        next.projectiles[pi].accuracy=r.spec;
    }
    for(const auto& [at,shot]:accuracy_sensitive){
        line=at;const auto pi=index(next.projectiles,shot);
        if(pi==next.projectiles.size()||next.projectiles[pi].accuracy_sensitive)return fail("unknown or duplicate accuracy-sensitive projectile");
        next.projectiles[pi].accuracy_sensitive=true;
    }
    for(const auto& r:power_fields){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].power_field)return fail("unknown move or duplicate power field");
        next.moves[mi].power_field=r.spec;
    }
    for(const auto& r:slow_fields){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].slow_field)return fail("unknown move or duplicate slow field");
        next.moves[mi].slow_field=r.spec;
    }
    for(auto& r:fields){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].field)return fail("unknown move or duplicate field");
        next.moves[mi].field=std::move(r.spec);
    }
    for(const auto& r:field_effects){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->effects.size()>=kBorgFieldEffects)
            return fail("field-effect needs a field with available effect slots");
        next.moves[mi].field->effects.push_back(r.spec);
    }
    for(const auto& r:field_shot_pulls){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->shot_pull)
            return fail("field-shot-pull needs one binding to a declared field");
        next.moves[mi].field->shot_pull=r.spec;
    }
    for(const auto& r:field_drifts){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->drift)
            return fail("field-drift needs one declared field");
        next.moves[mi].field->drift=r.spec;
    }
    for(const auto& r:field_slots){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->slot)
            return fail("field-slot needs one declared field");
        next.moves[mi].field->slot=r.spec;
    }
    for(const auto& r:field_actor_pulls){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->actor_pull)
            return fail("field-actor-pull needs one binding to a declared field");
        next.moves[mi].field->actor_pull=r.spec;
    }
    for(const auto& r:field_pull_points){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||!next.moves[mi].field->actor_pull||
           next.moves[mi].field->actor_pull->point)return fail("field-actor-pull-point needs one declared actor pull");
        next.moves[mi].field->actor_pull->point=r.spec;
    }
    for(const auto& [at,move]:field_repulsions){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].field||!next.moves[mi].field->actor_pull||
           next.moves[mi].field->actor_pull->repel)return fail("field-actor-polarity needs one declared actor pull");
        next.moves[mi].field->actor_pull->repel=true;
    }
    for(const auto& r:field_core_damage){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->core_damage)
            return fail("field-core-damage needs one binding to a declared field");
        next.moves[mi].field->core_damage=r.spec;
    }
    for(const auto& r:field_debit){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->debit)
            return fail("field-debit needs one binding to a declared field");
        next.moves[mi].field->debit=r.spec;
    }
    for(const auto& r:move_charge){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].charge)
            return fail("move-charge needs one declared move");
        next.moves[mi].charge=r.spec;
    }
    for(const auto& r:reaction_offsets){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].reaction_offset_declared)
            return fail("reaction-offset needs one declared move");
        next.moves[mi].reaction_yaw_offset=r.yaw;
        next.moves[mi].reaction_pitch_offset=r.pitch;
        next.moves[mi].reaction_offset_declared=true;
    }
    for(const auto& r:free_release){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].free_release)
            return fail("free-release needs one declared move");
        next.moves[mi].free_release=true;
    }
    for(const auto& r:field_textures){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||!next.moves[mi].field->texture.empty())
            return fail("field-texture needs one field and one local texture");
        next.moves[mi].field->texture=r.path;
    }
    for(const auto& [at,move]:field_follows){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->follow)
            return fail("field-follow needs one explicitly declared field");
        next.moves[mi].field->follow=true;
    }
    for(const auto& r:field_sockets){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].field||next.moves[mi].field->socket)
            return fail("field-socket needs one explicitly declared field");
        next.moves[mi].field->socket=r.socket;
    }
    for(const auto& r:returns){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].stock_return!=BorgProjectileReturn::None)
            return fail("unknown projectile or duplicate stock return");
        auto& shot=next.projectiles[pi];
        if(!borg_projectile_return_reachable(shot,r.reason))return fail("stock return cannot occur under the projectile's lifetime policy");
        shot.stock_return=r.reason;
    }
    for(const auto& r:placements){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].placement_hp||next.projectiles[pi].hits_placements)
            return fail("unknown projectile or duplicate placement role");
        next.projectiles[pi].placement_hp=r.hp;
        next.projectiles[pi].hits_placements=!r.hp;
    }
    for(const auto& r:placement_launches){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_hp)
            return fail("placement launch needs an explicitly declared placement projectile");
        auto& shot=next.projectiles[pi];
        auto& launch=r.even?shot.placement_launch_even:shot.placement_launch;
        if(launch)return fail("duplicate placement launch binding");
        launch=r.spec;
    }
    for(const auto& r:placement_flights){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_hp||next.projectiles[pi].placement_flight)
            return fail("placement-flight needs one explicitly declared placement projectile");
        next.projectiles[pi].placement_flight=r.spec;
    }
    for(const auto& r:placement_shapes){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_hp||next.projectiles[pi].placement_sweep_threshold)
            return fail("placement-shape needs one explicitly declared placement projectile");
        next.projectiles[pi].placement_sweep_threshold=r.threshold;
    }
    for(const auto& r:sustained){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].sustained)return fail("unknown projectile or duplicate sustained beam");
        next.projectiles[pi].sustained=r.spec;
    }
    for(const auto& r:beam_sweeps){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].beam_sweep)return fail("unknown projectile or duplicate beam sweep");
        next.projectiles[pi].beam_sweep=r.spec;
    }
    for(const auto& [at,projectile,shape]:flight_capsules){
        line=at;const auto pi=index(next.projectiles,projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].flight_capsules.size()>=kBorgSwingVolumes)
            return fail("unknown projectile or excessive flight capsules");
        next.projectiles[pi].flight_capsules.push_back(shape);
    }
    for(const auto& r:guidance){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].guidance)return fail("unknown projectile or duplicate guidance");
        auto& shot=next.projectiles[pi];
        if(r.spec.ticks>shot.lifetime)return fail("guidance window exceeds projectile lifetime");
        shot.guidance=r.spec;
        if(r.spec.socket)shot.guidance->ticks=shot.lifetime;
    }
    for(const auto& [at,projectile,visits]:socket_returns){
        line=at;const auto pi=index(next.projectiles,projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].guidance||!next.projectiles[pi].guidance->socket||
           next.projectiles[pi].socket_return_visits())return fail("socket retirement requires unique socket guidance");
        next.projectiles[pi].guidance->socket->return_visits=visits;
    }
    for(const auto& r:walk_aims){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].walk_aim)return fail("unknown move or duplicate walking aim pose");
        next.moves[mi].walk_aim=r.spec;
    }
    for(const auto& r:throw_aims){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].throw_aim)return fail("unknown move or duplicate throw aim");
        next.moves[mi].throw_aim=r.spec;
    }
    for(const auto& r:both_blends){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].both_blend)return fail("unknown move or duplicate two-lane pose");
        next.moves[mi].both_blend=r.frame;
    }
    for(const auto& r:starts){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].pose_start)return fail("unknown move or duplicate pose start");
        next.moves[mi].pose_start=r.frame;
    }
    for(const auto& [source,move]:pose_loop_windows){
        line=source;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].pose_authored_loop_window)
            return fail("unknown move or duplicate pose loop window");
        next.moves[mi].pose_authored_loop_window=true;
    }
    for(const auto& r:aim_locks){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].aim_lock)return fail("unknown move or duplicate aim-lock marker");
        next.moves[mi].aim_lock=r.frame;
    }
    for(const auto& r:sockets){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].socket)return fail("unknown projectile or duplicate origin");
        next.projectiles[pi].socket=r.spec;
    }
    for(const auto& projectile:next.projectiles)
        if(projectile.launch_bone_heading&&!projectile.socket)
            return fail("socket launch heading needs a declared origin");
    for(const auto& r:action_sounds){
        line=r.first;const auto mi=index(next.moves,r.second.first);
        if(mi==next.moves.size()||!next.moves[mi].action_sound.empty())
            return fail("unknown move or duplicate action sound");
        next.moves[mi].action_sound=r.second.second;
    }
    for(const auto& r:launch_sounds){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].launch_sound.empty())
            return fail("unknown projectile or duplicate launch sound");
        next.projectiles[pi].launch_sound=r.path;
    }
    for(const auto& r:looks){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].look)return fail("unknown projectile or duplicate look");
        next.projectiles[pi].look=r.spec;
    }
    for(const auto& r:record_looks){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].record_look)return fail("unknown projectile or duplicate record");
        next.projectiles[pi].record_look=r.spec;
    }
    for(const auto& r:team_materials){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].record_look||next.projectiles[pi].record_look->team_material)
            return fail("projectile team material needs a unique record binding");
        next.projectiles[pi].record_look->team_material=r.times;
    }
    for(const auto& r:record_trails){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].record_trail)return fail("unknown projectile or duplicate record trail");
        next.projectiles[pi].record_trail=r.spec;
    }
    for(const auto& r:impact_records){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].impact_record)return fail("unknown projectile or duplicate impact record");
        next.projectiles[pi].impact_record=r.spec;
    }
    for(const auto& r:impact_record_growth){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].impact_record||next.projectiles[pi].impact_record->end_scale||
           next.projectiles[pi].impact_record->ticks<2)return fail("impact record growth requires a unique visual lasting at least two ticks");
        next.projectiles[pi].impact_record->end_scale=r.end;
    }
    for(const auto& r:impact_sounds){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].impact_sound)return fail("unknown projectile or duplicate impact sound");
        next.projectiles[pi].impact_sound=r.spec;
    }
    for(const auto& r:animations){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||next.projectiles[pi].animation)return fail("unknown projectile or duplicate animation");
        const auto style=next.projectiles[pi].visual;
        if(r.spec.spin&&style!=BorgAttackVisual::Shuriken&&style!=BorgAttackVisual::Orb)
            return fail("projectile style has no visible rotation");
        next.projectiles[pi].animation=r.spec;
    }
    for(const auto& r:spins){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].part_spins.size()>=kBorgBattlePartAnimations)
            return fail("unknown move or part-spin budget");
        next.moves[mi].part_spins.push_back(r.spec);
    }
    for(const auto& r:part_motions){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].part_spins.size()+next.moves[mi].part_motions.size()>=kBorgBattlePartAnimations)
            return fail("unknown move or decorative animation budget");
        next.moves[mi].part_motions.push_back(r.spec);
    }
    for(const auto& r:scrolls){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size())return fail("unknown move for part-scroll");
        auto& move=next.moves[mi];
        if(move.part_spins.size()+move.part_motions.size()+move.part_scrolls.size()>=kBorgBattlePartAnimations)
            return fail("decorative animation budget");
        move.part_scrolls.push_back(r.spec);
    }
    for(const auto& r:swaps){
        line=r.line;const auto mi=index(next.moves,r.move),si=index(next.part_slots,r.slot);
        if(mi==next.moves.size()||si==next.part_slots.size())return fail("unknown move or part-swap slot");
        auto spec=r.spec;spec.slot=u8(si);
        if(!r.stock.empty()){
            const auto stock=index(next.stocks,r.stock);
            if(stock==next.stocks.size())return fail("unknown part-swap stock");
            spec.stock=u8(stock);
        }
        next.moves[mi].part_swaps.push_back(spec);
    }
    for(const auto& r:part_poses){
        line=r.line;const auto si=index(next.part_slots,r.slot);
        if(si==next.part_slots.size())return fail("unknown part-pose slot");
        auto* target=&next.part_slots[si].pose;
        if(!r.move.empty()){
            const auto mi=index(next.moves,r.move);
            if(mi==next.moves.size())return fail("unknown part-swap-pose move");
            auto& entries=next.moves[mi].part_swaps;
            const auto bound=std::find_if(entries.begin(),entries.end(),[si](const auto& spec){return spec.slot==si;});
            if(bound==entries.end()||!bound->record)return fail("part-swap-pose requires a visible swap");
            target=&bound->pose;
        }
        if(*target)return fail("duplicate part pose");
        *target=r.spec;
    }
    for(const auto& r:placement_parts){
        line=r.line;const auto si=index(next.part_slots,r.slot);
        if(si==next.part_slots.size()||next.part_slots[si].placement)return fail("unknown or duplicate part-placement slot");
        next.part_slots[si].placement=r.rule;
    }
    for(const auto& r:part_turns){
        line=r.line;const auto si=index(next.part_slots,r.slot);
        if(si==next.part_slots.size()||next.part_slots[si].turn_step!=std::array<u16,3>{})
            return fail("unknown or duplicate part-turn slot");
        next.part_slots[si].turn_step=r.step;
    }
    for(const auto& r:turn_starts){
        line=r.line;const auto si=index(next.part_slots,r.slot);
        if(si==next.part_slots.size()||next.part_slots[si].turn_start!=std::array<s16,3>{})
            return fail("unknown or duplicate turn start");
        next.part_slots[si].turn_start=r.start;
    }
    for(const auto& r:part_bases){
        line=r.line;const auto si=index(next.part_slots,r.slot);
        if(si==next.part_slots.size()||next.part_slots[si].basis!=BorgPartBasis::Bone)
            return fail("unknown or duplicate part-basis slot");
        next.part_slots[si].basis=r.basis;
    }
    for(const auto& r:mount_spins){
        line=r.line;const auto si=index(next.part_slots,r.slot);
        if(si==next.part_slots.size()||next.part_slots[si].mount_spin||!next.part_slots[si].record)
            return fail("part mount spin needs one visible slot");
        next.part_slots[si].mount_spin=r.spec;
    }
    for(const auto& r:part_bones){
        line=r.line;const auto mi=index(next.moves,r.move),si=index(next.part_slots,r.slot);
        if(mi==next.moves.size()||si==next.part_slots.size())return fail("unknown part-swap-bone move or slot");
        auto& entries=next.moves[mi].part_swaps;
        const auto bound=std::find_if(entries.begin(),entries.end(),[si](const auto& spec){return spec.slot==si;});
        if(bound==entries.end()||!bound->record||bound->bone)return fail("part-swap-bone requires one visible swap");
        bound->bone=r.bone;
    }
    for(const auto& ref:refs){
        line=ref.line;
        const auto mi=index(next.moves,ref.move),pi=index(next.projectiles,ref.projectile),si=index(next.stocks,ref.stock);
        if(mi==next.moves.size()||pi==next.projectiles.size()||(ref.stock!="none"&&si==next.stocks.size()))return fail("unresolved move, stock or projectile");
        auto& m=next.moves[mi];
        if(ref.frame>=m.duration||m.releases.size()>=kBorgBattleReleases||
           (!m.releases.empty()&&m.releases.back().frame>=ref.frame)||
           (ref.cost&&ref.cost>next.stocks[si].capacity))return fail("release order, action window or stock cost");
        const BorgBattleRelease release{ref.frame,u8(ref.cost?si:255),u8(ref.cost),u8(pi)};
        m.releases.push_back(release);
    }
    for(const auto& ref:release_sounds){
        line=ref.line;const auto mi=index(next.moves,ref.move);
        if(mi==next.moves.size())return fail("unresolved move for release sound");
        auto& releases=next.moves[mi].releases;
        const auto r=std::find_if(releases.begin(),releases.end(),[&](const auto& release){return release.frame==ref.frame;});
        if(r==releases.end()||!r->cost||!r->debit_sound.empty())return fail("release sound requires one paid marker");
        r->debit_sound=ref.path;
    }
    std::array<unsigned,kBorgBattleMoves> legacy_followups{};
    for(const auto& ref:additional_releases){
        line=ref.line;const auto mi=index(next.moves,ref.move),pi=index(next.projectiles,ref.projectile);
        if(mi==next.moves.size()||pi==next.projectiles.size())return fail("unresolved move or projectile for release-extra");
        auto& releases=next.moves[mi].releases;
        const auto r=std::find_if(releases.begin(),releases.end(),[&](const auto& release){return release.frame==ref.frame;});
        if(r==releases.end()||!r->cost)return fail("release follow-up requires one paid marker");
        const auto mask=1u<<unsigned(r-releases.begin());
        if((legacy_followups[mi]&mask)||(ref.legacy&&r->count)||r->count==r->followups.size())
            return fail("mixed, duplicate or excessive release follow-ups");
        if(ref.legacy)legacy_followups[mi]|=mask;
        r->followups[r->count++]=u8(pi);
    }
    for(const auto& ref:release_pairs){
        line=ref.line;const auto mi=index(next.moves,ref.move);
        if(mi==next.moves.size())return fail("unknown move for release return");
        auto& releases=next.moves[mi].releases;
        const auto r=std::find_if(releases.begin(),releases.end(),[&](const auto& release){return release.frame==ref.frame;});
        if(r==releases.end()||r->return_pair)return fail("release return needs one declared marker");
        r->return_pair=true;
        if(!borg_battle_release_valid(next,*r))return fail("grouped return requires a one-unit return-only pool and two single projectiles");
    }
    for(const auto& r:entry_stocks){
        line=r.line;
        const auto mi=index(next.moves,r.move),si=index(next.stocks,r.stock);
        if(mi==next.moves.size()||si==next.stocks.size()||next.moves[mi].entry_stock||
           r.minimum>next.stocks[si].capacity)return fail("unknown, duplicate or unreachable entry-stock binding");
        next.moves[mi].entry_stock=BorgBattleEntryStock{u8(si),u8(r.minimum)};
    }
    for(const auto& r:placement_cooldowns){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].placement_cooldown)
            return fail("placement-cooldown needs one declared move");
        next.moves[mi].placement_cooldown=r.ticks;
    }
    for(const auto& r:volleys){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].turning_volley)return fail("turning-volley needs one declared move");
        next.moves[mi].turning_volley=r.spec;
    }
    for(const auto& r:release_gates){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].release_gate)return fail("release-aim-gate needs one declared move");
        next.moves[mi].release_gate=r.spec;
    }
    for(const auto& r:ranges){
        line=r.line;const auto move=index(next.moves,r.move);
        if(move==next.moves.size()||next.moves[move].entry_range)return fail("unknown or duplicate range move");
        next.moves[move].entry_range=r.distance;
    }
    for(const auto& m:melee){
        line=m.line;const auto move=index(next.moves,m.move);
        if(move==next.moves.size()||next.moves[move].melee)return fail("unknown or duplicate melee move");
        if(m.shape.last>=next.moves[move].duration)return fail("melee window extends outside move");
        next.moves[move].melee=m.shape;
    }
    for(const auto& r:extra_melees){
        line=r.line;const auto move=index(next.moves,r.move);
        if(move==next.moves.size())return fail("unknown melee move");
        auto& m=next.moves[move];
        if(!m.melee&&r.shape.centered){m.melee=r.shape;continue;}
        if(!m.melee)return fail("extra melee needs one declared primary melee move");
        if(r.shape.last>=m.duration||m.extra_melee.size()>=kBorgBattleMeleeWindows-1)
            return fail("extra melee window outside move or window budget");
        m.extra_melee.push_back(r.shape);
    }
    for(auto& move:next.moves)
        std::sort(move.extra_melee.begin(),move.extra_melee.end(),
                  [](const auto& a,const auto& b){return a.first<b.first;});
    for(const auto& [at,id,spec]:shot_phases){
        line=at;const auto mi=index(next.moves,id);
        if(mi==next.moves.size()||next.moves[mi].shot_phases)return fail("unknown or duplicate shot phases");
        next.moves[mi].shot_phases=spec;
    }
    for(const auto& [at,id,spec]:shot_travel){
        line=at;const auto mi=index(next.moves,id);
        if(mi==next.moves.size()||!next.moves[mi].shot_phases||next.moves[mi].shot_travel())
            return fail("shot travel requires unique shot phases");
        next.moves[mi].shot_phases->travel=spec;
    }
    for(const auto& [at,id,speed]:shot_trails){
        line=at;const auto mi=index(next.moves,id);
        if(mi==next.moves.size()||!next.moves[mi].shot_travel()||next.moves[mi].shot_travel()->trail_speed)
            return fail("shot trail requires unique shot travel");
        next.moves[mi].shot_phases->travel->trail_speed=speed;
    }
    for(const auto& [at,id,spec]:shot_aims){
        line=at;const auto mi=index(next.moves,id);
        if(mi==next.moves.size()||next.moves[mi].shot_aim)return fail("unknown or duplicate shot aim");
        next.moves[mi].shot_aim=spec;
    }
    for(const auto& [at,id]:full_body_actions){
        line=at;const auto mi=index(next.moves,id);
        if(mi==next.moves.size()||next.moves[mi].full_body_action)return fail("unknown or duplicate full-body action");
        next.moves[mi].full_body_action=true;
    }
    for(const auto& [at,move,spec]:attached_swings){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].attached_swing)return fail("unknown or duplicate attached swing");
        next.moves[mi].attached_swing=spec;
    }
    for(const auto& r:swings){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||!next.moves[mi].melee)return fail("swing needs a melee move");
        auto& m=next.moves[mi];
        auto* window=m.melee->first==r.first?&*m.melee:nullptr;
        for(auto& extra:m.extra_melee)if(extra.first==r.first){
            if(window)return fail("ambiguous swing start");
            window=&extra;
        }
        if(!window||window->volumes.size()>=kBorgSwingVolumes||r.volume.last>window->last)
            return fail("swing outside window or volume budget");
        window->volumes.push_back(r.volume);
    }
    for(const auto& r:pose_segments){
        line=r.line;const auto move=index(next.moves,r.move);
        if(move==next.moves.size()||next.moves[move].static_pose||
           next.moves[move].pose_segments.size()>=kBorgBattlePoseSegments)
            return fail("pose-segment needs one animated move and bounded segment count");
        if(r.spec.start>=next.moves[move].duration||next.moves[move].pose_followup||
           next.moves[move].pose_start||next.moves[move].walk_aim||next.moves[move].both_blend)
            return fail("pose-segment conflicts with another pose policy or extends outside move");
        next.moves[move].pose_segments.push_back(r.spec);
    }
    for(auto& move:next.moves){
        std::sort(move.pose_segments.begin(),move.pose_segments.end(),
                  [](const auto& a,const auto& b){return a.start<b.start;});
        if(!move.pose_segments.empty()&&move.pose_segments.front().start)return fail("pose-segment must start at tick zero");
        for(unsigned i=1;i<move.pose_segments.size();++i)
            if(move.pose_segments[i].start<=move.pose_segments[i-1].start)
                return fail("duplicate pose-segment start tick");
    }
    for(const auto& r:combo_nexts){
        line=r.line;const auto move=index(next.moves,r.move),next_move=index(next.moves,r.next);
        if(move==next.moves.size()||next_move==next.moves.size()||move==next_move||
           next.moves[move].combo_next||r.open>=next.moves[move].duration)
            return fail("combo-next needs two declared moves and an open tick inside the move");
        if(next.moves[next_move].button!=next.moves[move].button||
           next.moves[next_move].context!=next.moves[move].context)
            return fail("combo-next stages must share button and context");
        next.moves[move].combo_next=BorgBattleCombo{u8(next_move),r.open,r.requires_hit};
    }
    for(const auto& [at,move]:chain_only){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size())return fail("chain-only needs one declared move");
        next.moves[mi].chain_only=true;
    }
    for(const auto& r:move_drives){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].move_drive||
           unsigned(r.spec.first)+unsigned(r.spec.accelerate_ticks)+unsigned(r.spec.decay_ticks)>
               next.moves[mi].duration||
           unsigned(r.spec.first)+unsigned(r.spec.accelerate_ticks)+unsigned(r.spec.decay_ticks)>600)
            return fail("move-drive needs one move and a bounded drive window inside its duration");
        next.moves[mi].move_drive=r.spec;
    }
    for(const auto& [at,move,share]:move_drive_shares){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].move_drive||!next.moves[mi].move_drive->decay_ticks||
           next.moves[mi].move_drive->decay_share!=1)return fail("move-drive decay share needs one declared decay");
        next.moves[mi].move_drive->decay_share=share;
    }
    for(const auto& [at,move,spec]:step_strikes){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].step_strike)return fail("unknown or duplicate step strike");
        next.moves[mi].step_strike=spec;
    }
    for(const auto& [at,move,spec,landing]:driven_strikes){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].driven_strike())return fail("unknown or duplicate driven strike");
        (landing?next.moves[mi].landing_strike:next.moves[mi].chain_strike)=spec;
    }
    for(const auto& [at,move,spec]:air_strikes){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].air_strike)return fail("unknown or duplicate air strike");
        next.moves[mi].air_strike=spec;
    }
    for(const auto& [at,move,joint,record,sample]:ring_keys){
        line=at;const auto mi=index(next.moves,move);
        if(!move.empty()&&(mi==next.moves.size()||!next.moves[mi].air_strike))return fail("ring needs an air strike");
        auto& ring=move.empty()?next.air_dash_ring:next.moves[mi].strike_ring;
        if(!ring)ring=BorgStrikeRing{joint,{record,false,{}}};
        if(ring->joint!=joint||ring->art.record!=record||ring->art.keys.size()>=16||
           (!ring->art.keys.empty()&&ring->art.keys.back().age>=sample.age))
            return fail("conflicting air ring keys");
        ring->art.keys.push_back(sample);
    }
    for(const auto& [at,move,spec]:slides){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].strike_slide)return fail("unknown or duplicate strike-slide");
        next.moves[mi].strike_slide=spec;
    }
    for(const auto& [at,move,spec]:rushes){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].rush)return fail("unknown or duplicate rush");
        next.moves[mi].rush=spec;
    }
    for(const auto& [at,move,spec]:rush_aims){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].rush||next.moves[mi].rush->aim)
            return fail("rush aim needs one declared rush");
        next.moves[mi].rush->aim=spec;
    }
    for(const auto& [at,move,spec]:rush_tails){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].rush||next.moves[mi].rush->tail)
            return fail("rush rest needs one declared rush");
        next.moves[mi].rush->tail=spec;
    }
    for(const auto& [at,move,spec]:rush_flashes){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].rush||next.moves[mi].rush->flash)
            return fail("rush flash needs one declared rush");
        next.moves[mi].rush->flash=spec;
    }
    for(const auto& [at,move,spec]:rush_cameras){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].rush||next.moves[mi].rush->hit_camera)
            return fail("rush hit camera needs one declared rush");
        next.moves[mi].rush->hit_camera=spec;
    }
    for(const auto& [at,move]:rush_pulses){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].rush||next.moves[mi].rush->pulses)
            return fail("rush pulses need one declared rush");
        next.moves[mi].rush->pulses=true;
    }
    for(const auto& [at,move]:rush_passes){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].rush||next.moves[mi].rush->pass_bodies)
            return fail("rush body pass needs one declared rush");
        next.moves[mi].rush->pass_bodies=true;
    }
    for(const auto& [at,move,spec]:move_approaches){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].move_approach||
           unsigned(spec.first)+unsigned(spec.ticks)>next.moves[mi].duration||
           unsigned(spec.first)+unsigned(spec.ticks)>600)
            return fail("move-approach needs one move and a bounded window inside its duration");
        next.moves[mi].move_approach=spec;
    }
    for(const auto& r:slash_arcs){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||r.spec.last>=next.moves[mi].duration||
           next.moves[mi].slash_arcs.size()>=kBorgBattleSlashArcs)
            return fail("slash-arc needs one move, an in-range window and arc budget");
        next.moves[mi].slash_arcs.push_back(r.spec);
    }
    for(unsigned i=0;i<next.moves.size();++i){
        if(next.moves[i].chain_only&&!std::any_of(next.moves.begin(),next.moves.end(),
           [&](const auto& other){return other.combo_next&&unsigned(other.combo_next->next)==i;}))
            return fail("chain-only move needs an incoming combo-next");
    }
    for(const auto& i:inputs){
        line=i.line;const auto move=index(next.moves,i.move);
        if(move==next.moves.size())return fail("unknown activation or repeat move");
        auto& m=next.moves[move];
        if(m.activation!=BorgBattleActivation::Press||m.hold_cycles)return fail("duplicate or incompatible activation and repeat");
        if(i.activation!=BorgBattleActivation::Press){
            m.activation=i.activation;
            if(i.activation==BorgBattleActivation::ReleaseWindow){m.minimum_hold=i.first;m.maximum_hold=i.second;}
            else{m.maximum_hold=i.first;m.tap_window=i.second;}
        }else{
            if(m.melee||m.releases.size()!=1||!m.releases.front().cost)return fail("held repeat requires one paid projectile release and no melee window");
            m.hold_cycles=u8(i.first);
        }
    }
    for(const auto& h:held_fire){
        line=h.line;
        const auto mi=index(next.moves,h.move),si=index(next.stocks,h.stock),pi=index(next.projectiles,h.projectile);
        if(mi==next.moves.size()||pi==next.projectiles.size()||(h.spec.cost&&si==next.stocks.size()))
            return fail("unresolved held-fire move, stock or projectile");
        auto& m=next.moves[mi];
        if(!m.releases.empty()||m.melee||m.activation!=BorgBattleActivation::Press||m.hold_cycles||m.held_fire||
           (h.spec.cost&&h.spec.cost>next.stocks[si].capacity))return fail("held fire requires its own press-started move and valid cost");
        auto spec=h.spec;spec.stock=u8(spec.cost?si:255);spec.projectile=u8(pi);
        if(!borg_battle_emission_valid(next,spec.stock,spec.cost,spec.projectile))
            return fail("held-fire stock return requires one unit from return-only stock per carrier");
        m.held_fire=spec;
    }
    for(const auto& d:detonations){
        line=d.line;
        const auto mi=index(next.moves,d.move),pi=index(next.projectiles,d.projectile);
        if(mi==next.moves.size()||pi==next.projectiles.size()||!next.projectiles[pi].blast||
           next.projectiles[pi].blast->trigger!=BorgBlastTrigger::Remote)return fail("detonation must name a local remote blast projectile");
        auto& m=next.moves[mi];
        if(m.detonation||d.frame>=m.duration||m.hold_cycles||m.held_fire||
           (d.landed_only&&next.projectiles[pi].floor!=BorgProjectileFloor::Land))
            return fail("duplicate or incompatible detonation marker");
        m.detonation=BorgBattleDetonation{d.frame,u8(pi),d.landed_only};
    }
    for(const auto& [at,move]:first_detonations){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||!next.moves[mi].detonation||next.moves[mi].detonation->first_eligible)
            return fail("detonation-policy needs one declared detonation");
        next.moves[mi].detonation->first_eligible=true;
    }
    if(placement_command){
        const auto& ref=*placement_command;
        line=ref.line;
        const auto si=index(next.stocks,ref.stock),pi=index(next.projectiles,ref.projectile);
        if(si==next.stocks.size()||pi==next.projectiles.size())
            return fail("placement-command needs a local paid stock and placement projectile");
        next.placement_command=BorgBattlePlacementCommand{u8(si),u8(pi)};
        if(!borg_placement_command_valid(next))
            return fail("placement-command requires exclusive X and an exact one-unit B placement route");
    }
    for(const auto& ref:placement_areas){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_hp||next.projectiles[pi].placement_terminal_area||
           (borg_placement_area_needs_command(ref.spec.trigger)&&
            (!next.placement_command||next.placement_command->projectile!=pi)))
            return fail("terminal area needs one declared paid parent and a matching command for the command trigger");
        next.projectiles[pi].placement_terminal_area=ref.spec;
    }
    if(placement_sounds){
        line=placement_sounds->line;const auto pi=index(next.projectiles,placement_sounds->projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area)
            return fail("placement sounds need a terminal area");
        next.projectiles[pi].placement_terminal_area->sounds=placement_sounds->paths;
    }
    for(const auto& r:area_keys){
        line=r.line;const auto pi=index(next.projectiles,r.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].area_layers())return fail("area visual needs an area");
        auto& shot=next.projectiles[pi];
        auto& layers=shot.impact_area?shot.impact_area->layers:shot.placement_terminal_area->layers;
        auto it=std::find_if(layers.begin(),layers.end(),[&](const auto& layer){return layer.record==r.record;});
        if(it==layers.end()){
            if(layers.size()>=kBorgAreaLayers)return fail("too many area layers");
            layers.push_back({r.record,r.material_zero,{}});it=layers.end()-1;
        }
        if(it->material_zero!=r.material_zero||it->keys.size()>=16||(!it->keys.empty()&&r.key.age<=it->keys.back().age))
            return fail("conflicting or unordered area visual keys");
        it->keys.push_back(r.key);
    }
    for(const auto& ref:placement_area_tails){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area||
           next.projectiles[pi].placement_terminal_area->retire_delay)
            return fail("placement-terminal-area-tail needs one declared area");
        next.projectiles[pi].placement_terminal_area->retire_delay=ref.delay;
    }
    for(const auto& ref:placement_area_hits){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area||
           next.projectiles[pi].placement_terminal_area->owned_placement_damage)
            return fail("placement-terminal-area-hit needs one declared area");
        next.projectiles[pi].placement_terminal_area->owned_placement_damage=ref.damage;
    }
    for(const auto& ref:placement_area_friendly){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area||
           next.projectiles[pi].placement_terminal_area->friendly.enabled())
            return fail("placement-terminal-area-friendly needs one declared area");
        next.projectiles[pi].placement_terminal_area->friendly=ref.friendly;
    }
    for(const auto& ref:placement_area_bodies){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area||
           next.projectiles[pi].placement_terminal_area->pose_receivers)
            return fail("placement-terminal-area-body needs one declared area");
        next.projectiles[pi].placement_terminal_area->pose_receivers=true;
    }
    for(const auto& ref:placement_area_amounts){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area||
           next.projectiles[pi].placement_terminal_area->ordered_amount)
            return fail("placement-terminal-area-amount needs one declared area");
        next.projectiles[pi].placement_terminal_area->ordered_amount=ref.amount;
    }
    for(const auto& ref:placement_area_reactions){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area||
           next.projectiles[pi].placement_terminal_area->reaction_flight)
            return fail("placement-terminal-area-reaction needs one declared area");
        next.projectiles[pi].placement_terminal_area->reaction_flight=ref.spec;
    }
    for(const auto& ref:placement_area_reaction_poses){
        line=ref.line;const auto pi=index(next.projectiles,ref.projectile);
        if(pi==next.projectiles.size()||!next.projectiles[pi].placement_terminal_area)
            return fail("placement-terminal-area-reaction-pose needs a declared area");
        auto& flight=next.projectiles[pi].placement_terminal_area->reaction_flight;
        if(!flight||flight->retained_pose_ticks)return fail("placement-terminal-area-reaction-pose needs one declared reaction");
        flight->retained_pose_ticks=ref.ticks;
    }
    for(const auto& g:guards){
        line=g.line;const auto mi=index(next.moves,g.move);
        if(mi==next.moves.size())return fail("unknown guard move");
        auto& m=next.moves[mi];
        if(m.guard||m.hold_cycles||m.held_fire||g.spec.last>=m.duration)return fail("duplicate or incompatible guard window");
        m.guard=g.spec;
    }
    for(auto& e:emitters){
        line=e.line;
        const auto mi=index(next.moves,e.watches),pi=index(next.projectiles,e.projectile);
        if(index(next.emitters,e.spec.id)!=next.emitters.size()||mi==next.moves.size()||pi==next.projectiles.size()||
           (next.moves[mi].releases.empty()&&!next.moves[mi].held_fire)||
           next.projectiles[pi].stock_return!=BorgProjectileReturn::None||next.projectiles[pi].rewind_hit||
           next.projectiles[pi].plant_on_stage!=255||next.projectiles[pi].socket)
            return fail("duplicate emitter, missing firing action or child projectile needs owner stock/anchor authority");
        e.spec.watches=u8(mi);e.spec.projectile=u8(pi);next.emitters.push_back(std::move(e.spec));
    }
    for(const auto& d:deployments){
        line=d.line;
        const auto mi=index(next.moves,d.move),ei=index(next.emitters,d.emitter);
        if(mi==next.moves.size()||ei==next.emitters.size())return fail("unknown emitter or deployment move");
        auto& m=next.moves[mi];
        if(d.frame>=m.duration||m.hold_cycles||m.held_fire||
           std::any_of(m.emitters.begin(),m.emitters.end(),[&](const auto& r){return r.emitter==ei;}))
            return fail("duplicate or incompatible deployment marker");
        m.emitters.push_back({d.frame,u8(ei)});
    }
    for(const auto& [at,set]:anchor_returns){
        line=at;const auto si=index(next.anchor_sets,set);
        if(si==next.anchor_sets.size()||next.anchor_sets[si].return_on_reach)return fail("anchor-return needs one declared set");
        next.anchor_sets[si].return_on_reach=true;
    }
    for(auto& a:anchors){
        line=a.line;
        const auto mi=index(next.moves,a.move),si=index(next.anchor_sets,a.set),pi=index(next.stocks,a.stock);
        if(mi==next.moves.size()||si==next.anchor_sets.size()||(a.marker.cost&&(pi==next.stocks.size()||
           a.marker.cost>next.stocks[pi].capacity)))return fail("unresolved anchor marker or stock pool");
        auto& m=next.moves[mi];
        if(m.held_fire||m.hold_cycles||m.anchors.size()>=kBorgBattleAnchors||a.marker.frame>=m.duration||
           (!m.anchors.empty()&&a.marker.frame<=m.anchors.back().frame))return fail("duplicate or incompatible anchor marker");
        a.marker.set=u8(si);a.marker.stock=u8(a.marker.cost?pi:255);m.anchors.push_back(a.marker);
    }
    for(const auto& r:anchor_fences){
        line=r.line;const auto si=index(next.anchor_sets,r.set);
        if(si==next.anchor_sets.size()||next.anchor_sets[si].fence)return fail("anchor-fence needs one declared anchor set");
        next.anchor_sets[si].fence=r.spec;
    }
    for(const auto& [set,recoil]:fence_recoils){
        const auto si=index(next.anchor_sets,set);
        if(si==next.anchor_sets.size()||!next.anchor_sets[si].fence||next.anchor_sets[si].fence->recoil)
            return fail("fence-recoil needs one declared fence");
        next.anchor_sets[si].fence->recoil=recoil;
    }
    for(const auto& r:anchor_offsets){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size())return fail("unknown place-anchor-offset move");
        auto& a=next.moves[mi].anchors;
        const auto marker=std::find_if(a.begin(),a.end(),[&](const auto& m){return m.frame==r.frame;});
        if(marker==a.end()||marker->rewind_speed||marker->forward||marker->height||(!r.forward&&!r.height))
            return fail("place-anchor-offset needs one placement marker and nonzero offset");
        marker->forward=r.forward;marker->height=r.height;
    }
    for(const auto& m:next.moves)if(m.releases.empty()&&!m.melee&&!m.held_fire&&!m.detonation&&!m.guard&&!m.power_field&&
        !m.slow_field&&!m.field&&m.emitters.empty()&&m.anchors.empty())
        return fail("move needs an executable marker or behavior: "+m.id);
    for(const auto& r:pose_followups){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].pose_followup)
            return fail("pose-followup needs one declared move");
        next.moves[mi].pose_followup=r.spec;
        if(!borg_battle_pose_followup_valid(next,next.moves[mi]))
            return fail("pose-followup needs a grounded melee-only move and a switch no later than first contact");
    }
    for(const auto& r:contact_powers){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].contact_power)
            return fail("contact-power needs one declared move");
        next.moves[mi].contact_power=r.base;
        if(!borg_battle_contact_damage_valid(next,next.moves[mi]))
            return fail("contact-power needs a direct melee or projectile-only move");
    }
    for(const auto& [at,move]:contact_minimum_hp){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].contact_minimum_hp)
            return fail("contact-minimum needs one declared move");
        next.moves[mi].contact_minimum_hp=true;
        if(!borg_battle_contact_damage_valid(next,next.moves[mi]))
            return fail("contact-minimum needs a direct melee or projectile-only move");
    }
    for(const auto& r:reaction_mode){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].reaction_mode_declared)
            return fail("reaction-mode needs one declared move");
        auto& m=next.moves[mi];
        m.reaction_mode=r.mode;
        m.reaction_mode_declared=true;
    }
    for(const auto& [at,id]:reaction_roots){
        line=at;const auto mi=index(next.moves,id);
        if(mi==next.moves.size()||next.moves[mi].reaction_linked_owner)
            return fail("reaction-root needs one declared move");
        next.moves[mi].reaction_linked_owner=true;
        if(!borg_battle_reaction_scope_valid(next,next.moves[mi]))
            return fail("linked-owner reaction root requires mode 4 on a direct projectile-only move");
    }
    for(const auto& r:reaction_mode){
        line=r.line;
        if(!borg_battle_reaction_scope_valid(next,next.moves[index(next.moves,r.move)]))
            return fail("reaction mode 4 requires a melee-only contact or an explicit direct projectile reaction-root");
    }
    for(const auto& [at,move]:damage_credit_ladder_moves){
        line=at;const auto mi=index(next.moves,move);
        if(mi==next.moves.size()||next.moves[mi].damage_credit_ladders)
            return fail("damage-credit-ladders needs one declared move");
        next.moves[mi].damage_credit_ladders=true;
    }
    for(const auto& r:contact_tiers){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].contact_tier)
            return fail("contact-tier needs one declared move");
        next.moves[mi].contact_tier=r.tier;
    }
    for(const auto& r:contact_tier_reset_wear){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].contact_tier_reset_wear)
            return fail("contact-tier-reset needs one declared move");
        next.moves[mi].contact_tier_reset_wear=r.wear;
    }
    for(auto& r:contact_sounds){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].contact_sounds[r.band])
            return fail("contact-sound needs one declared move and unique band");
        next.moves[mi].contact_sounds[r.band]=std::move(r.sound);
        if(!borg_battle_contact_sound_valid(next,next.moves[mi]))
            return fail("contact-sound needs a direct move without actor-impact retirement audio");
    }
    for(const auto& r:contact_impacts){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size())return fail("contact-impact needs a declared move");
        auto& layers=next.moves[mi].contact_impacts[r.team];
        if(layers.size()>=kBorgContactImpactLayers)return fail("contact-impact team layer limit");
        layers.push_back(r.spec);
    }
    for(const auto& move:next.moves)if(!borg_battle_contact_impact_valid(next,move))
        return fail("contact-impact needs complete team rows on a direct move without actor-impact retirement art");
    for(const auto& r:contact_pose_holds){
        line=r.line;const auto mi=index(next.moves,r.move);
        if(mi==next.moves.size()||next.moves[mi].contact_pose_hold)
            return fail("contact-pose-hold needs one declared move");
        next.moves[mi].contact_pose_hold=r.spec;
        if(!borg_battle_contact_pose_hold_valid(next,next.moves[mi]))
            return fail("contact-pose-hold needs a native direct move; bodies requires melee");
    }
    if(!borg_damage_roles_valid(next))
        return fail("invalid damage roles or direct move scope; legacy attacker rows cannot mix with split roles or contact tier");
    if(!borg_gameplay_profile_valid(next))return fail("invalid executable definition");
    *out=std::move(next);if(error)error->clear();return true;
}
}
