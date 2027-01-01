#pragma once
#include <optional>
#include <span>
#include <type_traits>
#include "engine/assets/borg_gameplay_profile.hpp"
#include "engine/core/source_heading.hpp"
#include "engine/gameplay/borg_air_strike.hpp"
#include "engine/gameplay/borg_planned_strike.hpp"
#include "engine/gameplay/weapon_stock_mode_zero.hpp"

namespace gf {
enum class BorgBattleEventKind:u8 {Started,Marker,StockSpent,StockRefused,StockRefilled,Emitted,EmitRefused,Interrupted,Completed,Hit,Retired,
    ModifierApplied,ModifierRefused,ModifierExpired,PullQueued,PullApplied,PullRefused,PullCancelled,ButtonRelease,Repeated,RepeatStockRefused,
    MeleeArmed,MeleeRefused,MeleeRetired,HeldFireStarted,HeldFireCadence,HeldFireStopped,BlastTriggered,BlastHit,ProjectileContact,
    ProjectileLanded,Detonation,StockReturned,GuidanceBound,GuidanceEnded,GuardArmed,GuardBlocked,GuardBroken,GuardRetired,
    StageImpact,EmitterDeployed,EmitterDeployRefused,EmitterFired,EmitterFireRefused,EmitterRetired,
    AnchorPlaced,AnchorRefused,RewindQueued,RewindReached,RewindCompleted,RewindStopped,AnchorPathSealed,RewindRefused,AnchorPlanted,
    Tap,DoubleTap,AnchorFallback,SocketLaunch,SocketRefused,AimCommitted,BombProximity,BombFuseCommitted,
    BlastChildren,BlastChildrenRefused,SmokeCreated,SmokeRefused,InkApplied,PowerFieldPlaced,PowerFieldRefused,ShotPowered,
    SlowFieldPlaced,SlowFieldRefused,FieldGuidanceBroken,FieldPlaced,FieldRefused,FieldAnchorLost,
    AccuracyApplied,AccuracyAffected,FlightChildren,FlightChildrenRefused,ImpactChildren,ImpactChildrenRefused,
    ImpactTrailStarted,ImpactTrailRefused,ImpactHazardStarted,ImpactHazardPlaced,ImpactHazardRefused,
    ExtraEmitted,ExtraEmitRefused,WalkPulseCreated,WalkPulseRefused,FieldShotPulled,FieldActorPulled,FieldActorPullRefused,
    FenceRecoilApplied,FenceRecoilRefused,EntryStockRefused,FieldReplaced,LaunchSound,ReleaseSound,ImpactSound,
    ActionSound,ContactSound,ProjectileShapeRefused,ProjectileContactClosed,
    PlacementPublished,PlacementHit,PlacementClosed,PlacementPoseLaunch,PlacementPoseRefused,
    PlacementCooldownArmed,PlacementCooldownRefused,PlacementCommand,PlacementCommandRefused,
    PlacementAreaRequested,PlacementAreaAllocated,PlacementAreaBound,PlacementAreaRefused,
    PlacementAreaPublished,PlacementAreaClosed,PlacementAreaRetired,PlacementAreaHit,PlacementAreaReceiverRefused,
    PlacementFlightStopped,PlacementFlightFloorRefused,PlacementShapeChanged,
    PlacementAreaReactionQueued,PlacementAreaReactionRefused,PlacementAreaReactionStarted,PlacementAreaReactionHandoff,
    PlacementAreaRecoveryPhase,PlacementAreaRecoveryPose,PlacementAreaRecoveryHandoff,
    PlacementAreaAmountRequested,PlacementAreaAmountRefused,SizeContactRefused,
    SizeRecipientEffectReserved,SizeRecipientEffectRefused,SizeRecipientEffectAnchored,SizeRecipientEffectReturned,
    EntryStockEmpty,NeutralContactSound,MotionSound,GroundSound,AirDashSound,Chained,
    SwingHitSound,SwingReleased};
enum class BorgSizeContactRefusal:u16 {PoseUnavailable=1,Excluded,QueueRejected};
enum class BorgSizeRecipientEffectRefusal:u16 {PoolFull=1,PoseUnavailable};
enum class BorgPlacementCommandRefusal:u16 {OwnerUnavailable=1,SimultaneousPress,StockFull,NoPublishedParent};
enum class BorgPlacementAreaRefusal:u16 {NoCarrier=1,NoShape};
enum class BorgBattlePullRefusal:u16 {AlreadyQueued=1,OwnerBusy,NoTravel,SupportUnavailable,TerrainOrBody,RoundEnded};
inline const char* borg_battle_pull_reason(u16 value){
    switch(BorgBattlePullRefusal(value)){
    case BorgBattlePullRefusal::AlreadyQueued:return "already-queued";
    case BorgBattlePullRefusal::OwnerBusy:return "owner-busy";
    case BorgBattlePullRefusal::NoTravel:return "no-travel";
    case BorgBattlePullRefusal::SupportUnavailable:return "support-unavailable";
    case BorgBattlePullRefusal::TerrainOrBody:return "terrain-or-body";
    case BorgBattlePullRefusal::RoundEnded:return "round-ended";
    }
    return "unknown";
}
struct BorgBattleEvent {
    BorgBattleEventKind kind{};
    u32 tick=0,object=0;
    u8 actor=0,move=255,recipient=255;
    u16 frame=0,value=0;
    u32 source_object=0; // optional second identity for object-to-object contact
};
struct BorgBattleInputs {
    // Button bits for gameplay B/X, independent of native pad assignments.
    static constexpr u8 b=1,x=2,mask=b|x;
    static constexpr u8 button(BorgBattleButton n){return u8(1u<<unsigned(n));}
    u8 pressed=0,held=0,released=0;
    bool valid()const{return ((pressed|held|released)&~mask)==0&&(held&released)==0;}
    bool operator==(const BorgBattleInputs&)const=default;
};
// The native target adapter supplies the tracked point and turn inputs.
// A missing target leaves the heading unchanged and sets zero error.
struct BorgVolleyVisit {
    std::optional<f32> distance;
    s16 body=0;
    std::optional<s16> desired;
    bool cancel=false;
    bool walking=false;
    bool shot_yaw_aligned=true;
    std::optional<f32> strike_gap{};
    f32 strike_scale=1;
    bool landing=false;
    bool stepping=false;
    BorgStrikeAim strike_aim{};
    bool air_dash=false;
    bool turn(u16 limit){
        const s32 error=source_heading_wrap(s32(desired.value_or(body))-body);
        body=source_heading_wrap(s32(body)+std::clamp(error,-s32(limit),s32(limit)));
        return std::abs(error)<=limit;
    }
};
struct BorgThrowState {
    std::optional<s16> angle;
    u16 remaining=0;
    bool stationary_pending=false,paid_visit=false;

