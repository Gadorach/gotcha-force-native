#pragma once
#include "engine/gameplay/battle_ko_prefix.hpp"
#include "engine/gameplay/borgs/normal_gred_beam_sasuke_post_hit.hpp"

namespace gf {
using GRedBeamSasukeKoInput=BattleKoInput;
using GRedBeamSasukeKoPlan=BattleKoPlan;
inline bool normal_gred_beam_sasuke_ko_prefix(NormalGRedNeutralBSource source,
    const GRedBeamSasukePostHitPlan& hit,const GRedBeamSasukeKoInput& in,GRedBeamSasukeKoPlan* out){
    if(!source.reviewed()||in.credit_slot!=source.slot||in.credit_team88||in.receiver_team88!=1||
       hit.credit_slot!=in.credit_slot||hit.receiver_slot!=in.receiver_slot||
       !hit.request_ko_continuation||!hit.health.write_health||!hit.health.reaches_zero||
       hit.health.current1c6||hit.health.previous1c8<=0||hit.health.amount<hit.health.previous1c8)return false;
    return battle_ko_prefix(in,out);
}
}
