#pragma once

#include "engine/gameplay/portable_battle_duel.hpp"

namespace gf::test {

// A real completed combat tick, independent of the admitted campaign
// world. A single all-target blast can spend both one-HP bodies' Force.
inline bool run_force_result_control(NativeBattleMvp& world,BattleMvpResult expected){
    constexpr std::string_view body=R"(GFBORG-GAMEPLAY 1
variant=normal
health=1
ko-force-cost=90
movement=grounded-v1|5|13|15
rig-prefix=body.prefix
pose-profile=body.pose
idle=0:0
walk=0:1
air=0:2
dash=0:3
)";
    constexpr std::string_view melee=R"(move=opening|b|10|grounded|24|1:1
range=opening|150
melee=opening|9|14|88|38|52|44|12
)";
    constexpr std::string_view blast=R"(projectile=burst|orb|1|1|0|0|0|8|1|0|ignore-floor
actor-contact=burst|ignore
blast=burst|expiry|120|12|all
move=burst|b|10|any|14|0:4
release=burst|3|none|0|burst
)";
    const bool tie=expected==BattleMvpResult::ForceTieUnsupported;
    const bool continued=expected==BattleMvpResult::ContinuationRequired;
    auto attacker=std::make_shared<BorgGameplayProfile>(), defender=std::make_shared<BorgGameplayProfile>();
    if(!borg_read_gameplay_profile(std::string(body)+std::string(tie?blast:melee),attacker.get(),nullptr)||
       !borg_read_gameplay_profile(std::string(body)+std::string(melee),defender.get(),nullptr))return false;
    BattleMvpConfig config;
    config.packages={attacker,defender};
    config.ko_force_pools=BattleKoForcePools{90,u16(continued?180:90)};
    config.round_rule=BattleMvpRoundRule::ForceExhaustion;
    config.spawn={BattlePoint{0,0},BattlePoint{0,100}};
    if(!world.start(config))return false;
    for(unsigned tick=0;tick<32&&world.result()==BattleMvpResult::Fighting;++tick){
        std::array<BorgBattleInputs,2> buttons{};
        if(!tick)buttons[0]={BorgBattleInputs::b,BorgBattleInputs::b,0};
        if(!world.step({},false,nullptr,nullptr,nullptr,nullptr,buttons))return false;
    }
    return world.result()==expected;
}

} // namespace gf::test
