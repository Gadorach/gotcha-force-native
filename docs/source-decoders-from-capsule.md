# Capsule ports and source decoders

Source: [Capsule](https://github.com/UmihaDA/Capsule/tree/bd0c600f3443c8b5bd2b067a1534eb23554d6cb1),
© 2026 Umihara Data Architects, [MIT](../third_party/capsule/LICENSE).
Its content targets Japanese/European discs (`GG4J08`/`GG4P08`).
The US converter checks the local `GG4E08` DOL and member before publishing
the corresponding gameplay rows. [File origins](../third_party/capsule/README.md)
identify the copied definition and the adapted code.
The portable engine formats below are independent of retail IDs: authored Borgs
and actions can fill the same structures directly.

## Posed solid bodies

`retail_swing.push_rows` reads the body list in descriptor order and
lowers the `PUSHES_UNITS` parts from Capsule's collider importer. Sonic's
US converter checks the registration, dispatch, projection, weight split
and target-bit writers. `BorgPushPass` adapts `Crowd::separate` to the
existing native pose, directed-segment and displacement routines. It
uses the US strict radius tests and preserves the argument reversal for
capsule against sphere. `BattleMvpActor` carries the preceding target
contact into movement. `tests/unit/borg_push_body.cpp` covers the pair
types, thresholds, pose ownership and mixed-package behavior.

## Static walls, ceilings and floor correction

`retail_swing.stage_body_rows` uses the same ordered body list for
Capsule's foot and wall roles. It admits one axial foot and permanent
spheres. `BorgStageSpheres` samples the physical feet and posed joints,
filters against the sole and applies `StageKeeper`'s single-body order.
`stage_body_contact.hpp` adapts `PushedSphere` and `StageContact` to the
shared STIH grids. GG4E08 supplies the half-cell selection, projection
order, strict horizontal bounds and segment query. Each correction uses
the same owner write as body separation. The native world passes the
result to `stage_ground_post_solid_floor` with current and prior heights
and foot offsets. The converter checks the US dispatch, query-height
source and floor-lift predicate.

`tests/unit/stage_body_contact.cpp` runs synthetic cases and, when
available, the three hash-checked st42 grids. `borg_push_body.cpp`
exercises step travel, a rush crossing, floor lift and hold expiry in
the world. Moving supports, stacks, squeezing, large spheres and exact
paired-single arithmetic remain outside the port.

## Samurai shots

Capsule's `Draft` uses the homing period for both the first turn and
subsequent turns. `BattleUnit::aimable` publishes the radius of the
targeted part. `Projectile::follow` checks surface clearance every
visit. The Sonic binding now supplies the preferred sphere's radius
through `retail_target_hud.preferred_anchor`. GG4E08 adds a directional
notification after a turn: `character_carrier_warning.hpp` handles
the ordinary mode-1 branch. The shared carrier gate already reports
when that callback is due. Its result never changes steering.

`tools/analyze/capsule_strikes.py` checks the digest of the
[shared Samurai shot plan](../third_party/capsule/samurai_shot.toml) and
resolves `shot`, `shot_moving`, `shot_in_step` and `shot_in_air`. The
`planned_shot` action inherits `planned_strike`'s speed, acceleration
and heading rules. The converter checks the stage sequence, fire signal
and fall entry, then emits `shot-aim`, `shot-phases` and `shot-travel`.
The US clip ends, turn step, gravity, fall limit and query height are
inputs to this conversion. Only packages with the qualified ground art
receive `shot-trail`.

For Sonic, `retail_sonic_moves.py` checks all six rows and four sectors
of the GG4E08 selector, the action dispatch, movement handlers and dust
calls. `BorgShotMotion` preserves the selected direction across aim
updates. The native world supplies the incoming movement state, stage
and contact providers. See [the US timing notes](borg-0703-sonic-samurai.md#ranged-b)
for the verified branch order and the remaining movement stand-ins.

Capsule's `blade_wave` layout supplies the two record strides and field
meanings. `pl0703.toml` selects volley `[2]`. `ProjectileState` in
`projectile_state/flight.rs` separates owner loss, wall, limits and time.
The US handler checks bounds and time on the incoming root, before
the next flight step. The converter verifies the dispatch, stage margins,
visibility and release callbacks before enabling `socket-retirement`.

## Samurai strike plans, landing and stepping

`tools/analyze/capsule_strikes.py` reads the [shared plan](../third_party/capsule/samurai_strikes.toml)
and [Sonic's plan](../third_party/capsule/pl0703.toml) with Python 3.11's
`tomllib`. It bounds each read and checks the reviewed file digest before
interpreting any fields. The importer resolves `like`
references for the grounded chain, binds `strike_speed` from the importing
Borg, and lowers the grounded, air, landing and step stages into portable move properties.
The signed drive conversion comes from Capsule's `clip_writer.rs` and
the frame-wait order from `sequence_state.rs`. No Rhai interpreter or
external checkout is needed to load or play the generated package.

`SamuraiStrikes.special_drive` resolves Sonic's `special_in_air` alias,
the free `placed_swing` volley, the aim blend, thrust, miss and hit
braking, and the recovery clock. The US signal and mark waits select
the contact and travel visits. The importer cross-checks Capsule's
combined lift against the separate US hit and brake updates. The X
matrix check follows the cleared carrier, transform callback, group
tag and shape binding through to the sphere centre. Both X routes
use the existing unit-scale `placed-sphere` sampler.

`rush-aim` with `momentum` adapts `BattleUnit`'s full-body cast and
`BodyMotion::follow_speeds`. Sonic's three windup stages share the
same glide factor. The US importer checks the history copy and the
subtract, scale, add and floor calls on entry. The runtime keeps this
vector separate from the pitched thrust and uses the same native
support adapter as the shot. The three-field `rush-aim` retains its
existing entry behavior for authored packages.

`BorgLand` ports the non-sliding path of `land.toml`, including the
airborne stance during the initial transition check. `BorgPlannedStrikeState`
shares the unblended opening and driven stages of `near` and `near_landing`.
The `near` continuation consumes a buffered press when a negative link
opens. The linked clip keeps the retained target and starts at rest for
one visit (`stays = true`). The US `80148F4C` handler returns before turning
or moving on that visit. The final clip renews its positive drive and later
disables aiming. `near_landing` uses a negative drive to start braking.
Both use Capsule's blind distance share and near damping. Native
heading, body contact, floor, effects and presentation stay with their
existing owners. GG4E08 sets the braking change **before** this tick's
damping at `801490BC`; Capsule assigns acceleration after updating speed.
The US handler also tests the planar distance before requesting dash dust.

`air_steps` adapts Capsule's `ScriptTable::step_length`, `ClipWriter::step`
and `SequenceState::follow` for `near_in_air`. It accepts two held clips,
strictly increasing positive frame waits, a clip-end transition and a
terminal elapsed wait matching the recovery blend. `planned_strike.toml`
holds the opening after blending, then holds the marked approach while
flight continues. The compiler checks both pace rules and the immediate
positive and negative drive transitions. It derives trail intervals from
the callbacks and offsets the verified contact windows by the opening
blend. Unsupported waits and contacts on the held approach pose refuse
conversion. The emitted `air-strike` format is unchanged.

`BorgStickPush` and `BorgStepState` adapt the stick thresholds, view-relative
heading, direction hold and circling logic. `dash`, `dash_hold`, `dash_end`
and `dash_rest` use the existing timed dash and sampled root tracks.
`BorgStepStrikeState` ports the five `near_in_step` stages. It tracks
elapsed movement separately from the held and restarted clip. The US
handlers at `801647A0..80164B0C` determine the order within each visit.
`80164878` skips turning on aim timeout. `80164968` tests the horizontal
gap after travel. `80164A14` advances the sequence, consumes nonzero
drive, damps, debits the spin timer and moves before checking the repeat.
Capsule's `memory.is_waiting` would defer the speed share by one visit.
Conversion pins the complete US handler group as well as its operands.

The port covers these stages and the ordinary landing transition. It does
not import the full scripting language, all possible stage fields, or
Capsule's complete locomotion and collision systems. Authored `strike-slide`
and the airborne attack retain their own clocks.

## Placed airborne effect

`tools/analyze/capsule_effects.py` adapts the placed record and curve
reader in Capsule's `effect_reader.rs`. `content/import.toml` selects
`unit_effects` row zero for `boost_ring`. The US handler supplies the
table address, placement and lifetime. Only the reviewed heading and
joint-up recipe, static art, random roll and uniform scale are accepted.
The portable keys combine size and opacity times, preserving the exact
stored values at the original knots. The engine samples the existing
visual layer and draws it in the shared model pass.

`boost_start.toml` spends a push and turns towards its saved heading.
`boost.toml` starts the placed ring and steers from the held stick.
Sonic's timed dash conversion uses the shared `StickPush` adapter and
the eight directions selected by GG4E08 `80066AC0` mode 2. The
`battle.toml` transition `near_in_air` includes the boosting stance.
Sonic has no separate `near_in_boost` plan. The US action selectors,
lower programs and reach tables qualify this alias for Sonic only.
The dash and strike request the same artwork through separate pose
checks. The host's `--exercise-boost-strike` adapts the input sequence
in `crates/capsule_simulation/tests/real_disc/attack_start.rs`.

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

`engine/gameplay/borg_swing_timing.hpp` ports Capsule's `SwingClock`,
`SwingTimes` and `StrikeWaits` to the bounded swing bank. The original
clock tests are adapted in `tests/unit/borg_swing_timing.cpp`. Frame ends
are inclusive. A tick-based end is a duration. A hit that has ended stays
over on a clip rewind. Ordered repeat waits run once per battle visit
before contact search. Renewing clears hit and guard coverage while
preserving the swing and the previous pose. The native contact pass still
selects at most one recipient per group per tick. Sonic's sequence-relative
step group uses the same window on every pass through the loop. Advancing
to the exit segment retires the object.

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
