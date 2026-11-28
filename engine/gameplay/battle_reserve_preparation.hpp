#pragma once

#include "engine/assets/borg_package.hpp"
#include "engine/gameplay/native_battle_mvp_view.hpp"

namespace gf {

// This is a census, not a release receipt. Even an empty set of transient
// effects cannot retire the incumbent or advance a physical seat.
struct BattleReserveGameplayAudit {
    bool incumbent_bound=false;
    bool retiring_input_or_action=false;
    bool aim_mentions_seat=false;
    bool live_motion_authority=false;
    bool deferred_work=false;
    bool historical_ko_debit=false;
    unsigned contact_windows=0,spent_melee_windows=0,retained_carriers=0;
    unsigned numeric_history_edges=0,published_event_edges=0;
};

struct BattleReservePresentationAudit {
    bool model_binding=false,external_model_borrow=false;
    bool frame_open=false;
    unsigned retained_shared_body_textures=0,owned_body_textures=0;
};

// One explicit reserve for a two-seat Force trial. The successor is detached;
// only the outgoing body's scoped presentation can retire here.
class BattleReservePreparation {
public:
    BattleReservePreparation()=default;
    BattleReservePreparation(const BattleReservePreparation&)=delete;
    BattleReservePreparation& operator=(const BattleReservePreparation&)=delete;

    bool declare(const NativeBattleMvp& world,u8 seat,std::string_view id,
                 std::shared_ptr<const BorgGameplayProfile> profile,std::string* error=nullptr){
        if(declared_||!world.ready()||world.tick()||world.result()!=BattleMvpResult::Fighting||
           world.actor_count()!=2||seat>=world.actor_count()||
           world.config().round_rule!=BattleMvpRoundRule::ForceExhaustion||!world.ko_force_remaining())
            return fail(error,"declare one exact reserve at an unopened two-seat Force round");
        if(!borg_package_id_valid(id)||!profile||!NativeBattleMvpBorg::reserve_body_profile(*profile)||
           !borg_gameplay_profile_valid(*profile)||profile==world.config().packages[seat])
            return fail(error,"reserve needs its own normal grounded melee package");
        auto scope=world.presentation_scope();
        if(!world.owns_motion_scope(scope)||!world.config().packages[seat])
            return fail(error,"the physical seat is not owned by this round");
        reserve_id_=id;reserve_=std::move(profile);outgoing_=world.config().packages[seat];
        round_=std::move(scope);seat_=seat;team_=world.actors()[seat].team;declared_=true;
        if(error)error->clear();
        return true;
    }

    bool at_boundary(const NativeBattleMvp& world)const{
        if(!declared_||!world.owns_motion_scope(round_)||world.actor_count()!=2||
           world.result()!=BattleMvpResult::ContinuationRequired||
           world.config().packages[seat_]!=outgoing_.lock()||!world.ko_force_remaining())return false;
        const auto& old=world.actors()[seat_];
        const auto& debit=world.ko_force_debits()[seat_];
        const auto& force=*world.ko_force_remaining();
        return old.team==team_&&old.health==0&&old.action==BattleMvpAction::Defeated&&debit&&
               debit->tick==world.tick()&&debit->team==team_&&debit->after==force[team_]&&
               world.actors()[1-seat_].health&&force[0]&&force[1];
    }

    bool prepare_body(const NativeBattleMvp& world,std::string_view id,
                      const std::shared_ptr<const BorgGameplayProfile>& profile,ByteView model,ByteView prefix,
                      ByteView pose,ByteView motions,std::string* error=nullptr){
        if(!at_boundary(world)||body_)return fail(error,"current unprepared continuation seat required");
        if(id!=reserve_id_||profile!=reserve_)return fail(error,"delivery is not the declared reserve");
        const std::array<ByteView,4> roles{model,prefix,pose,motions};
        constexpr std::array<std::size_t,4> limits{16u<<20,1u<<16,1u<<16,32u<<20};
        for(unsigned i=0;i<roles.size();++i)
            if(!roles[i].data||!roles[i].size||roles[i].size>limits[i])
                return fail(error,"missing or oversized reserve body role");
        auto body=std::make_unique<NativeBattleMvpBorg>();
        if(!body->load_package(profile,model,prefix,pose,motions,error))return false;
        // Do not upload textures, call update() or attach at this stage.
        body_=std::move(body);
        if(error)error->clear();
        return true;
    }

