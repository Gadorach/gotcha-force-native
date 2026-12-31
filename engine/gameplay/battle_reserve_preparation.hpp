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

struct BattleReserveGameplayRelease {
    unsigned spent_windows_closed=0,history_edges_invalidated=0,journal_edges_removed=0;
};
struct BattleReservePendingBinding {
    BattleMvpPendingReserve entry;
    unsigned textures=0,rigid_parts=0;
};

// One explicit reserve for a two-seat Force trial. Binding, fresh input,
// receiving publication and resuming are separately checked transitions.
class BattleReservePreparation {
    friend class BattleReserveRound;
public:
    BattleReservePreparation()=default;
    BattleReservePreparation(const BattleReservePreparation&)=delete;
    BattleReservePreparation& operator=(const BattleReservePreparation&)=delete;

    bool declare(const NativeBattleMvp& world,u8 seat,std::string_view id,
                 std::shared_ptr<const BorgGameplayProfile> profile,std::string* error=nullptr){
        return declare_entry(world,seat,id,std::move(profile),1,
                             seat<world.actor_count()?world.config().packages[seat]:nullptr,error);
    }

    bool at_boundary(const NativeBattleMvp& world)const{
        return frozen_ko_boundary(world)&&world.retired_gameplay_count_==generation_-1&&
            (generation_==1||world.retired_gameplay_generation(seat_,generation_-1))&&world.config().packages[seat_]&&
            world.config().packages[seat_]==outgoing_.lock();
    }

    bool prepare_body(const NativeBattleMvp& world,std::string_view id,
                      const std::shared_ptr<const BorgGameplayProfile>& profile,ByteView model,ByteView prefix,
                      ByteView pose,ByteView motions,std::string* error=nullptr){
        if(!at_boundary(world)||body_)return fail(error,"current unprepared continuation seat required");
        if(id!=reserve_id_||profile!=reserve_)return fail(error,"delivery is not the declared reserve");
        return load_detached_body(model,prefix,pose,motions,error);
    }

    bool body_prepared(const NativeBattleMvp& world)const{return body_&&(at_boundary(world)||gameplay_return_current(world));}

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
            any(world.ground_pulses_.slots,[](const auto& row){return row.state.allocated;})||
            any(world.strike_rings_,[](const auto& row){return row.generation!=0;})||
            any(world.walk_pulses_,[](const auto& row){return row.id;})||
            any(world.remote_requests_,[](const auto& row){return row.active;});
        for(unsigned slot=0;slot<world.actor_count();++slot){
            const auto& melee=world.melee_windows_[slot];
            unsigned active=0,spent=0;
            for(const auto& slot_state:melee.slots){
                active+=bool(slot_state.object);
                spent+=slot_state.object&&slot_state.hit;
            }
            audit.contact_windows+=active+bool(world.guard_windows_[slot].remaining);
            audit.spent_melee_windows+=spent;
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
        const bool current_view=generation_==1?view.retired_body_seat_==255:
            view.retired_body_seat_==seat_&&view.published_reserve_generation_==generation_&&view.retired_body_world_matches(world);
        if(!body_prepared(world)||!audit||!audit->owned_body_textures||!audit->model_binding||
           audit->external_model_borrow||audit->frame_open||!current_view||
           presentation_release_.count()||!render.owned_texture_release_ready(view.owned_body_textures_[seat_]))
            return fail(error,"current unborrowed owned body at a closed frame required");
        auto scope=std::make_shared<const u8>(0);
        auto old_binding=view.borgs_[seat_].render_binding();
        // Remove the old draw owner before the first backend delete. On a
        // failed delete the view remains frozen; a partial return is not a receipt.
        view.retired_body_seat_=seat_;view.retired_body_tick_=world.tick();view.retired_body_round_=round_;
        view.published_reserve_generation_=0;
        view.body_retirement_scope_.reset();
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
        return (at_boundary(world)||gameplay_return_current(world))&&
            view.retired_body_world_matches(world)&&view.retired_body_seat_==seat_&&
            view.body_retirement_scope_&&view.body_retirement_scope_==presentation_retirement_scope_.lock()&&
            render.owns_texture_release(presentation_release_)?presentation_release_.count():0;
    }

