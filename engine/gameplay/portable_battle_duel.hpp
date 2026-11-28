#pragma once

#include "engine/gameplay/native_battle_mvp.hpp"
#include "engine/gameplay/portable_battle_request.hpp"

namespace gf {

struct PortableBattleInput {
    GamePadState movement;
    BorgBattleInputs attack;
};

// Reuse the native duel's movement and jump decisions, but feed its primary
// attack into the authored action scheduler as explicit held/edge samples.
// Unlike the legacy weapon path, an authored Press cannot retrigger from the
// same held bit. The v1 bridge gives it a deterministic release/repress cycle.
inline PortableBattleInput portable_battle_ai_input(GamePadState pad,u32 tick){
    BorgBattleInputs attack;
    if(pad.a){
        constexpr u32 period=30,hold=18;
        const auto phase=tick%period;
        if(phase<hold)attack.held=BorgBattleInputs::b;
        if(phase==0)attack.pressed=BorgBattleInputs::b;
        if(phase==hold)attack.released=BorgBattleInputs::b;
    }
    pad.a=false;
    return {pad,attack};
}
inline PortableBattleInput portable_duel_enemy_input(const NativeBattleMvp& world){
    return portable_battle_ai_input(world.duel_ai_pad(),world.tick());
}

enum class PortableDuelEnd {Fighting,Win,Loss,Draw,Timeout,Cancelled,ContinuationRequired,ForceTieUnsupported,UnsupportedBattle};

inline const char* portable_duel_end_name(PortableDuelEnd end){
    switch(end){
    case PortableDuelEnd::Fighting:return "fighting";
    case PortableDuelEnd::Win:return "win";
    case PortableDuelEnd::Loss:return "loss";
    case PortableDuelEnd::Draw:return "draw";
    case PortableDuelEnd::Timeout:return "timeout";
    case PortableDuelEnd::Cancelled:return "cancelled";
    case PortableDuelEnd::ContinuationRequired:return "continuation-required";
    case PortableDuelEnd::ForceTieUnsupported:return "force-tie-unsupported";
    case PortableDuelEnd::UnsupportedBattle:return "unsupported-battle";
    }
    return "invalid";
}

// Read only after a simulated tick. KO on the last permitted tick takes
// precedence over expiry. Preserve native refusal reasons before checking
// campaign capabilities; neither a refusal nor a standalone Force win is
// a decision for the portable campaign duel.
inline PortableDuelEnd portable_duel_end(const NativeBattleMvp& world,u32 tick_limit){
    if(!world.ready()||!world.tick())return PortableDuelEnd::Fighting;
    if(world.result()==BattleMvpResult::ContinuationRequired)return PortableDuelEnd::ContinuationRequired;
    if(world.result()==BattleMvpResult::ForceTieUnsupported)return PortableDuelEnd::ForceTieUnsupported;
    if(world.config().round_rule!=BattleMvpRoundRule::Elimination||world.ko_force_remaining()||
       world.actor_count()!=2||world.actors()[0].team!=0||world.actors()[1].team!=1)
        return PortableDuelEnd::UnsupportedBattle;
    switch(world.result()){
    case BattleMvpResult::GRedWins:return PortableDuelEnd::Win; // native slot 0
    case BattleMvpResult::SasukeWins:return PortableDuelEnd::Loss; // native slot 1
    case BattleMvpResult::Draw:return PortableDuelEnd::Draw;
    case BattleMvpResult::ContinuationRequired:
    case BattleMvpResult::ForceTieUnsupported:break;
    case BattleMvpResult::Fighting:
        return tick_limit&&world.tick()>=tick_limit?PortableDuelEnd::Timeout:PortableDuelEnd::Fighting;
    }
    return PortableDuelEnd::UnsupportedBattle;
}

inline std::optional<PortableBattleOutcome> portable_duel_campaign_outcome(PortableDuelEnd end){
    if(end==PortableDuelEnd::Win)return PortableBattleOutcome::Win;
    if(end==PortableDuelEnd::Loss)return PortableBattleOutcome::Loss;
    return {};
}

} // namespace gf