    bool body_prepared(const NativeBattleMvp& world)const{return body_&&at_boundary(world);}

    std::optional<BattleReserveGameplayAudit> audit_gameplay(const NativeBattleMvp& world)const{
        if(!at_boundary(world))return std::nullopt;
        BattleReserveGameplayAudit audit;
        const auto any=[](const auto& rows,auto p){return std::any_of(rows.begin(),rows.end(),p);};
        audit.incumbent_bound=true; // verified by the exact round, definition and KO guard above
        const auto& action=world.package_actions_[seat_];
        audit.retiring_input_or_action=world.previous_[seat_]!=GamePadState{}||action.armed||
            action.move!=BorgBattleActionState::none||action.release_pending||
            any(action.tap_remaining,[](u8 ticks){return ticks!=0;})||any(action.hold_ticks,[](u16 ticks){return ticks!=0;});
        const auto aims_here=[&](u8 target){return target==seat_;};
        audit.aim_mentions_seat=any(world.local_aim_,aims_here)||any(world.cpu_aim_,aims_here);
        audit.live_motion_authority=any(world.motion_producers_,[](const auto& owner){return !owner.expired();})||
            any(world.last_receipts_,[](const auto& receipt){return receipt.serial()!=0;});

        // Either side's resident work can target the same physical slot.
        // Do not assume a carrier is safe just because the retired actor
        // didn't launch it or because its currently cached target differs.
        for(const auto& shot:world.projectiles_)audit.retained_carriers+=!shot.slot_free();
        audit.deferred_work=world.child_request_count_||world.fence_link_count_||
            any(world.fields_,[](const auto& row){return row.id;})||
            any(world.pull_requests_,[](const auto& row){return row.object;})||
            any(world.rewinds_,[](const auto& row){return row.id;})||
            any(world.smoke_clouds_,[](const auto& row){return row.parent;})||
            any(world.ink_,[](const auto& row){return row.object;})||
            any(world.accuracy_,[](const auto& row){return row.object;})||
            any(world.walk_modifiers_,[](const auto& row){return row.ticks;})||
            any(world.fence_recoil_,[](const auto& row){return row.object;})||
            any(world.impact_shapes_,[](const auto& row){return row.object||row.queued;})||
            any(world.impact_trails_,[](const auto& row){return row.parent;})||
            any(world.hazard_patterns_,[](const auto& row){return row.parent;})||
            any(world.impact_hazards_,[](const auto& row){return row.id;})||
            any(world.impact_records_,[](const auto& row){return row.ticks;})||
            any(world.walk_pulses_,[](const auto& row){return row.id;})||
            any(world.remote_requests_,[](const auto& row){return row.active;});
        for(unsigned slot=0;slot<world.actor_count();++slot){
            const auto& melee=world.melee_windows_[slot];
            audit.contact_windows+=bool(melee.object)+bool(world.guard_windows_[slot].remaining);
            audit.spent_melee_windows+=melee.object&&melee.hit;
            audit.deferred_work|=any(world.emitters_[slot],[](const auto& row){return row.id;})||
                any(world.anchor_paths_[slot],[](const auto& row){return row.count;})||
                any(world.pair_returns_[slot],[](const auto& row){return row.pending;});
            if(slot!=seat_){
                const auto& actor=world.actors()[slot];
                audit.numeric_history_edges+=actor.package_hit_chain_owner==seat_;
                for(const auto& hit:actor.hit_history)
                    audit.numeric_history_edges+=hit.type&&hit.slot==seat_;
            }
        }
        for(const auto& event:world.package_events())
            audit.published_event_edges+=event.actor==seat_||event.recipient==seat_;
        audit.historical_ko_debit=world.ko_force_debits_[seat_].has_value();
        return audit;
    }

