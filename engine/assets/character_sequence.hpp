#pragma once
// Portable action-sequence model and decoder for the original script table.
//
// The same semantic steps can be authored directly (for custom Borgs/actions) or
// decoded from the disc's 4/8-byte script operations with a caller-supplied
// descriptor resolver. No guest address, retail Borg ID or original runtime is
// embedded here; the runtime owns any mechanics a step requests.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "engine/core/types.hpp"

namespace gf {

inline constexpr std::size_t kCharacterSequenceMaxSteps = 64;
// Independent of step count: a script can issue calls or jump without waiting.
inline constexpr std::size_t kCharacterSequenceMaxOperations = 1024;

enum class CharacterSequenceMirror : u8 { Kept = 0, Plain = 1, Mirrored = 2, Switched = 3 };

enum class CharacterSequenceFeetKind : u8 { Pose, Fixed, Share };
struct CharacterSequenceFeetHeight {
    CharacterSequenceFeetKind kind = CharacterSequenceFeetKind::Pose;
    f32 value = 0.0f;
};

enum class CharacterSequencePlantingKind : u8 { Release, Drop, Follow, Lift };
struct CharacterSequencePlantedFeet {
    f32 reach = 0.0f; // Fixed height reach above the pose, in source units.
    u8 free_mask = 0; // Bits 0/1 for each foot.
    u8 stiff_mask = 0;
};
struct CharacterSequencePlanting {
    CharacterSequencePlantingKind kind = CharacterSequencePlantingKind::Release;
    CharacterSequencePlantedFeet planted{};
};

struct CharacterSequenceHands {
    std::optional<u8> left, right;
};

struct CharacterSequenceCall {
    u8 number = 0, value = 0;
};

// A descriptor row from either the Borg's own or the shared descriptor table.
// The resolver chooses that table and computes the body-size scale.
struct CharacterSequenceClipDescriptor {
    bool declared = false;
    u8 group = 0, index = 0, flags = 0, size = 0;
    f32 loop_frame = 0.0f, scale = 1.0f;
    std::optional<u8> left_hand, right_hand;
    u8 planting_way = 0, planted_feet = 0;
    bool moves_unit = false;
};

using CharacterSequenceDescriptorResolver =
    std::function<bool(u8 family, u8 variant, CharacterSequenceClipDescriptor* out)>;

struct CharacterSequenceClip {
    bool is_common = false;
    u8 group = 0, index = 0;
    CharacterSequenceMirror mirror = CharacterSequenceMirror::Kept;
    bool has_turned = false;
    struct Place { u8 group = 0, index = 0; };
    std::array<Place, 2> turned{};
    std::optional<f32> start_frame, loop_frame;
    u16 blend_ticks = 0;
    bool waits = false, keeps_previous = false;
    std::optional<f32> speed;
    f32 scale = 1.0f;
    bool moves_unit = false;
    CharacterSequencePlanting planting{};
    bool holds_head = false;
    CharacterSequenceHands hands{};
};

enum class CharacterSequenceLengthKind : u8 {
    Clip,            // end of the clip, or its loop point
    Forever,         // only another action ends the step
    Frame,           // an absolute clip frame
    FramesBeforeEnd, // a number of frames before the clip end
    Share,           // a share of the clip, 0..1
    ClipTicks,       // ticks since the clip started
    Ticks,           // ticks since the step started, clip held
};
struct CharacterSequenceStepLength {
    CharacterSequenceLengthKind kind = CharacterSequenceLengthKind::Clip;
    f32 value = 0.0f;
};

struct CharacterSequenceStep {
    std::optional<CharacterSequenceClip> clip;
    CharacterSequenceMirror mirror = CharacterSequenceMirror::Kept;
    CharacterSequenceMirror side = CharacterSequenceMirror::Kept;
    std::optional<u16> swing;
    struct CameraCall { u8 group = 0; std::optional<u8> ticks; };
    std::optional<CameraCall> camera;
    std::optional<s8> mark, link;
    std::optional<u8> weapon, equipment;
    std::optional<s8> drive;
    std::optional<bool> aims, tilts, airborne, boosts;
    std::optional<CharacterSequenceFeetHeight> feet;
    std::optional<CharacterSequenceHands> hands;
    bool treads = false;
    std::vector<CharacterSequenceCall> calls;
    std::vector<u16> slashes;
    u8 started_jets = 0, stopped_jets = 0;
    u8 opened_cancels = 0, closed_cancels = 0;
    bool repeats = false, waits = false;
    CharacterSequenceStepLength lasts{};
};

struct CharacterSequence {
    std::vector<CharacterSequenceStep> steps;
    std::optional<std::size_t> repeats_from;
};

namespace character_sequence_detail {

inline s8 signed_byte(u8 value) { return std::bit_cast<s8>(value); }
inline s16 signed_word(const u8* p) { return std::bit_cast<s16>(load_be16(p)); }

inline CharacterSequenceMirror clip_mirror(u8 bits) {
    switch (bits & 3u) {
    case 0: return CharacterSequenceMirror::Kept;
    case 1: return CharacterSequenceMirror::Plain;
    case 2: return CharacterSequenceMirror::Mirrored;
    default: return CharacterSequenceMirror::Switched;
    }
}

inline std::optional<u8> hand(s8 value) {
    return value >= 0 ? std::optional<u8>(u8(value)) : std::nullopt;
}

inline CharacterSequenceFeetHeight feet_height(s8 number) {
    if (number == 0) return {CharacterSequenceFeetKind::Pose, 0.0f};
    if (number > 0) return {CharacterSequenceFeetKind::Fixed, f32(number - 1) * 5.0f};
    return {CharacterSequenceFeetKind::Share, -f32(number) * 0.05f};
}

inline CharacterSequencePlanting foot_planting(u8 way, u8 feet) {
    CharacterSequencePlanting result;
    const u8 kind = way & 0x0f;
    const auto planted = [&]() {
        CharacterSequencePlantedFeet p;
        p.reach = f32(feet & 0x0f) * 2.0f;
        p.free_mask = u8((feet >> 6) & 3u);
        p.stiff_mask = u8((feet >> 4) & 3u);
        return p;
    };
    switch (kind) {
    case 0: result.kind = CharacterSequencePlantingKind::Follow; result.planted = planted(); break;
    case 1: result.kind = CharacterSequencePlantingKind::Drop; break;
    case 2: result.kind = CharacterSequencePlantingKind::Lift; result.planted = planted(); break;
    default: result.kind = CharacterSequencePlantingKind::Release; break;
    }
    return result;
}

inline unsigned operation_size(u8 operation) {
    switch (operation) {
    case 1: case 2: case 3: case 13: return 8;
    case 0: case 6: case 7: case 8: case 9: case 10: case 11: case 12:
    case 15: case 16: case 17: return 4;
    default: return 0;
    }
}

inline bool descriptor_valid(const CharacterSequenceClipDescriptor& d) {
    return d.declared && !(d.flags & ~7u) &&
           std::isfinite(d.scale) && d.scale > 0 &&
           std::isfinite(d.loop_frame) && d.loop_frame >= 0 && d.loop_frame <= 255 &&
           std::trunc(d.loop_frame) == d.loop_frame &&
           (!d.left_hand || *d.left_hand < 128) && (!d.right_hand || *d.right_hand < 128);
}

inline bool decode_started_clip(ByteView data, std::size_t position, u8 operation,
                                const CharacterSequenceDescriptorResolver& resolver,
                                CharacterSequenceClip* out, std::string* error) {
    const auto fail = [&](const char* why) {
        if (error) *error = std::string("character sequence: ") + why;
        return false;
    };
    if (!out || !resolver || !data.contains(position, 8)) return fail("clip operation/tables outside script");
    const auto field = [&](std::size_t offset) -> u8 { return data.data[position + offset]; };
    const bool is_turned = operation == 13;
    if (!is_turned && field(3) > 4) return fail("unsupported clip mode");
    const u8 family = field(1);
    const u8 variant = is_turned ? field(3) : field(2);
    CharacterSequenceClipDescriptor descriptor;
    if (!resolver(family, variant, &descriptor) || !descriptor_valid(descriptor))
        return fail("clip descriptor not resolved");
    const auto side = [&](std::size_t field_index, CharacterSequenceClip::Place* place) {
        CharacterSequenceClipDescriptor desc;
        if (!resolver(family, field(field_index), &desc) || !descriptor_valid(desc)) return false;
        place->group = u8(desc.group & 0x7fu);
        place->index = desc.index;
        return true;
    };
    CharacterSequenceClip clip;
    clip.is_common = (descriptor.group & 0x80u) != 0;
    clip.group = u8(descriptor.group & 0x7fu);
    clip.index = descriptor.index;
    clip.mirror = clip_mirror(descriptor.flags);
    clip.loop_frame = (descriptor.flags & 0x04u) ? std::optional<f32>(descriptor.loop_frame) : std::nullopt;
    const s16 start = signed_word(data.data + position + 6);
    if (start >= 0) clip.start_frame = f32(start);
    u8 speed = 0, blend_ticks = 0;
    const u8 mode = field(3);
    if (is_turned) {
        if (!side(2, &clip.turned[0]) || !side(4, &clip.turned[1])) return fail("turned clip descriptor not resolved");
        clip.has_turned = true;
        blend_ticks = field(5);
    } else if (mode == 0) {
        speed = field(5);
    } else {
        speed = field(5);
        blend_ticks = field(4);
    }
    clip.blend_ticks = blend_ticks;
    clip.waits = blend_ticks > 0 && (is_turned || mode == 1 || mode == 3);
    clip.keeps_previous = blend_ticks > 0 && !is_turned && (mode == 3 || mode == 4);
    if (speed >= 1) clip.speed = f32(speed - 1) * 0.05f;
    clip.scale = descriptor.scale;
    clip.moves_unit = descriptor.moves_unit;
    clip.hands = {descriptor.left_hand, descriptor.right_hand};
    clip.planting = foot_planting(descriptor.planting_way, descriptor.planted_feet);
    clip.holds_head = (descriptor.planting_way & 0xf0u) == 0x10u;
    if (error) error->clear();
    *out = clip;
    return true;
}

inline CharacterSequenceStepLength step_length(ByteView data, std::size_t position) {
    const u8 flags = data.data[position + 1];
    const f32 value = f32(signed_word(data.data + position + 2));
    if (flags & 0x08u) return {CharacterSequenceLengthKind::Ticks, value};
    if ((flags & 0x02u) && value < 0.0f) return {CharacterSequenceLengthKind::FramesBeforeEnd, -value};
    if (flags & 0x02u) return {CharacterSequenceLengthKind::Frame, value};
    if (flags & 0x04u) return {CharacterSequenceLengthKind::Share, value / 100.0f};
    if (value >= 0.0f) return {CharacterSequenceLengthKind::ClipTicks, value};
    return {CharacterSequenceLengthKind::Clip, 0.0f};
}

} // namespace character_sequence_detail

// Decodes one sequence starting at `start` inside `data` (the whole script/data
// block so relative jumps may target earlier shared steps). `continuations`
// keeps a last step waiting for its program the given number of times.
inline bool character_sequence_decode(ByteView data, std::size_t start,
                                      const CharacterSequenceDescriptorResolver& resolver,
                                      CharacterSequence* out, std::string* error,
                                      u32 continuations = 0, std::optional<s8> left_loop = std::nullopt) {
    using namespace character_sequence_detail;
    if (out) *out = {};
    const auto fail = [&](const char* why) {
        if (error) *error = std::string("character sequence: ") + why;
        return false;
    };
    if (!out || !resolver) return fail("destination/resolver required");
    if (!data.contains(start, 4)) return fail("start outside script block");
    CharacterSequence sequence;
    CharacterSequenceStep step;
    std::vector<std::size_t> starts{start};
    std::size_t position = start;
    bool is_looping = false;
    std::optional<std::size_t> last_wait;
    std::set<std::size_t> consumed;
    unsigned operations = 0;
    bool pending = false;
    while (sequence.steps.size() < kCharacterSequenceMaxSteps) {
        if (++operations > kCharacterSequenceMaxOperations) return fail("operation budget exceeded");
        if (!data.contains(position, 4)) return fail("truncated script operation");
        const auto field = [&](std::size_t offset) -> u8 { return data.data[position + offset]; };
        const auto signed_field = [&](std::size_t offset) -> s8 { return signed_byte(field(offset)); };
        const u8 operation = field(0);
        const unsigned size = operation_size(operation);
        if (!size) return fail("unsupported script operation");
        if (!data.contains(position, size)) return fail("truncated script operation");
        for (unsigned i = 0; i < size; i += 4)
            if (!consumed.insert(position + i).second) return fail("cyclic or overlapping operation");
        if (operation != 6) pending = operation != 0;
        switch (operation) {
        case 0: {
            const unsigned mode = field(1) & ~1u;
            if (mode != 0 && mode != 2 && mode != 4 && mode != 8) return fail("unsupported wait flags");
            step.lasts = step_length(data, position);
            if (step.lasts.value < 0) return fail("negative wait");
            if (step.clip) is_looping = step.clip->loop_frame.has_value();
            const bool is_last = (field(1) & 0x01u) != 0;
            const bool is_endless = is_looping && !is_last && step.lasts.kind == CharacterSequenceLengthKind::Clip;
            if (is_endless) step.lasts = {CharacterSequenceLengthKind::Forever, 0.0f};
            step.waits = is_last && continuations > 0;
            const bool is_left_loop = is_endless && left_loop && step.drive &&
                *step.drive == *left_loop;
            const bool is_over = (is_endless && !is_left_loop) || (is_last && !step.waits);
            sequence.steps.push_back(std::move(step));
            step = {};
            if (is_over) {
                if (error) error->clear();
                *out = std::move(sequence);
                return true;
            }
            if (is_last && continuations) --continuations;
            last_wait = position;
            starts.push_back(position + 4);
            break;
        }
        case 1:
        case 13: {
            CharacterSequenceClip clip;
            if (!decode_started_clip(data, position, operation, resolver, &clip, error)) return false;
            if (clip.mirror != CharacterSequenceMirror::Kept) step.mirror = CharacterSequenceMirror::Kept;
            step.clip = std::move(clip);
            step.feet.reset();
            break;
        }
        case 2: {
            if (signed_field(1) == -2) step.side = CharacterSequenceMirror::Switched;
            step.mark = signed_field(2);
            step.link = signed_field(3);
            step.weapon = field(4);
            step.equipment = field(5);
            break;
        }
        case 3: {
            step.drive = signed_field(1);
            const u8 aim = field(2);
            step.aims = aim != 0;
            step.tilts = (aim & 2u) != 0;
            const u16 state = data.be16(position + 6);
            if (state != 0xffffu) {
                step.airborne = (state & 0x40u) != 0;
                step.boosts = (state & 0x80u) != 0;
            }
            break;
        }
        case 6: {
            const int distance = signed_word(data.data + position + 2);
            const std::size_t from = position + 2;
            if ((distance >= 0 && std::size_t(distance) > from) ||
                (distance < 0 && std::size_t(-distance) > data.size - from))
                return fail("jump target outside script block");
            const auto target = distance < 0 ? from + std::size_t(-distance) : from - std::size_t(distance);
            if (!data.contains(target, 4) || target % 4 != start % 4) return fail("invalid jump target");
            // A clip restart can jump directly to the preceding frame wait.
            // Only the restart repeats, not the calls before that wait.
            if (last_wait == target && target < position && position-target == 12 &&
                data.data[target+1] == 2 && data.data[target+4] == 1 &&
                step.clip && step.clip->start_frame && step.clip->speed.value_or(1.f)>0) {
                step.lasts = step_length(data,target);
                if (step.lasts.kind != CharacterSequenceLengthKind::Frame ||
                    *step.clip->start_frame >= step.lasts.value) return fail("non-advancing clip restart");
                step.repeats = true;
                sequence.repeats_from = sequence.steps.size();
                sequence.steps.push_back(std::move(step));
                if (error) error->clear();
                *out = std::move(sequence);
                return true;
            }
            if (auto known = std::find(starts.begin(), starts.end(), target);
                known != starts.end()) {
                if (known == starts.end()-1 || pending)
                    return fail("jump repeats an incomplete step");
                sequence.repeats_from = std::size_t(known - starts.begin());
                if (error) error->clear();
                *out = std::move(sequence);
                return true;
            }
            step.repeats = true;
            position = target;
            starts.back() = position;
            continue;
        }
        case 7: {
            step.hands = CharacterSequenceHands{signed_field(2) >= 0 ? std::optional<u8>(field(2)) : std::nullopt,
                                                 signed_field(3) >= 0 ? std::optional<u8>(field(3)) : std::nullopt};
            break;
        }
        case 8:
            step.feet = feet_height(signed_field(3));
            break;
        case 9:
            step.slashes.push_back(data.be16(position + 2));
            break;
        case 10: {
            if (signed_field(1) > 0) step.swing = u16(field(1));
            if (signed_field(2) > 0) {
                CharacterSequenceStep::CameraCall call;
                call.group = field(2);
                if (field(3) != 0xffu) call.ticks = field(3);
                step.camera = call;
            }
            break;
        }
        case 11: {
            const u8 jets = field(2);
            if (field(1) != 0) {
                step.started_jets |= jets;
                step.stopped_jets &= u8(~jets);
            } else {
                step.stopped_jets |= jets;
                step.started_jets &= u8(~jets);
            }
            break;
        }
        case 12: {
            const u8 cancels = field(2);
            if (field(1) != 0) {
                step.opened_cancels |= cancels;
                step.closed_cancels &= u8(~cancels);
            } else {
                step.closed_cancels |= cancels;
                step.opened_cancels &= u8(~cancels);
            }
            break;
        }
        case 15:
            if (field(1) != 1 || field(2) != 0) return fail("unsupported leg operation");
            step.treads = true;
            break;
        case 16:
            if (field(2) != 2 || field(3) > 3) return fail("unsupported body operation");
            step.mirror = clip_mirror(field(3));
            break;
        case 17:
            step.calls.push_back({field(2), field(3)});
            break;
        default:
            return fail("unknown script operation");
        }
        position += size;
    }
    return fail("sequence exceeded step budget without an end");
}

inline bool character_sequence_decode(ByteView script,
                                      const CharacterSequenceDescriptorResolver& resolver,
                                      CharacterSequence* out, std::string* error,
                                      u32 continuations = 0, std::optional<s8> left_loop = std::nullopt) {
    return character_sequence_decode(script, 0, resolver, out, error, continuations, left_loop);
}

} // namespace gf