    // Only the already-stopped, two-seat melee trial retires here. Carrier,
    // deferred effect, source motion or unspent contact custody must not be
    // silently cancelled just to make a successor fit this physical seat.
    bool retire_gameplay(NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render,
                         std::string* error=nullptr){
        const auto audit=audit_gameplay(world);
        if(!audit)return fail(error,"current incumbent gameplay boundary required");
        if(audit->retained_carriers||audit->deferred_work||audit->live_motion_authority||
           audit->contact_windows!=audit->spent_melee_windows)
            return fail(error,"live carrier, effect, motion or contact owner prevents gameplay retirement");
        if(!body_prepared(world)||!retired_presentation_textures(world,view,render))
            return fail(error,"matching complete presentation retirement is required");
        for(const auto& p:std::span(world.config().packages).first(2))
            if(!p||!NativeBattleMvpBorg::reserve_body_profile(*p))
                return fail(error,"gameplay retirement supports grounded melee packages only");
        auto scope=std::make_shared<const u8>(0);
        const auto& old=world.actors_[seat_];
        world.retired_gameplay_history_[world.retired_gameplay_count_++]=BattleMvpRetiredSeat{
            seat_,team_,world.config_.packages[seat_]->health,world.tick(),
            old.damage_taken,old.damage_credited,old.hits_taken,old.hits_dealt,*world.ko_force_debits_[seat_],generation_};
        BattleMvpActor vacant;
        vacant.team=team_;vacant.health=0;vacant.action=BattleMvpAction::Defeated;
        vacant.position=old.position;vacant.facing=old.facing; // stopped view's spatial reference, not an active body
        world.actors_[seat_]=std::move(vacant);
        world.config_.packages[seat_].reset();
        world.package_actions_[seat_]={};
        world.previous_[seat_]={};
        world.last_offers_[seat_]={};
        world.last_receipts_[seat_]={};
        world.motion_producers_[seat_].reset();
        world.walk_pulse_distance_[seat_]=0;
        world.walk_modifiers_[seat_]={};
        world.pull_requests_[seat_]={};
        world.guard_windows_[seat_]={};
        world.emitters_[seat_]={};
        world.rewinds_[seat_]={};
        world.anchor_paths_[seat_]={};
        world.pair_returns_[seat_]={};
        world.remote_requests_[seat_]={};
        world.fence_recoil_[seat_]={};
        world.ink_[seat_]={};
        world.accuracy_[seat_]={};
        world.local_aim_[seat_]=255;
        if(seat_>=world.config_.roster_local_players)world.cpu_aim_[seat_-world.config_.roster_local_players]=255;
        for(auto& aim:world.local_aim_)if(aim==seat_)aim=255;
        for(auto& aim:world.cpu_aim_)if(aim==seat_)aim=255;

        // Keep survivor action/stock/HP and ring totals. A historical type
        // can remain, but must never resolve to the next occupant by index.
        auto& other=world.actors_[1-seat_];
        unsigned history=0;
        if(other.package_hit_chain_owner==seat_){
            other.package_hit_chain_owner=255;other.package_hit_chain=0;++history;
        }
        for(auto& hit:other.hit_history)if(hit.type&&hit.slot==seat_){hit.slot=BattleMvpHitRecord::retired_slot;++history;}
        if(world.last_attacker_==seat_)world.last_attacker_=255;
        if(world.last_receiver_==seat_)world.last_receiver_=255;
        world.melee_windows_[seat_]={};
        bool other_melee_hit=false;
        for(const auto& row:world.melee_windows_[1-seat_].slots)other_melee_hit|=row.object&&row.hit;
        if(other_melee_hit)world.melee_windows_[1-seat_]={};
        world.fence_inside_[seat_]={};
        for(auto& row:world.fence_inside_[1-seat_])row[seat_]=false;
        // A completed tick's journal was already published. Do not mint an
        // event on the same tick, re-credit a hit, or let an old edge become
        // an event on the next occupant. Preserve unrelated entries in order.
        auto& journal=world.package_events_;
        const auto end=journal.begin()+world.package_event_count_;
        const auto kept=std::remove_if(journal.begin(),end,[&](const auto& e){return e.actor==seat_||e.recipient==seat_;});
        const auto dropped=unsigned(end-kept);
        std::fill(kept,end,BorgBattleEvent{});
        world.package_event_count_=std::size_t(kept-journal.begin());
        gameplay_release_={audit->spent_melee_windows,history,dropped};
        world.gameplay_retirement_scope_=std::move(scope);
        gameplay_retirement_scope_=world.gameplay_retirement_scope_;
        if(error)error->clear();
        return true;
    }