    void request(const BorgThrowAim& spec,bool walking){
        *this={};
        remaining=spec.budget;
        if(walking)angle=0;
    }
    bool steer(const BorgThrowAim& spec,const BorgWalkAimPose& pose,BorgVolleyVisit& target){
        // 8006FC24/8006FE54: only a miss consumes aim time. An arc
        // refusal selects the two-lane entry even on the cue visit.
        bool ready=false;
        if(angle){
            const int error=source_heading_wrap(s32(target.desired.value_or(target.body))-target.body);
            if(std::abs(error)>pose.limit){
                stationary_pending=true;
                return false;
            }
            const int change=std::clamp(error,-16384,16384)-*angle;
            ready=std::abs(change)<=pose.turn;
            *angle=s16(*angle+std::clamp(change,-int(pose.turn),int(pose.turn)));
        }else ready=target.turn(spec.stationary_turn);
        if(!ready&&remaining)--remaining;
        return ready||!remaining;
    }
};
struct BorgVolleyState {
    s32 aim_left=0;
    u16 rearm_left=0,blend_left=0;
    s8 upper_event=0;
    bool post_release=false,buffered=false;

    void request_successor(const BorgTurningVolley& spec){
        // 800C97BC requests the shot prefix with (duration, mode) = (4,1)
        // or authored defaults on a negative event. Opcode 13 consumes
        // only duration. The prefix writes +1 even while blending.
        blend_left=upper_event<0?0:spec.repeat_blend;
        upper_event=1;
        buffered=post_release=false;
    }

