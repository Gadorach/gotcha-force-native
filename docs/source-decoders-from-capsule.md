# Source decoders aligned with Capsule (reference only)

Reference examined: `https://github.com/UmihaDA/Capsule`, MIT, commit
`bd0c600`. Its content targets the Japanese/European discs (`GG4J08`/`GG4P08`)
and bundles no retail assets, so it is used as a structural and semantic map,
not as runnable evidence for our USA `GG4E08` inputs. Every constant used by our
native paths is still verified against the local GG4E08 DOL or extracted member.
The portable engine formats below are independent of retail IDs: authored Borgs
and actions can fill the same structures directly.

## Source trail records and ribbon geometry

- `engine/assets/source_trail.hpp` decodes the 0x2c-byte weapon-trail record:
  two endpoints, joint, RGBA bytes, opacity, lifetime in ticks, picture key,
  lies-across/follows-unit flags, and blend mode (`1` alpha, `2` additive,
  `4` subtract). It also decodes the 33-row picture-place table in source pixel
  coordinates. Unknown blend codes, non-finite geometry and out-of-range opacity
  refuse.
- `engine/animation/trail_ribbon.hpp` implements the recovered carrier and
  history semantics: a trail keeps `lifetime + 2` places, the oldest place
  stands for earlier history, `between(share)` interpolates the last tick,
  `follows_base` stores the weapon-relative motion against the unit base,
  `lies_across` turns the ends across the movement direction, and ribbon rows
  come from a natural cubic sampled with at most 32 parts. These helpers are
  portable and shared with custom trails.
- `BorgBattleSlashArc` now retains source opacity, picture key, blend mode,
  follows-unit and lies-across. The original 14-column `slash-arc=` row remains
  accepted for older authored profiles; an extended 19-column row carries the
  source fields:

  `slash-arc=move|first|last|joint|start xyz|end xyz|r|g|b|length|opacity|picture|blend|follows|across`

  `blend` is `alpha`, `additive` or `subtract`; `follows` and `across` are 0/1.
  The legacy `segments` field is the source lifetime in ticks, not a sample
  count, and is kept under its historical name for compatibility.
- `NativeBattleMvpView` uses the source lifetime, opacity, blend and
  follows/ across flags, and builds the strip from natural-cubic rows instead of
  the earlier Catmull-Rom proxy. Alpha/additive/reverse-subtract render states
  are explicit (`RenderState::blend_subtract` and the GL blend equation).
- `tools/analyze/retail_trails.py` verifies the supplied common effect atlas
  and the first two picture pointers at `802CA018`. Sonic's package carries
  the image and the selected 33-row tables. `TrailAtlas` decodes the TPL,
  reverses the stored endpoint order through `source_trail_picture_decode`
  and normalizes the pixel coordinates. The battle view advances `TrailPlaces`
  once per tick, samples `between(1)` and clips the triangles through the
  shared projector. Profiles without `trail-atlas` still draw plain ribbons.
  Exact GX sampling and material parity have not been verified.

## Character collision records

`engine/assets/character_collision_bank.hpp` now decodes every captured shape
beside the legacy raw 80-byte record:

- sphere, box, capsule, quad, cylinder and flat capsule with the source field
  offsets used by the original handlers;
- free-joint bit versus joint index;
- strike/struck/push/kept-out/stand/carry/guard/strike-units/followed/target/
  marked predicates;
- `side`/`end` span semantics, including `-1` stay-until-swing-stops and below
  `-1` leave-with-sequence.

The existing retail consumers keep their verified scalar view; the semantic
fields are available to new shared collision/action code and authored content.

## Battle camera shots

`tools/analyze/retail_camera_shots.py` uses Capsule's `shot_table.rs`
layout with the US tables at `802DD8E0` and `802DDE90`. It reads one
fixed group at a time and preserves all four choices, including repeats.
It admits only the distance-gated two-body records with no turn or drift
used by Sonic Samurai's hit request. The GG4E08 selector, framing,
visibility, timing and lens are checked independently. The extraction
receipt records whether the portable `rush-hit-camera` was bound.
`BattleDuelCamera` supplies a temporary view to the shared renderer and
leaves the ordinary camera in control of movement.

## Animation AObj loop flag

`engine/assets/hsd_anim.hpp` now accepts the known authored AObj loop bit
(`0x20000000`) and records each joint/material descriptor's flags and end frame.
Evaluation wraps that AObj's clock at its authored period instead of rejecting
the clip as an unknown flag. Other unknown flags still refuse. Character motion
loading continues to distinguish inspection-only sampling from strict gameplay
lifecycle use as before.

## Action script sequence model

`engine/assets/character_sequence.hpp` pulls Capsule's script-table semantics
into a portable sequence model and decoder:

- 4/8-byte operations for clip start/turned clip, joint group marks/links/
  weapon/equipment, drive/aim/tilt/airborne/boost state, feet/hands, slashes,
  swing/camera calls, jets, cancels, heavy steps, body-side changes, program
  calls and jumps;
- caller-supplied descriptor resolution for own/shared descriptor tables and
  body-size scales;
- clip mirror, start/loop frames, blend/wait/keep-previous modes, speed, scale,
  unit motion, planting/free/stiff feet and held-head flags;
- step lengths (clip, forever, frame, frames-before-end, share, clip ticks,
  ticks), waits from continuations and repeats from completed steps. Independent
  limits of 64 steps and 1024 operations apply. Unsupported operations,
  invalid clip operands, overlapping instructions and jumps that loop without
  completing a step refuse the sequence.
- A clip restart followed by a branch back to its preceding frame wait is
  represented by a distinct repeating step. This preserves the single
  initial event in Sonic Samurai's `3:6` program. The restart frame must
  precede the wait threshold.

The decoder is library support for original action scripts and a shared target
for authored actions; no custom/retail gameplay branch or retail address is
embedded in the model.

## Verification

Targeted units added/updated:

- `tests/unit/source_trail.cpp`
- `tests/unit/character_sequence.cpp`
- `tests/unit/borg_swing.cpp`
- `tests/unit/character_collision_bank.cpp`
- `tests/unit/hsd_anim.cpp`
- `tests/unit/sonic_samurai_moves.cpp` / `normal_samurai_moves.cpp`
- Python roster source-row checks for Sonic Samurai and Normal Samurai.