    std::optional<BattleReserveGameplayRelease> retired_gameplay(const NativeBattleMvp& world)const{
        return gameplay_return_current(world)?std::optional{gameplay_release_}:std::nullopt;
    }

    bool bind_pending_reserve(NativeBattleMvp& world,NativeBattleMvpView& view,RenderEngine& render,
                             std::string* error=nullptr){
        if(!body_prepared(world)||!gameplay_return_current(world)||
           !retired_presentation_textures(world,view,render)||world.pending_reserve_||upload_attempted_||
           render.frame_in_progress()||render.model_pass_active()||!view.ready_||
           view.rendered_tick_!=world.tick()||!world.owns_motion_scope(view.rendered_scope_)||
           !render.owned_texture_count(view.owned_body_textures_[1-seat_]))
            return fail(error,"matching retirements and a current closed view required");
        if(!reserve_->ko_force_cost||!battle_ko_force_value_valid(*reserve_->ko_force_cost)||
           world.actor_generations_[seat_]!=generation_)
            return fail(error,"reserve needs its own KO cost and an unused successor generation");

        // Revalidate the existing authored spawn before installing anything.
        // Positive remaining Force is not a purchase of the next fighter.
        const auto point=world.config_.spawn[seat_];
        const auto& survivor=world.actors_[1-seat_];
        const f32 dx=point.x-survivor.position[0],dz=point.z-survivor.position[2];
        const f32 radius=world.config_.actor_radius;
        f32 clearance=0;
        BattleMvpActor pending;
        if(dx*dx+dz*dz<=4*radius*radius||
           !native_borg_partition_portion(&view,point,{},radius,&clearance)||clearance<1||
           !NativeBattleMvp::floor(&view,point.x,point.z,world.config_.spawn_query_y[seat_],&pending.position[1]))
            return fail(error,"declared reserve spawn is not clear of the retained world");
        NativeBattleMvp::seed_package_actor(pending,*reserve_);
        pending.team=team_;pending.position[0]=point.x;pending.position[2]=point.z;
        pending.facing=native_borg_direction(point,{survivor.position[0],survivor.position[2]});
        pending.aim_facing=pending.facing;
        BorgBattleActionState action;action.reset(*reserve_);
        if(!body_->update(pending,world.tick(),error,&view))return false;
        upload_attempted_=true;
        auto& lease=view.owned_body_textures_[seat_];
        if(!body_->upload_pending_reserve_textures(render,lease))
            return fail(error,"reserve texture group refused; the seat remains vacant");

        // No failing work after this point. This installs a definition and
        // a fresh pose, not an admitted receiver or a controllable actor.
        view.borgs_[seat_]=std::move(*body_);
        body_.reset();
        world.actors_[seat_]=std::move(pending);
        world.config_.packages[seat_]=reserve_;
        world.package_actions_[seat_]=std::move(action);
        world.pending_reserve_=BattleMvpPendingReserve{seat_,++world.actor_generations_[seat_],world.tick()};
        world.gameplay_retirement_scope_.reset();
        bound_=true;
        if(error)error->clear();
        return true;
    }

