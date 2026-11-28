#pragma once

#include "engine/assets/battle_roster_preset.hpp"
#include "engine/gameplay/battle_reserve_preparation.hpp"

namespace gf {

// The one startup policy exposed to authored roster presets. A poll is an
// input sample, not a simulation visit. No wall-clock or retail visit timer.
class BattleReserveRound {
public:
    enum class Phase {Unarmed,AwaitKo,AwaitNeutral,AwaitAttack,InputAccepted,Ready,Resumed,Blocked};

    bool arm(const BattleRosterPresetReserve& plan,std::string_view loaded_id,
             const std::shared_ptr<const BorgGameplayProfile>& profile,const BorgBattleVisualAssets& body,
             const NativeBattleMvp& world,std::string* error=nullptr){
        if(phase_!=Phase::Unarmed||world.config().damage_indices||world.config().roster_local_players!=2||
           world.config().allow_multi_source||loaded_id!=plan.borg||plan.variant!="normal"||
           !profile||profile->variant!=plan.variant||!profile->ko_force_cost||
           !battle_ko_force_value_valid(*profile->ko_force_cost))
            return BattleReservePreparation::fail(error,"exact normal reserve with KO cost and two local seats required");
        if(!prep_.declare(world,plan.seat,loaded_id,profile,error)||
           !prep_.load_detached_body(body.model,body.prefix,body.pose,body.motions,error))return false;
        if(!prep_.body_->pending_reserve_texture_scope())
            return BattleReservePreparation::fail(error,"reserve contains unsupported body resource owners");
        phase_=Phase::AwaitKo;
        return true;
    }

    // On continuation, complete just the declared handoff. A wrong-seat
    // KO or a release refusal cannot request a different reserve.
    void poll(NativeBattleMvp& world,NativeBattleMvpView& view,RenderEngine& render,const GamePadState& pad){
        if(world.result()!=BattleMvpResult::ContinuationRequired||
           phase_==Phase::Unarmed||phase_==Phase::Resumed||phase_==Phase::Blocked||phase_==Phase::Ready)return;
        if(phase_==Phase::AwaitKo){
            const auto audit=prep_.audit_gameplay(world);
            if(!audit){block("no declared reserve for this KO");return;}
            if(audit->retained_carriers||audit->deferred_work||audit->live_motion_authority||
               audit->contact_windows!=audit->spent_melee_windows){block("live work prevents reserve retirement");return;}
            if(!prep_.retire_presentation(world,view,render,&refusal_)||
               !prep_.retire_gameplay(world,view,render,&refusal_)||
               !prep_.bind_pending_reserve(world,view,render,&refusal_)){
                phase_=Phase::Blocked;return;
            }
            phase_=Phase::AwaitNeutral;
            return;
        }
        if(phase_==Phase::AwaitNeutral){
            if(pad!=GamePadState{})return;
            if(!prep_.open_reserve_input(world,view,render,pad,{},&refusal_)){phase_=Phase::Blocked;return;}
            phase_=Phase::AwaitAttack;
            return;
        }
        if(phase_==Phase::InputAccepted){
            if(!prep_.publish_reserve_receiver(world,view,render,&refusal_)){phase_=Phase::Blocked;return;}
            phase_=Phase::Ready;
            return;
        }
        const u8 held=u8((pad.a?BorgBattleInputs::b:0)|(pad.x?BorgBattleInputs::x:0));
        const u8 previous=std::exchange(held_,held); // even a declined sample cannot become a new edge
        if(!held||previous||!BattleReservePreparation::trial_pad(pad))return;
        auto movement=pad;movement.a=movement.x=false;
        if(!prep_.accept_first_reserve_input(world,view,render,movement,{held,held,0},&refusal_)){
            phase_=Phase::Blocked;return;
        }
        phase_=Phase::InputAccepted;
    }

    bool step(NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render,
              const std::array<GamePadState,2>& pads,const std::array<BorgBattleInputs,2>& buttons,
              const NativeBorgMovementFrame& movement,std::string* error=nullptr){
        if(phase_==Phase::Ready){
            // The first restarted tick consumes only the captured sample.
            // Neither survivor edges nor held attacks from the frozen period enter it.
            if(!prep_.resume_reserve(world,view,render,{},{},error,&movement))return false;
            phase_=Phase::Resumed;
            return true;
        }
        if(phase_==Phase::Resumed)return prep_.step_resumed_reserve(world,view,render,pads,buttons,&movement);
        return BattleReservePreparation::fail(error,"reserve is not ready to resume");
    }

    Phase phase()const{return phase_;}
    u8 seat()const{return prep_.seat();}
    const std::string& refusal()const{return refusal_;}
    const char* phase_name()const{
        switch(phase_){
        case Phase::Unarmed:return "unarmed";
        case Phase::AwaitKo:return "await-ko";
        case Phase::AwaitNeutral:return "await-neutral";
        case Phase::AwaitAttack:return "await-attack";
        case Phase::InputAccepted:return "input-accepted";
        case Phase::Ready:return "receiver-ready";
        case Phase::Resumed:return "resumed";
        case Phase::Blocked:return "blocked";
        }
        return "invalid";
    }
    const char* notice()const{
        const bool first=seat()==0;
        switch(phase_){
        case Phase::AwaitNeutral:return first?"P1 RELEASE CONTROLS":"P2 RELEASE CONTROLS";
        case Phase::AwaitAttack:return first?"P1 PRESS PRIMARY OR SECONDARY":"P2 PRESS PRIMARY OR SECONDARY";
        case Phase::InputAccepted:return "RESERVE INPUT ACCEPTED";
        case Phase::Ready:return "RESERVE READY - STARTING BATTLE";
        case Phase::Blocked:return "DECLARED RESERVE REFUSED";
        default:return "";
        }
    }
private:
    void block(const char* reason){refusal_=reason;phase_=Phase::Blocked;}
    BattleReservePreparation prep_;
    Phase phase_=Phase::Unarmed;
    u8 held_=0;
    std::string refusal_;
};

} // namespace gf