    // Body-only incumbent view audit. A missing, stale, foreign or
    // unaudited view is a refusal, never a zero-owner observation.
    std::optional<BattleReservePresentationAudit> audit_presentation(
            const NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render)const{
        if(!at_boundary(world)||!view.ready_||view.rendered_tick_!=world.tick()||
           !world.owns_motion_scope(view.rendered_scope_))return std::nullopt;
        const auto& incumbent=view.borgs_[seat_];
        if(incumbent.package_profile_!=outgoing_.lock()||!incumbent.package_profile_||
           !NativeBattleMvpBorg::reserve_body_profile(*incumbent.package_profile_)||!incumbent.package_profile_->part_slots.empty()||
           !incumbent.package_profile_->movement_fx.empty()||incumbent.package_profile_->trailing_chain)
            return std::nullopt;
        const auto base=view.package_body_texture_base(seat_);
        const auto textures=incumbent.scene_.asset().scene.textures.size();
        const auto& receipts=view.package_body_texture_receipts_[seat_];
        if(!textures||textures>2000)return std::nullopt;
        BattleReservePresentationAudit audit;
        audit.frame_open=render.frame_in_progress()||render.model_pass_active();
        auto binding=incumbent.render_binding();
        audit.model_binding=!binding.expired();
        audit.external_model_borrow=binding.use_count()>1;
        if(view.owned_body_mode_){
            const auto& owner=view.owned_body_textures_[seat_];
            if(render.owned_texture_handle(owner,unsigned(textures)))return std::nullopt;
            for(unsigned i=0;i<textures;++i){
                if(!render.owned_texture_handle(owner,i))return std::nullopt;
                ++audit.owned_body_textures;
            }
            return audit;
        }
        if(textures!=receipts.size())return std::nullopt;
        for(unsigned i=0;i<textures;++i){
            if(render.shared_texture_handle(receipts[i])!=base+i)return std::nullopt;
            ++audit.retained_shared_body_textures;
        }
        return audit;
    }

    bool retire_presentation(const NativeBattleMvp& world,NativeBattleMvpView& view,RenderEngine& render,
                             std::string* error=nullptr){
        const auto audit=audit_presentation(world,view,render);
        if(!body_prepared(world)||!audit||!audit->owned_body_textures||!audit->model_binding||
           audit->external_model_borrow||audit->frame_open||view.retired_body_seat_!=255||
           presentation_release_.count()||!render.owned_texture_release_ready(view.owned_body_textures_[seat_]))
            return fail(error,"current unborrowed owned body at a closed frame required");
        auto scope=std::make_shared<const u8>(0);
        auto old_binding=view.borgs_[seat_].render_binding();
        // Remove the old draw owner before the first backend delete. On a
        // failed delete the view remains frozen; a partial return is not a receipt.
        view.retired_body_seat_=seat_;view.retired_body_tick_=world.tick();view.retired_body_round_=round_;
        view.borgs_[seat_]=NativeBattleMvpBorg{};
        if(!old_binding.expired()||!render.release_owned_textures(view.owned_body_textures_[seat_],&presentation_release_))
            return fail(error,"partial presentation retirement; no successor may bind");
        view.body_retirement_scope_=std::move(scope);
        presentation_retirement_scope_=view.body_retirement_scope_;
        if(error)error->clear();
        return true;
    }
    unsigned retired_presentation_textures(const NativeBattleMvp& world,const NativeBattleMvpView& view,
                                           const RenderEngine& render)const{
        return at_boundary(world)&&view.retired_body_world_matches(world)&&view.retired_body_seat_==seat_&&
            view.body_retirement_scope_&&view.body_retirement_scope_==presentation_retirement_scope_.lock()&&
            render.owns_texture_release(presentation_release_)?presentation_release_.count():0;
    }

    u8 seat()const{return seat_;}
    std::string_view reserve_id()const{return reserve_id_;}

private:
    static bool fail(std::string* error,const char* reason){
        if(error)*error=std::string("battle reserve: ")+reason;
        return false;
    }
    std::weak_ptr<const NativeBorgMotionScope> round_;
    std::weak_ptr<const BorgGameplayProfile> outgoing_;
    std::shared_ptr<const BorgGameplayProfile> reserve_;
    std::unique_ptr<NativeBattleMvpBorg> body_;
    RenderOwnedTextureRelease presentation_release_;
    std::weak_ptr<const u8> presentation_retirement_scope_;
    std::string reserve_id_;
    u8 seat_=255,team_=0;
    bool declared_=false;
};

} // namespace gf
