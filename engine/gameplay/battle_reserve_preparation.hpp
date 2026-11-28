#pragma once

#include "engine/assets/borg_package.hpp"
#include "engine/gameplay/native_battle_mvp_borg.hpp"

namespace gf {

// One explicit reserve for a two-seat Force trial. This owns detached body
// resources only. It cannot release, bind, or publish an active world seat.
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
        if(!borg_package_id_valid(id)||!profile||!body_scope(*profile)||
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
    u8 seat()const{return seat_;}
    std::string_view reserve_id()const{return reserve_id_;}

private:
    static bool body_scope(const BorgGameplayProfile& p){
        // Whole-seat texture, effect and sound owners are not reserved here.
        return p.variant=="normal"&&p.movement==BorgBattleMovement::Grounded&&!p.damage_kind&&!p.static_body()&&
               !p.cruise&&!p.flight_ticks&&
               p.projectiles.empty()&&p.emitters.empty()&&p.anchor_sets.empty()&&p.impact_record_bank.empty()&&
               std::all_of(p.movement_sound.begin(),p.movement_sound.end(),[](const auto& path){return path.empty();})&&
               std::all_of(p.moves.begin(),p.moves.end(),[](const auto& move){
                   return borg_battle_direct_melee(move)&&move.action_sound.empty()&&
                          move.contact_impacts[0].empty()&&move.contact_impacts[1].empty()&&
                          std::none_of(move.contact_sounds.begin(),move.contact_sounds.end(),[](const auto& cue){return bool(cue);});
               });
    }
    static bool fail(std::string* error,const char* reason){
        if(error)*error=std::string("battle reserve: ")+reason;
        return false;
    }
    std::weak_ptr<const NativeBorgMotionScope> round_;
    std::weak_ptr<const BorgGameplayProfile> outgoing_;
    std::shared_ptr<const BorgGameplayProfile> reserve_;
    std::unique_ptr<NativeBattleMvpBorg> body_;
    std::string reserve_id_;
    u8 seat_=255,team_=0;
    bool declared_=false;
};

} // namespace gf
