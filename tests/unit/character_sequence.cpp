#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "engine/assets/character_sequence.hpp"

namespace {
using namespace gf;
unsigned checks = 0;
void check(bool ok, const char* why) {
    ++checks;
    if (!ok) { std::fprintf(stderr, "character sequence: %s\n", why); std::abort(); }
}
struct DescriptorResolver {
    bool operator()(u8 family, u8 variant, CharacterSequenceClipDescriptor* out) const {
        if (family != 0) return false;
        if (variant == 1) {
            *out = {true, 0x82, 23, 4 | 1, 1, 5.0f, 1.0f, 2, std::nullopt, 0, 0x65, true};
            return true;
        }
        if (variant == 0) {
            *out = {true, 3, 4, 2, 2, 7.0f, 1.5f, std::nullopt, 5, 1, 0, false};
            return true;
        }
        if (variant == 4) {
            *out = {true, 0x85, 6, 0, 3, 9.0f, 0.75f, std::nullopt, std::nullopt, 2, 0, false};
            return true;
        }
        return false;
    }
};
}

int main() {
    using namespace gf;
    std::vector<u8> script{
        1, 0, 1, 0, 0, 21, 0, 0,                    // start clip: family 0, variant 1, mode 0, speed 21 -> 1.0
        2, 0xff, 0, 3, 4, 5, 0, 0,                  // mark/link/weapon/equipment
        3, 2, 2, 0, 0, 0, 0, 0x40,                  // drive 2, aim+tilt, airborne
        7, 0, 2, 0xff,                             // hands left 2, no right override
        8, 0, 0, 5,                                // feet fixed: 5*(5-1)=20
        9, 0, 0, 7,                                // slash record 7
        10, 3, 3, 10,                              // swing 3, camera group 3 ticks 10
        11, 1, 2, 0,                               // start jets bit 2
        12, 1, 4, 0,                               // open cancels bit 4
        15, 1, 0, 0,                               // heavy leg step
        17, 0, 5, 6,                               // program call 5/6
        0, 1, 0, 10,                               // end: last step, 10 clip ticks
    };
    CharacterSequence sequence; std::string error;
    check(character_sequence_decode({script.data(), script.size()}, DescriptorResolver{}, &sequence, &error) &&
          sequence.steps.size() == 1 && !sequence.repeats_from, "bounded script decodes to one step");
    const auto& step = sequence.steps[0];
    check(step.clip && step.clip->is_common && step.clip->group == 2 && step.clip->index == 23 &&
          step.clip->mirror == CharacterSequenceMirror::Plain && step.clip->loop_frame == 5.0f &&
          step.clip->speed && std::fabs(*step.clip->speed - 1.0f) < 1e-6f &&
          step.clip->scale == 1.0f && step.clip->moves_unit &&
          step.clip->hands.left == 2 && !step.clip->hands.right &&
          step.clip->planting.kind == CharacterSequencePlantingKind::Follow &&
          step.clip->planting.planted.reach == 10.0f && step.clip->planting.planted.free_mask == 1 &&
          step.clip->planting.planted.stiff_mask == 2 && !step.clip->holds_head,
          "clip descriptor fields, loop, speed, scale, hands and planting");
    check(step.mark == 0 && step.link == 3 && step.weapon == 4 && step.equipment == 5 &&
          step.side == CharacterSequenceMirror::Kept, "joint group operation");
    check(step.drive == 2 && step.aims == true && step.tilts == true &&
          step.airborne == true && step.boosts == false,
          "state operation drive/aim/air/boost flags");
    check(step.hands && step.hands->left == 2 && !step.hands->right, "set-hands operation");
    check(step.feet && step.feet->kind == CharacterSequenceFeetKind::Fixed && step.feet->value == 20.0f,
          "feet height operation");
    check(step.slashes.size() == 1 && step.slashes[0] == 7 && step.swing == 3 && step.camera &&
          step.camera->group == 3 && step.camera->ticks == 10, "slash, swing and camera calls");
    check(step.started_jets == 2 && step.stopped_jets == 0 && step.opened_cancels == 4 &&
          step.closed_cancels == 0 && step.treads, "jets, cancel mask and heavy step");
    check(step.calls.size() == 1 && step.calls[0].number == 5 && step.calls[0].value == 6,
          "program call operation");
    check(step.mirror == CharacterSequenceMirror::Kept && step.waits == false && !step.repeats &&
          step.lasts.kind == CharacterSequenceLengthKind::ClipTicks && step.lasts.value == 10.0f,
          "step mirror, wait and clip-tick length");

    // Turned clip: descriptor table selector and front/left/right places.
    std::vector<u8> turned{
        13, 0, 0, 1, 4, 10, 0, 0,
        0, 1, 0, 10,
    };
    CharacterSequence turned_sequence;
    check(character_sequence_decode({turned.data(), turned.size()}, DescriptorResolver{}, &turned_sequence, &error) &&
          turned_sequence.steps.size() == 1, "turned clip script decodes");
    const auto& tc = *turned_sequence.steps[0].clip;
    check(tc.has_turned && tc.blend_ticks == 10 && tc.waits && !tc.keeps_previous &&
          !tc.speed.has_value() && tc.turned[0].group == 3 && tc.turned[0].index == 4 &&
          tc.turned[1].group == 5 && tc.turned[1].index == 6 && tc.mirror == CharacterSequenceMirror::Plain &&
          tc.start_frame == std::optional<f32>(0.0f), "turned clip descriptor and side places");

    // A jump back to a known start records repeats_from and stops expanding.
    std::vector<u8> repeat{
        0, 0, 0xff, 0xff, // first step ends at clip end, not last
        6, 0, 0, 6,       // jump from +2 to target 0
    };
    CharacterSequence repeated;
    check(character_sequence_decode({repeat.data(), repeat.size()}, DescriptorResolver{}, &repeated, &error) &&
          repeated.steps.size() == 1 && repeated.repeats_from == 0,
          "jump to a known start records repeats_from");

    // Truncated and unknown operations must refuse instead of publishing a
    // partial action as complete.
    CharacterSequence refused;
    std::vector<u8> truncated{1, 0, 1, 0, 0, 21, 0};
    check(!character_sequence_decode({truncated.data(), truncated.size()}, DescriptorResolver{}, &refused, &error),
          "truncated clip operation refuses");
    std::vector<u8> unknown{18, 0, 0, 0, 0, 1, 0, 10};
    check(!character_sequence_decode({unknown.data(), unknown.size()}, DescriptorResolver{}, &refused, &error),
          "unknown script operation refuses");
    auto rejects = [&](const std::vector<u8>& bytes) {
        refused = repeated;
        return !character_sequence_decode({bytes.data(), bytes.size()}, DescriptorResolver{}, &refused, &error) &&
               refused.steps.empty() && !refused.repeats_from && !error.empty();
    };
    check(rejects({6,0,0,2}) && rejects({6,0,0xff,0xfe,6,0,0,6}) &&
          rejects({6,0,0,0,0,1,0,0}) && rejects({6,0,0,6}), "self, cyclic, unaligned and out-of-block jumps refuse");
    check(rejects({1,0,0,0,0,1,0,0,6,0,0,6}) &&
          rejects({0,0,0,1,17,0,3,4,6,0,0,10}), "no jumping into operands or discarding pending calls");
    std::vector<u8> shared{0,1,0,5,6,0,0,6};
    check(character_sequence_decode({shared.data(), shared.size()},4,DescriptorResolver{},&refused,&error) &&
          refused.steps.size()==1 && refused.steps.front().repeats && !refused.repeats_from,
          "jump into an earlier shared step remains supported");
    std::vector<u8> restart{17,0,2,0, 0,2,0,12, 1,0,0,0,0,21,0,3, 6,0,0,14};
    check(character_sequence_decode({restart.data(),restart.size()},DescriptorResolver{},&refused,&error)&&
          refused.steps.size()==2&&refused.repeats_from==1&&refused.steps[0].calls.size()==1&&
          refused.steps[1].calls.empty()&&refused.steps[1].clip->start_frame==3&&
          refused.steps[1].lasts.value==12&&refused.steps[1].repeats,
          "restart reuses the frame wait without replaying the initial event");
    restart[15]=12;
    check(rejects(restart),"restart cannot begin on its own exit frame");
    for (u8 op : {4,5,14,15,16}) check(rejects({op,0,0,0,0,1,0,1}), "unimplemented operation refuses");
    check(rejects({0,7,0,1}) && rejects({0,9,255,255}) && rejects({1,0,0,5,1,0,0,0,0,1,0,1}),
          "ambiguous wait flags, negative ticks and unsupported blending refuse");
    std::vector<u8> many;
    for(unsigned i=0;i<kCharacterSequenceMaxOperations;++i)many.insert(many.end(),{17,0,1,0});
    many.insert(many.end(),{0,1,0,1});
    check(rejects(many),"operation budget applies within a single step");
    for(unsigned bad=0;bad<4;++bad){
        const auto invalid=[&](u8 family,u8 variant,CharacterSequenceClipDescriptor* d){
            if(!DescriptorResolver{}(family,variant,d))return false;
            if(variant==4){
                if(!bad)d->scale=NAN;
                if(bad==1)d->loop_frame=-1;
                if(bad==2)d->right_hand=255;
                if(bad==3)d->flags=8;
            }
            return true;
        };
        check(!character_sequence_decode({turned.data(),turned.size()},invalid,&refused,&error),
              "turned side descriptor operands validated");
    }

    // Portable sequence data is independent of the decoder: a custom action can
    // fill the same fields directly.
    CharacterSequence custom;
    CharacterSequenceStep custom_step;
    custom_step.clip = CharacterSequenceClip{};
    custom_step.clip->group = 1;
    custom_step.clip->index = 2;
    custom_step.lasts = {CharacterSequenceLengthKind::Ticks, 42.0f};
    custom.steps.push_back(custom_step);
    check(custom.steps.size() == 1 && custom.steps[0].lasts.value == 42.0f,
          "authored sequence steps use the same model");
    std::printf("character sequence decode: %u checks PASS\n", checks);
    return 0;
}
