#pragma once
#include "engine/gameplay/battle_ko_observers.hpp"
#include "engine/gameplay/borgs/normal_gred_beam_sasuke_ko_prefix.hpp"

namespace gf {
using GRedSasukeKoObserverEvent=BattleKoObserverEvent;
using GRedSasukeKoObserverSlot=BattleKoObserverSlot;
using GRedSasukeKoObserverSnapshot=BattleKoObserverSnapshot;
using GRedSasukeKoObserverPlan=BattleKoObserverPlan;
inline bool normal_gred_beam_sasuke_ko_observers(NormalGRedNeutralBSource source,
    const GRedBeamSasukeKoPlan& ko,const GRedSasukeKoObserverSnapshot& in,GRedSasukeKoObserverPlan* out){
    if(!source.reviewed()||ko.credit_slot!=source.slot||ko.credit_slot>=6||
       in.slots[ko.credit_slot].team88!=0)return false;
    return battle_ko_observers(ko,in,out);
}
}