    std::optional<BattleReservePendingBinding> pending_binding(
            const NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render)const{
        const auto& entry=world.pending_reserve();
        if(!bound_||!entry||entry->seat!=seat_||entry->tick!=world.tick()||
           entry->generation!=generation_+1||entry->generation!=world.actor_generation(seat_)||
           world.result()!=BattleMvpResult::ContinuationRequired||
           !bound_view_current(world,view,render))return std::nullopt;
        const auto& bound=view.borgs_[seat_];
        const unsigned textures=render.owned_texture_count(view.owned_body_textures_[seat_]);
        if(!textures||bound.package_profile_!=reserve_||!bound.presentation_ready_)return std::nullopt;
        const auto rigid=std::count_if(bound.active_parts_.begin(),bound.active_parts_.end(),
                                       [](const auto& part){return part.record!=0;});
        return BattleReservePendingBinding{*entry,textures,unsigned(rigid)};
    }

    // Observe a neutral pad AFTER binding, not the retired owner's pad
    // history. This call authorizes a later edge, not a gameplay visit.
    bool open_reserve_input(const NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render,
                            const GamePadState& pad,const BorgBattleInputs& buttons,std::string* error=nullptr){
        if(input_open_||!stopped_readiness_current(world,view,render))
            return fail(error,"current two-local pending reserve required to open input");
        if(pad!=GamePadState{}||buttons!=BorgBattleInputs{})
            return fail(error,"successor input needs a new neutral sample");
        input_open_=true;
        if(error)error->clear();
        return true;
    }

    bool accept_first_reserve_input(const NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render,
                                    const GamePadState& pad,const BorgBattleInputs& buttons,std::string* error=nullptr){
        if(!input_open_||first_input_||!stopped_readiness_current(world,view,render))
            return fail(error,"one first sample from the open reserve input required");
        // An edge against that neutral baseline may start a hold, but no
        // carried hold, release, pause or restart belongs to this entrant.
        if(!trial_pad(pad)||!buttons.valid()||buttons.released||buttons.pressed!=buttons.held)
            return fail(error,"invalid first reserve input against the neutral baseline");
        first_input_=FirstInput{pad,buttons};
        if(error)error->clear();
        return true;
    }

    bool publish_reserve_receiver(NativeBattleMvp& world,NativeBattleMvpView& view,const RenderEngine& render,
                                  std::string* error=nullptr){
        if(!first_input_||!stopped_readiness_current(world,view,render)||world.pending_reserve_->receiving_published)
            return fail(error,"current unpublished receiver and accepted successor input required");
        BattleMvpVec low{},high{};
        const auto& actor=world.actors_[seat_];
        f32 y=0;
        if(!actor.grounded||!NativeBattleMvp::floor(&view,actor.position[0],actor.position[2],actor.position[1],&y)||
           y!=actor.position[1]||!view.borgs_[seat_].bounds(&low,&high))
            return fail(error,"reserve body or grounded receiver is unavailable");
        view.published_reserve_generation_=world.pending_reserve_->generation;
        world.pending_reserve_->receiving_published=true;
        // The incoming generation can publish its own camera before its first
        // gameplay visit. The surviving seat keeps its current-tick history.
        view.publish_combat_cameras(world);
        if(error)error->clear();
        return true;
    }