    // 800C96C0: sample the upper event again after the VM visit. Only
    // that visit sees zero step. Aim failure still spends a whole step.
    template<class Vm,class Aim>
    bool wait(const BorgTurningVolley& spec,Vm vm,Aim aim){
        upper_event=vm(upper_event?0:1);
        if(!aim()&&--aim_left>0)return false;
        if(!upper_event)return false;
        // 800C9F40 prepares both clocks even on a refused debit.
        post_release=true;aim_left=spec.repeat_budget;rearm_left=spec.rearm;
        return true;
    }
};
struct BorgBattleActionState {
    static constexpr u8 none=255;
    u8 move=none;u16 frame=0;
    u8 cycle=0,armed=0;
    bool combo_latched=false,hit_latched=false;
    u16 rush_hit_frame=0;
    u16 shot_turn_left=0,shot_fall_left=0;
    BorgAirStrikeState air_strike{};
    BorgPlannedStrikeState planned_strike{};
    BorgStepStrikeState step_strike{};
    u16 recovery_left=0; // +694; normal row selection sets +595 before its guard
    unsigned rush_rest(const BorgRush& r)const{
        return rush_hit_frame?unsigned(rush_hit_frame)+r.through:r.rest();
    }
    std::array<u16,2> hold_ticks{};
    std::array<u8,2> tap_remaining{};
    std::array<u32,kBorgBattleMoves> spin{}; // per move, so switching weapons cannot transfer spin
    std::array<u16,kBorgBattleMoves> placement_cooldown{};
    u16 fire_gap=0;
    u16 release_wait=0;
    bool release_pending=false;
    BorgVolleyState volley{};
    BorgThrowState throwing{};
    std::array<WeaponStockModeZeroState,kBorgBattleStocks> stocks{};
    void reset(const BorgGameplayProfile& p){
        *this={};
        for(unsigned i=0;i<p.stocks.size();++i){
            const auto& s=p.stocks[i];
            stocks[i]={s16(s.capacity),s16(s.capacity),s16(s.refill_ticks),0};
        }
    }
    void cancel_action(){move=none;frame=0;cycle=0;rush_hit_frame=shot_turn_left=shot_fall_left=0;combo_latched=hit_latched=false;spin={};fire_gap=release_wait=0;release_pending=false;volley={};throwing={};air_strike={};planned_strike={};step_strike={};discard_input();}
    void discard_input(){armed=0;hold_ticks={};tap_remaining={};}
    static WeaponStockRefillMode stock_mode(const BorgBattleStockDefinition& spec){
        if(spec.add_on_debit)return WeaponStockRefillMode::AddOnDebit;
        return spec.refill_ticks?WeaponStockRefillMode::SeedOnDepletion:WeaponStockRefillMode::ClearClockOnDebit;
    }
    // Read-only admission probe. Only the scheduler advances clocks or
    // commits a debit at a release marker.
    bool stock_ready(const BorgGameplayProfile& profile,u8 channel,u8 amount)const{
        if(!amount)return true;
        if(channel>=profile.stocks.size()||channel>=stocks.size())return false;
        WeaponStockPlan check;
        return weapon_stock_plan(stocks[channel],stock_mode(profile.stocks[channel]),
                                 WeaponStockOperation::CheckOnly,amount,&check)&&check.accepted;
    }
    // Called after movement, before contact. Prior accepted damage interrupts
    // before this visit's marker; new contact is delivered by the world later.
    // Only an explicit placement may return stock on carrier refusal.
    template<class Emit,class Trace,class Pair=std::nullptr_t>
    void visit(const BorgGameplayProfile& p,const BorgBattleInputs& input,bool grounded,bool interrupted,Emit emit,Trace trace,
               std::optional<f32> entry_distance={},u8 available_anchors=0,Pair pair=nullptr,
               std::optional<f32> aim_error={},BorgVolleyVisit* target=nullptr){
        if(move==none&&recovery_left)--recovery_left;
        for(unsigned i=0;i<p.stocks.size();++i){
            if(!p.stocks[i].refill_ticks)continue;
            auto& s=stocks[i];const auto old=s.current;
            if(p.stocks[i].add_on_debit)weapon_stock_mode_one_refill(s,s16(p.stocks[i].capacity),1,false,&s);
            else weapon_stock_mode_zero_refill(s,s16(p.stocks[i].capacity),1,false,&s);
            if(s.current!=old)trace(BorgBattleEventKind::StockRefilled,none,0,0,u16(s.current));
        }
        std::array<std::optional<u16>,2> released;
        if(interrupted)discard_input();
        else for(unsigned i=0;i<released.size();++i){
            const auto bit=u8(1u<<i);
            if(input.pressed&bit){hold_ticks[i]=0;armed|=bit;}
            if((input.released&armed&bit)!=0)released[i]=hold_ticks[i];
            if(!(input.held&bit)){hold_ticks[i]=0;armed&=u8(~bit);}
            else if((armed&bit)&&hold_ticks[i]<=kBorgBattleHoldTicks)++hold_ticks[i];
        }
        std::array<const BorgBattleMove*,2> gesture_spec{};
        for(const auto& candidate:p.moves)
            if(candidate.activation==BorgBattleActivation::Tap||candidate.activation==BorgBattleActivation::DoubleTap)
                gesture_spec[unsigned(candidate.button)]=&candidate;
        std::array<BorgBattleActivation,2> gestures{};
        if(!interrupted)for(unsigned i=0;i<gestures.size();++i)if(const auto* spec=gesture_spec[i]){
            auto& remaining=tap_remaining[i];
            if(released[i]&&*released[i]<=spec->maximum_hold){
                if(remaining){remaining=0;gestures[i]=BorgBattleActivation::DoubleTap;}
                else remaining=u8(spec->tap_window);
            }else if(remaining&&!--remaining)gestures[i]=BorgBattleActivation::Tap;
        }
        auto context_matches=[&](BorgBattleContext context){
            return context==BorgBattleContext::Any||(context==BorgBattleContext::Grounded)==grounded;
        };
        auto range_matches=[&](const BorgBattleMove& action){
            // Capsule battle.toml: the ordinary near role is closed while
            // landing. near_landing does not consult memory.can_attack.
            if(target&&(target->landing||target->stepping)&&(action.strike_slide||action.chain_strike))return false;
            if(action.landing_strike&&(!target||!target->landing))return false;
            if(action.step_strike&&(!target||!target->stepping||target->landing))return false;
            if(action.air_strike&&target&&target->air_dash&&!action.air_strike->during_dash)return false;
            if(action.air_strike||action.ground_strike()){
                return target&&target->strike_gap&&*target->strike_gap>=0&&std::isfinite(target->strike_scale)&&
                    target->strike_scale>0&&battle_target_close(*target->strike_gap,action.entry_range,target->strike_scale);
            }
            if(const auto& v=action.turning_volley)
                return target&&(!target->distance||*target->distance>v->close_range);
            return !action.entry_range||(entry_distance&&*entry_distance<=action.entry_range);
        };
        for(unsigned i=0;i<p.moves.size();++i){
            auto& remaining=placement_cooldown[i];
            if(!remaining||!--remaining)continue;
            const auto& action=p.moves[i];
            if(!interrupted&&context_matches(action.context)&&range_matches(action)&&
               (input.pressed&BorgBattleInputs::button(action.button)))
                trace(BorgBattleEventKind::PlacementCooldownRefused,u8(i),0,0,remaining);
        }
        auto launch=[&](u8 stock,u8 cost,u8 attack,std::span<const u8> extras={},bool return_pair=false,bool debit_sound=false){
            if constexpr(std::is_same_v<Pair,std::nullptr_t>){
                if(return_pair){trace(BorgBattleEventKind::EmitRefused,move,frame,0,0);return;}
            }
            if(const auto& link=p.projectiles[attack].rewind_hit;link&&!(available_anchors&(1u<<link->set))){
                if(link->fallback==255){trace(BorgBattleEventKind::AnchorRefused,move,frame,0,link->set);return;}
                attack=link->fallback;trace(BorgBattleEventKind::AnchorFallback,move,frame,0,attack);
            }
            const auto& projectile=p.projectiles[attack];
            if(cost){
                auto& s=stocks[stock];WeaponStockPlan spend;
                const auto mode=stock_mode(p.stocks[stock]);
                if(!weapon_stock_plan(s,mode,WeaponStockOperation::Debit,cost,&spend)||!spend.accepted){
                    trace(BorgBattleEventKind::StockRefused,move,frame,0,u16(s.current));return;
                }
                s=spend.state;trace(BorgBattleEventKind::StockSpent,move,frame,0,u16(s.current));
                if(debit_sound)trace(BorgBattleEventKind::ReleaseSound,move,frame,0,0);
            }
            const u8 return_stock=return_pair||(projectile.stock_return==BorgProjectileReturn::None&&!projectile.placement_hp)?255:stock;
            const u32 first=emit(projectile,move,return_stock);
            trace(first?BorgBattleEventKind::Emitted:BorgBattleEventKind::EmitRefused,move,frame,first,first?projectile.count:0);
            if(!first&&projectile.placement_hp&&cost==1){
                auto& paid=stocks[stock];
                const auto before=paid.current;
                if(weapon_stock_return_one(paid,s16(p.stocks[stock].capacity),&paid)&&paid.current!=before)
                    trace(BorgBattleEventKind::StockReturned,move,frame,0,u16(paid.current));
            }
            // 801305E8..F4: the paid caller plays after the factory returns,
            // including failed allocations. No cue on a failed stock check.
            if(cost&&projectile.placement_terminal_area&&projectile.placement_terminal_area->sounds)
                trace(BorgBattleEventKind::ReleaseSound,move,frame,0,0);
            for(auto extra:extras){
                const auto& followup=p.projectiles[extra];
                const u32 second=emit(followup,move,255);
                trace(second?BorgBattleEventKind::ExtraEmitted:BorgBattleEventKind::ExtraEmitRefused,
                      move,frame,second,second?followup.count:0);
                if constexpr(!std::is_same_v<Pair,std::nullptr_t>){
                    if(return_pair)pair(move,stock,first,second);
                }
            }
        };
        const auto eligible_fire=[&](const BorgBattleMove& action){
            return !interrupted&&context_matches(action.context)&&range_matches(action)&&
                   (input.held&BorgBattleInputs::button(action.button));
        };
        const auto has_entry_stock=[&](const BorgBattleMove& action,u8 index){
            if(!action.entry_stock)return true;
            const auto& gate=*action.entry_stock;
            if(stock_ready(p,gate.stock,gate.minimum))return true;
            trace(BorgBattleEventKind::EntryStockRefused,index,0,0,u16(stocks[gate.stock].current));
            return false;
        };
        const auto max_spin=[](const BorgBattleHeldFire& spec){return u32(spec.warmup)*std::max<u32>(1,spec.cooldown);};
        const auto spin_readout=[&](unsigned i){return u16(1000*spin[i]/max_spin(*p.moves[i].held_fire));};
        for(unsigned i=0;i<p.moves.size();++i){
            const auto& action=p.moves[i];
            if(!action.held_fire||!spin[i])continue;
            if(i==move&&eligible_fire(action)&&!(input.pressed&BorgBattleInputs::button(action.button)))continue;
            const auto& spec=*action.held_fire;
            spin[i]=spec.cooldown&&spin[i]>spec.warmup?spin[i]-spec.warmup:0;
        }
        if(move!=none&&p.moves[move].held_fire){
            const auto& action=p.moves[move];const auto& spec=*action.held_fire;
            const bool fresh=(input.pressed&BorgBattleInputs::button(action.button))!=0;
            if(eligible_fire(action)&&!fresh){
                frame=u16((frame+1)%action.duration); // pose clock only; not a gameplay release cue
                const auto maximum=max_spin(spec);
                spin[move]=std::min(maximum,spin[move]+std::max<u32>(1,spec.cooldown));
                const auto interval=u16(spec.slow_interval-u32(spec.slow_interval-spec.fast_interval)*spin[move]/maximum);
                if(++fire_gap>=interval){
                    fire_gap=0; // refuse or emit, never accumulate a later burst
                    trace(BorgBattleEventKind::HeldFireCadence,move,frame,0,interval);
                    launch(spec.stock,spec.cost,spec.projectile);
                }
                return;
            }
            trace(BorgBattleEventKind::HeldFireStopped,move,frame,0,spin_readout(move));
            if(interrupted)trace(BorgBattleEventKind::Interrupted,move,frame,0,0);
            move=none;frame=0;cycle=0;combo_latched=false;fire_gap=0;
            // A new press can arrive without a separate simulation visit
            // for its preceding release. End the old cadence before reselecting.
            if(!fresh||interrupted)return;
        }
        if(move!=none){
            const auto& action=p.moves[move];
            if(interrupted){
                combo_latched=false;hit_latched=false;
            }else if(action.combo_next&&(!action.chain_strike||planned_strike.stage==BorgPlannedStrikeState::Stage::Driven)){
                if(input.pressed&BorgBattleInputs::button(action.button))combo_latched=true;
                if(combo_latched&&frame>=action.combo_next->open&&
                   (!action.combo_next->requires_hit||hit_latched)){
                    const auto next=action.combo_next->next;
                    if(next>=p.moves.size()){combo_latched=false;return;}
                    if(action.chain_strike)planned_strike.link();
                    move=next;frame=0;++cycle;combo_latched=hit_latched=false;
                    trace(BorgBattleEventKind::Chained,move,0,0,cycle);
                    return;
                }
            }else combo_latched=false;
            const auto aims=[&](){
                return aim_error&&std::isfinite(*aim_error)&&std::abs(*aim_error)<=action.release_gate->half_angle;
            };
            const auto pay_release=[&](const BorgBattleRelease& release){
                launch(release.stock,release.cost,release.projectile,
                       {release.followups.data(),release.count},release.return_pair,!release.debit_sound.empty());
            };
            if(const auto& spec=action.throw_aim;spec&&!throwing.paid_visit){
                if(interrupted||!target){
                    trace(BorgBattleEventKind::Interrupted,move,frame,0,0);cancel_action();return;
                }
                if(throwing.stationary_pending){
                    // 8006A6FC resets the phase. The next dispatch requests
                    // the stationary clips without a new press or debit.
                    throwing.request(*spec,false);
                    frame=0;
                    return;
                }
                const auto& release=action.releases.front();
                const bool aligned=throwing.steer(*spec,*action.walk_aim,*target);
                // Unit-rate cue adapter: the native frame holds at the
                // published upper event until the handler can spend it.
                if(frame<release.frame&&++frame==release.frame)
                    trace(BorgBattleEventKind::Marker,move,frame,0,0);
                if(frame==release.frame&&aligned){
                    throwing.paid_visit=true;
                    pay_release(release);
                }
                return;
            }
            if(const auto& spec=action.turning_volley){
                if(interrupted||!target){
                    trace(BorgBattleEventKind::Interrupted,move,frame,0,0);cancel_action();return;
                }
                const auto& release=action.releases.front();
                if(!volley.post_release){
                    // Stand-in for the upper VM: qualified unit-step window
                    // only. Hold the cursor on an already published cue.
                    const auto vm=[&](unsigned step){
                        frame=u16(frame+step);
                        return step?s8(frame==release.frame):volley.upper_event;
                    };
                    const bool fresh=!volley.upper_event;
                    const bool due=volley.wait(*spec,vm,[&]{return target->turn(spec->turn_step);});
                    if(fresh&&frame==release.frame)trace(BorgBattleEventKind::Marker,move,frame,0,0);
                    if(due)pay_release(release);
                    return;
                }
                // 800C97BC: latch a new edge before advancing the upper
                // lane. The visit that reaches zero cannot service it yet.
                volley.buffered|=bool(input.pressed&BorgBattleInputs::button(action.button));
                // Unit-step upper VM stand-in: the request and immediate
                // prefix advance use two steps of duration+1. The first
                // ordinary sample follows the blend's frame-zero visit.
                if(volley.blend_left)--volley.blend_left;
                else ++frame;
                const bool service=!volley.rearm_left&&volley.buffered;
                if(volley.rearm_left)--volley.rearm_left;
                if(service){
                    if(!stock_ready(p,release.stock,release.cost)){
                        trace(BorgBattleEventKind::RepeatStockRefused,move,frame,0,u16(stocks[release.stock].current));
                    }else if(grounded){
                        // The grounded successor requests the release prefix
                        // directly. It does not debit until the next wait.
                        volley.request_successor(*spec);
                        frame=release.frame;
                        if(cycle<255)++cycle;
                        trace(BorgBattleEventKind::Repeated,move,frame,0,cycle);
                        trace(BorgBattleEventKind::Marker,move,frame,0,0);
                        return;
                    }else{
                        // No airborne explicit-selector adapter.
                        trace(BorgBattleEventKind::Interrupted,move,frame,0,0);cancel_action();return;
                    }
                }else if(!target->cancel&&frame<action.duration)return;
                trace(BorgBattleEventKind::Completed,move,frame,0,0);
                move=none;frame=0;cycle=0;combo_latched=false;volley={};return;
            }
            if(release_pending){
                if(interrupted){
                    trace(BorgBattleEventKind::Interrupted,move,frame,0,0);cancel_action();
                }else if(aims()||++release_wait>=action.release_gate->timeout){
                    release_pending=false;release_wait=0;pay_release(action.releases.front());
                }
                return;
            }
            unsigned duration=action.duration;
            if(const auto& s=action.step_strike;s&&!interrupted){
                const u16 next=step_strike.tick(*s,target?target->strike_aim:BorgStrikeAim{},
                                                action.entry_range,frame,action.pose_segments.back().start);
                if(next<=frame){frame=next;return;}
            }
            if(const auto* s=action.driven_strike();s&&!interrupted){
                if(!planned_strike.tick(*s,target?target->strike_aim:BorgStrikeAim{},action.entry_range,frame))return;
            }
            if(const auto& s=action.air_strike;s&&!interrupted){
                const auto next=air_strike.next_frame(*s,action.pose_segments.front().blend,frame);
                air_strike.advance(*s);
                if(next==frame)return;
                if(grounded&&next>=action.pose_segments.back().start){
                    recovery_left=s->recovery+1;
                    duration=next;
                }
            }
            if(const auto& phases=action.shot_phases;phases&&!interrupted){
                // 80148968 spends a visit only for a failed turn. The
                // terminal animation flag remains set while the yaw catches up.
                if(frame<action.pose_segments[1].start){
                    const bool aligned=!target||target->shot_yaw_aligned;
                    if(!aligned&&shot_turn_left)--shot_turn_left;
                    if(frame+1==action.pose_segments[1].start&&!aligned&&shot_turn_left)return;
                }
                // 80148AB0 chooses once at the release clip's terminal
                // wait. The fall handler advances no animation program.
                if(shot_fall_left){
                    if(!grounded&&--shot_fall_left)return;
                    if(grounded)recovery_left=phases->landing_recovery+1;
                    duration=frame+1;
                }else if(frame+1==action.pose_segments[2].start&&!grounded){
                    shot_fall_left=phases->fall_ticks;return;
                }
            }
            if(const auto& r=action.rush;r){
                // Contact is reported by the preceding pair pass. The rush
                // moves once before testing the latch and changing velocity.
                if(hit_latched&&!rush_hit_frame&&frame>=r->start&&frame<r->start+r->travel)
                    rush_hit_frame=frame+1;
                const unsigned rest=rush_rest(*r);
                duration=duration-r->rest()+rest;
                // 801650A8: a floor result and a negative mark together
                // preempt the terminal wait. The mark persists after it opens.
                if(r->tail&&grounded&&frame>=rest&&unsigned(frame)+1>=
                   rest+action.pose_segments.back().wait_visit(r->tail->land_mark))
                    duration=unsigned(frame)+1;
            }
            if(interrupted||unsigned(frame)+1>=duration){
                if(!interrupted&&action.hold_cycles>cycle&&context_matches(action.context)&&range_matches(action)&&
                   (input.held&BorgBattleInputs::button(action.button))&&has_entry_stock(action,move)){
                    // Availability is a read-only repeat gate. The later
                    // marker still owns the attempt to debit and allocate.
                    const auto& release=action.releases.front();WeaponStockPlan available;
                    if(weapon_stock_plan(stocks[release.stock],stock_mode(p.stocks[release.stock]),
                        WeaponStockOperation::CheckOnly,release.cost,&available)&&available.accepted){
                        if(action.throw_aim)throwing.request(*action.throw_aim,target&&target->walking);
                        frame=0;++cycle;trace(BorgBattleEventKind::Repeated,move,frame,0,cycle);
                        if(action.aim_lock==frame)trace(BorgBattleEventKind::AimCommitted,move,frame,0,0);
                        return;
                    }
                    trace(BorgBattleEventKind::RepeatStockRefused,move,frame,0,u16(stocks[release.stock].current));
                }
                if(!interrupted&&action.rush&&action.rush->tail)recovery_left=action.rush->tail->recovery+1;
                trace(interrupted?BorgBattleEventKind::Interrupted:BorgBattleEventKind::Completed,move,frame,0,0);
                move=none;frame=0;cycle=0;combo_latched=hit_latched=false;rush_hit_frame=shot_turn_left=shot_fall_left=0;
                air_strike={};planned_strike={};step_strike={};
            }else{
                ++frame;
                if(action.aim_lock==frame)trace(BorgBattleEventKind::AimCommitted,move,frame,0,0);
                for(const auto& release:action.releases)if(release.frame==frame){
                    trace(BorgBattleEventKind::Marker,move,frame,0,0);
                    if(action.release_gate&&!aims())release_pending=true;
                    else pay_release(release);
                }
            }
            return;
        }
        if(interrupted)return;
        for(unsigned i=0;i<p.moves.size();++i){
            const auto& m=p.moves[i];
            if(m.chain_only)continue;
            const auto charge=released[unsigned(m.button)];
            const bool activated=m.activation==BorgBattleActivation::Press?bool(input.pressed&BorgBattleInputs::button(m.button)):
                m.activation==BorgBattleActivation::ReleaseWindow?charge&&*charge>=m.minimum_hold&&*charge<=m.maximum_hold:
                gestures[unsigned(m.button)]==m.activation;
            if(!activated||!context_matches(m.context)||!range_matches(m)||(m.held_fire&&!eligible_fire(m)))continue;
            if(placement_cooldown[i]||(!m.placement_cooldown&&!has_entry_stock(m,u8(i))))continue;
            if(move==none||m.priority>p.moves[move].priority)move=u8(i);
        }
        if(move!=none){
            const auto& chosen=p.moves[move];
            if(chosen.air_strike)air_strike.begin(*chosen.air_strike);
            if(chosen.step_strike){
                step_strike={};
                step_strike.tick(*chosen.step_strike,target->strike_aim,chosen.entry_range,0,chosen.pose_segments.back().start);
            }
            if(const auto* s=chosen.driven_strike()){
                planned_strike={};
                planned_strike.tick(*s,target->strike_aim,chosen.entry_range,0);
            }
            recovery_left=0;
            shot_turn_left=chosen.shot_phases?chosen.shot_phases->turn_budget:0;
            shot_fall_left=0;
            rush_hit_frame=0;
            combo_latched=hit_latched=false;
            if(chosen.throw_aim)throwing.request(*chosen.throw_aim,target&&target->walking);
            if(const auto& v=chosen.turning_volley){
                // 8006A104 probes AFTER installing the row. An empty
                // channel selects feedback, never a lower priority move.
                const auto& r=chosen.releases.front();
                if(!stock_ready(p,r.stock,r.cost))
                    trace(BorgBattleEventKind::EntryStockEmpty,move,0,0,u16(stocks[r.stock].current));
                volley={s32(v->aim_budget)};
                target->turn(v->turn_step); // entry does not spend aim time
            }
            if(chosen.placement_cooldown){
                // Arm on the selected fresh edge, before testing entry
                // stock. Neither the later debit nor its refund owns this clock.
                placement_cooldown[move]=chosen.placement_cooldown;
                trace(BorgBattleEventKind::PlacementCooldownArmed,move,0,0,chosen.placement_cooldown);
                if(!has_entry_stock(chosen,move)){move=none;return;}
            }
            if(chosen.activation==BorgBattleActivation::ReleaseWindow)
                trace(BorgBattleEventKind::ButtonRelease,move,0,0,*released[unsigned(chosen.button)]);
            else if(chosen.activation==BorgBattleActivation::Tap||chosen.activation==BorgBattleActivation::DoubleTap)
                trace(chosen.activation==BorgBattleActivation::Tap?BorgBattleEventKind::Tap:BorgBattleEventKind::DoubleTap,
                    move,0,0,chosen.tap_window);
            cycle=1;trace(BorgBattleEventKind::Started,move,frame,0,0);
            if(chosen.aim_lock==frame)trace(BorgBattleEventKind::AimCommitted,move,frame,0,0);
            if(chosen.held_fire)trace(BorgBattleEventKind::HeldFireStarted,move,0,0,spin_readout(move));
        }
    }
};
}
