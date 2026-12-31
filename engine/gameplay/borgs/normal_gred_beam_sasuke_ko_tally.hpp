#pragma once
#include "engine/gameplay/battle_ko_tally.hpp"
#include "engine/gameplay/borgs/normal_gred_beam_sasuke_ko_observers.hpp"

namespace gf {
using GRedSasukeKoTallyInput=BattleKoTallyInput;
using GRedSasukeKoTallyPlan=BattleKoTallyPlan;
inline bool normal_gred_beam_sasuke_ko_tally(NormalGRedNeutralBSource source,
    const GRedSasukeKoObserverPlan& observers,const StoryRewardCounters& counters,
    const GRedSasukeKoTallyInput& in,GRedSasukeKoTallyPlan* out){
    if(!source.reviewed()||in.credit_slot!=source.slot||in.receiver_model3ea!=0x000a)return false;
    return battle_ko_single_tally(observers,counters,in,out);
}
}