    // Resume once with the accepted sample. Subsequent visits still need
    // this trial's view and renderer; ordinary desktop stepping cannot
    // enter this path; a later declaration needs its own retirement proofs.
    bool resume_reserve(NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render,
                        const GamePadState& survivor_pad,const BorgBattleInputs& survivor_buttons,std::string* error=nullptr,
                        const NativeBorgMovementFrame* movement=nullptr){
        if(!first_input_||!stopped_readiness_current(world,view,render)||!world.pending_reserve_->receiving_published||
           !trial_pad(survivor_pad)||!survivor_buttons.valid())
            return fail(error,"both readiness gates and valid survivor input required to resume");
        std::array<GamePadState,2> pads;
        std::array<BorgBattleInputs,2> buttons;
        pads[seat_]=first_input_->pad;buttons[seat_]=first_input_->buttons;
        pads[1-seat_]=survivor_pad;buttons[1-seat_]=survivor_buttons;
        world.result_=BattleMvpResult::Fighting;
        if(!visit(world,view,pads,buttons,movement)){
            world.result_=BattleMvpResult::ContinuationRequired;
            return fail(error,"reserve's first shared visit was refused");
        }
        world.pending_reserve_.reset();
        first_input_.reset();
        if(error)error->clear();
        return true;
    }

    bool step_resumed_reserve(NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render,
                              const std::array<GamePadState,2>& pads,const std::array<BorgBattleInputs,2>& buttons,
                              const NativeBorgMovementFrame* movement=nullptr){
        return bound_&&!world.pending_reserve()&&world.result()==BattleMvpResult::Fighting&&
               view.published_reserve_generation_==world.actor_generation(seat_)&&
               closed_current_view(world,view,render)&&
               std::all_of(pads.begin(),pads.end(),trial_pad)&&visit(world,view,pads,buttons,movement);
    }

