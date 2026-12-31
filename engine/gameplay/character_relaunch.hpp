#pragma once
#include "engine/core/types.hpp"

namespace gf {
// 8006235C advances the lower lane first. 80062284 observes its new
// stage, but still updates the opening program on the completion visit.
struct CharacterRelaunchStages {
    u8 lower_stage=0,upper_stage=0;
    enum class Action {RequestOpening,UpdateOpening,RequestRise,UpdateRise};

    Action begin_lower(){
        if(!lower_stage){lower_stage=1;return Action::RequestOpening;}
        if(lower_stage==1)return Action::UpdateOpening;
        if(lower_stage==2){lower_stage=3;return Action::RequestRise;}
        return Action::UpdateRise;
    }
    void finish_lower(bool done){
        if(lower_stage==1&&done)lower_stage=2;
    }
    Action advance_upper(){
        if(!upper_stage){upper_stage=1;return Action::RequestOpening;}
        if(upper_stage==1){
            if(lower_stage>1)upper_stage=2;
            return Action::UpdateOpening;
        }
        if(upper_stage==2){upper_stage=3;return Action::RequestRise;}
        return Action::UpdateRise;
    }
};
} // namespace gf
