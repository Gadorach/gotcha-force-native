#pragma once

#include "engine/assets/battle_roster_preset.hpp"
#include "engine/gameplay/battle_reserve_preparation.hpp"

namespace gf {

// The one startup policy exposed to authored roster presets. A poll is an
// input sample, not a simulation visit. No wall-clock or retail visit timer.
class BattleReserveRound {
public:
    BattleReserveRound()=default;
    BattleReserveRound(const BattleReserveRound&)=delete;
    BattleReserveRound& operator=(const BattleReserveRound&)=delete;

    enum class Phase {Unarmed,AwaitKo,AwaitNeutral,AwaitAttack,InputAccepted,Ready,Resumed,Blocked};
    struct Candidate {
        const BattleRosterPresetReserve& plan;
        std::string_view loaded_id;
        const std::shared_ptr<const BorgGameplayProfile>& profile;
        BorgBattleVisualAssets body;
    };

    bool arm(const BattleRosterPresetReserve& plan,std::string_view loaded_id,
             const std::shared_ptr<const BorgGameplayProfile>& profile,const BorgBattleVisualAssets& body,
             const NativeBattleMvp& world,std::string* error=nullptr){
        const Candidate one{plan,loaded_id,profile,body};
        return arm_queue(std::span(&one,1),world,error);
    }

    bool arm_queue(std::span<const Candidate> candidates,const NativeBattleMvp& world,std::string* error=nullptr){
        static_assert(kBattleRosterReserveCapacity==kBattleMvpRetiredSeatCapacity);
        if(phase_!=Phase::Unarmed||candidates.empty()||candidates.size()>queue_.size()||
           world.config().damage_indices||world.config().roster_local_players!=2||world.config().allow_multi_source||
           std::any_of(world.config().opening_pose.begin(),world.config().opening_pose.end(),
                       [](const auto& row){return row.declared();}))
            return BattleReservePreparation::fail(error,"one bounded reserve queue at an unopened two-local round required");
        const auto seat=candidates.front().plan.seat;
        if(seat>=world.actor_count())return BattleReservePreparation::fail(error,"reserve seat is not in the round");
        auto outgoing=world.config().packages[seat];
        decltype(queue_) detached;
        for(unsigned i=0;i<candidates.size();++i){
            const auto& [plan,loaded_id,profile,body]=candidates[i];
            if(plan.seat!=seat||loaded_id!=plan.borg||plan.variant!="normal"||
               !profile||profile->variant!=plan.variant||!profile->ko_force_cost||
               !battle_ko_force_value_valid(*profile->ko_force_cost)||(i&&plan.borg==candidates.front().plan.borg))
                return BattleReservePreparation::fail(error,"exact normal reserve with KO cost and two local seats required");
            if(i+1<candidates.size()&&!profile->part_slots.empty())
                return BattleReservePreparation::fail(error,"intermediate reserve must have a body-only retirement path");
            auto prep=std::make_unique<BattleReservePreparation>();
            if(!prep->declare_entry(world,seat,loaded_id,profile,i+1,outgoing,error)||
               !prep->load_detached_body(body.model,body.prefix,body.pose,body.motions,error))return false;
            if(!prep->body_->pending_reserve_texture_scope())
                return BattleReservePreparation::fail(error,"reserve contains unsupported body resource owners");
            detached[i]=std::move(prep);
            outgoing=profile;
        }
        queue_=std::move(detached);
        size_=unsigned(candidates.size());
        phase_=Phase::AwaitKo;
        return true;
    }

    // On continuation, complete just the declared handoff. A wrong-seat
    // KO or a release refusal cannot request a different reserve.
    void poll(NativeBattleMvp& world,NativeBattleMvpView& view,RenderEngine& render,const GamePadState& pad){
        if(world.result()!=BattleMvpResult::ContinuationRequired||
           phase_==Phase::Unarmed||phase_==Phase::Blocked||phase_==Phase::Ready)return;
        if(phase_==Phase::AwaitKo||phase_==Phase::Resumed){
            if(bound_==size_){block("declared reserve queue exhausted");return;}
            if(bound_&&!current().closed_current_view(world,view,render)){
                block("current incumbent ownership required for the next queue entry");return;
            }
            auto& next=*queue_[bound_];
            const auto audit=next.audit_gameplay(world);
            if(!audit){block("no declared reserve for this KO");return;}
            if(audit->retained_carriers||audit->deferred_work||audit->live_motion_authority||
               audit->contact_windows!=audit->spent_melee_windows){block("live work prevents reserve retirement");return;}
            if(!next.retire_presentation(world,view,render,&refusal_)||
               !next.retire_gameplay(world,view,render,&refusal_)||
               !next.bind_pending_reserve(world,view,render,&refusal_)){
                phase_=Phase::Blocked;return;
            }
            ++bound_;
            held_=0;
            phase_=Phase::AwaitNeutral;
            return;
        }
        if(phase_==Phase::AwaitNeutral){
            if(pad!=GamePadState{})return;
            if(!current().open_reserve_input(world,view,render,pad,{},&refusal_)){phase_=Phase::Blocked;return;}
            phase_=Phase::AwaitAttack;
            return;
        }
        if(phase_==Phase::InputAccepted){
            if(!current().publish_reserve_receiver(world,view,render,&refusal_)){phase_=Phase::Blocked;return;}
            phase_=Phase::Ready;
            return;
        }
        const u8 held=u8((pad.a?BorgBattleInputs::b:0)|(pad.x?BorgBattleInputs::x:0));
        const u8 previous=std::exchange(held_,held); // even a declined sample cannot become a new edge
        if(!held||previous||!BattleReservePreparation::trial_pad(pad))return;
        auto movement=pad;movement.a=movement.x=false;
        if(!current().accept_first_reserve_input(world,view,render,movement,{held,held,0},&refusal_)){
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
            if(!current().resume_reserve(world,view,render,{},{},error,&movement))return false;
            phase_=Phase::Resumed;
            return true;
        }
        if(phase_==Phase::Resumed)return current().step_resumed_reserve(world,view,render,pads,buttons,&movement);
        return BattleReservePreparation::fail(error,"reserve is not ready to resume");
    }

    Phase phase()const{return phase_;}
    u8 seat()const{return size_?queue_[0]->seat():u8(255);}
    unsigned entries_bound()const{return bound_;}
    std::string_view bound_id()const{return bound_?current().reserve_id():std::string_view{};}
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
    BattleReservePreparation& current(){return *queue_[bound_-1];}
    const BattleReservePreparation& current()const{return *queue_[bound_-1];}
    std::array<std::unique_ptr<BattleReservePreparation>,kBattleRosterReserveCapacity> queue_{};
    unsigned size_=0,bound_=0;
    Phase phase_=Phase::Unarmed;
    u8 held_=0;
    std::string refusal_;
};

} // namespace gf