    u8 seat()const{return seat_;}
    std::string_view reserve_id()const{return reserve_id_;}

private:
    bool declare_entry(const NativeBattleMvp& world,u8 seat,std::string_view id,
                       std::shared_ptr<const BorgGameplayProfile> profile,u32 generation,
                       const std::shared_ptr<const BorgGameplayProfile>& outgoing,std::string* error){
        if(declared_||!world.ready()||world.has_ground_pose()||world.has_ground_drop_limit()||
           world.has_pose_look()||world.has_area_reaction()||world.has_ordered_area_amount()||
           world.tick()||world.result()!=BattleMvpResult::Fighting||
           world.actor_count()!=2||seat>=world.actor_count()||!generation||generation>kBattleMvpRetiredSeatCapacity||
           world.config().round_rule!=BattleMvpRoundRule::ForceExhaustion||!world.ko_force_remaining())
            return fail(error,"declare an exact reserve at an unopened two-seat Force round");
        if(!borg_package_id_valid(id)||!profile||!NativeBattleMvpBorg::reserve_body_profile(*profile)||
           !borg_gameplay_profile_valid(*profile)||profile==outgoing||profile==world.config().packages[seat])
            return fail(error,"reserve needs its own normal grounded melee package");
        auto scope=world.presentation_scope();
        if(!world.owns_motion_scope(scope)||!outgoing||!world.config().packages[seat])
            return fail(error,"the physical seat is not owned by this round");
        reserve_id_=id;reserve_=std::move(profile);outgoing_=outgoing;
        round_=std::move(scope);seat_=seat;team_=world.actors()[seat].team;generation_=generation;declared_=true;
        if(error)error->clear();
        return true;
    }
    bool load_detached_body(ByteView model,ByteView prefix,ByteView pose,ByteView motions,std::string* error){
        const std::array<ByteView,4> roles{model,prefix,pose,motions};
        constexpr std::array<std::size_t,4> limits{16u<<20,1u<<16,1u<<16,32u<<20};
        for(unsigned i=0;i<roles.size();++i)
            if(!roles[i].data||!roles[i].size||roles[i].size>limits[i])
                return fail(error,"missing or oversized reserve body role");
        auto body=std::make_unique<NativeBattleMvpBorg>();
        if(!body->load_package(reserve_,model,prefix,pose,motions,error))return false;
        // Do not upload textures or attach at this stage.
        body_=std::move(body);
        if(error)error->clear();
        return true;
    }
    struct FirstInput {GamePadState pad;BorgBattleInputs buttons;};
    static bool trial_pad(const GamePadState& pad){
        const auto stick=[](s32 v){return v>=-128&&v<=127;};
        const auto trigger=[](s32 v){return v>=0&&v<=127;};
        return !pad.start&&!pad.y&&!pad.quit_requested&&stick(pad.stick_x)&&stick(pad.stick_y)&&
            stick(pad.cstick_x)&&stick(pad.cstick_y)&&trigger(pad.trigger_l)&&trigger(pad.trigger_r);
    }
    static bool visit(NativeBattleMvp& world,const NativeBattleMvpView& view,const std::array<GamePadState,2>& pads,
                      const std::array<BorgBattleInputs,2>& buttons,const NativeBorgMovementFrame* movement){
        if(!view.split_battle_)return world.step_roster_impl(pads,buttons,false,&view,{},movement,nullptr,nullptr,{},{movement});
        const auto camera=view.combat_camera(world,1,640,224);
        const auto peer=camera?NativeBattleMvpView::movement_frame(*camera):NativeBattleMvpView::movement_frame_for(world,1,640,224);
        return world.step_roster_impl(pads,buttons,false,&view,{},movement,nullptr,nullptr,{},{&peer});
    }
    bool bound_view_current(const NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render)const{
        return world.owns_motion_scope(round_)&&world.config().packages[seat_]==reserve_&&
            view.retired_body_world_matches(world)&&view.retired_body_seat_==seat_&&
            view.body_retirement_scope_&&view.body_retirement_scope_==presentation_retirement_scope_.lock()&&
            render.owns_texture_release(presentation_release_);
    }
    bool closed_current_view(const NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render)const{
        return bound_view_current(world,view,render)&&view.ready_&&view.rendered_tick_==world.tick()&&
            world.owns_motion_scope(view.rendered_scope_)&&!render.frame_in_progress()&&!render.model_pass_active()&&
            render.owned_texture_count(view.owned_body_textures_[seat_])&&
            render.owned_texture_count(view.owned_body_textures_[1-seat_]);
    }
    bool stopped_readiness_current(const NativeBattleMvp& world,const NativeBattleMvpView& view,const RenderEngine& render)const{
        return pending_binding(world,view,render)&&closed_current_view(world,view,render)&&!world.paused()&&
            world.config().roster_local_players==2&&!world.config().allow_multi_source&&
            world.tick()!=std::numeric_limits<u32>::max();
    }
    bool frozen_ko_boundary(const NativeBattleMvp& world)const{
        if(!declared_||!world.owns_motion_scope(round_)||world.actor_count()!=2||
           world.actor_generation(seat_)!=generation_||world.result()!=BattleMvpResult::ContinuationRequired||
           !world.ko_force_remaining())return false;
        const auto& old=world.actors()[seat_];
        const auto& debit=world.ko_force_debits()[seat_];
        const auto& force=*world.ko_force_remaining();
        return old.team==team_&&old.health==0&&old.action==BattleMvpAction::Defeated&&debit&&
               debit->tick==world.tick()&&debit->team==team_&&debit->after==force[team_]&&
               world.actors()[1-seat_].health&&force[0]&&force[1];
    }
    bool gameplay_return_current(const NativeBattleMvp& world)const{
        const auto* retired=world.retired_gameplay_generation(seat_,generation_);
        return frozen_ko_boundary(world)&&retired&&retired->tick==world.tick()&&!world.config().packages[seat_]&&
            world.gameplay_retirement_scope_&&world.gameplay_retirement_scope_==gameplay_retirement_scope_.lock();
    }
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
    BattleReserveGameplayRelease gameplay_release_;
    std::weak_ptr<const u8> gameplay_retirement_scope_;
    std::string reserve_id_;
    u8 seat_=255,team_=0;
    u32 generation_=0;
    bool declared_=false,upload_attempted_=false,bound_=false;
    bool input_open_=false;
    std::optional<FirstInput> first_input_;
};

} // namespace gf
