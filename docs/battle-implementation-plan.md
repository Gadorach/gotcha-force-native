# Native battle implementation plan

**Target:** GG4E08 USA rev 0, offline native battle, separately supplied
content. **Priority:** reproduce the original presentation throughout a
playable match. This is the battle work order for the
[recovery and delivery plan](recovery-plan.md). The
[recovery handoff](battle-recovery-handoff.md) records all 33 credited
functions and the next native integration tests.

## First playable milestone

Run one continuous encounter from the opening camera through movement,
attack, damage, KO and the next ready fighter or result. Start with
**Sasuke and a stationary test opponent on Workshop** to isolate pose and
camera changes. Then use the retained **ST42 Sasuke/Wing Soldier and
Sasuke/Quick Valkyrie** rosters for moving comparisons. Keep the **Tau →
Time Bomber** replacement and **Normal Ninja → Sasuke** bomb scenarios as
separate controls. Only call a complete encounter matched once its own
uninterrupted reference exists.

**Native control:** the [Workshop test](../tests/host/retail_battle_motion_smoke.py)
also runs four converted fighters from spawn to the result. Sasuke and
Sapphire Knight face Normal Ninja and Remote Bomber. A scripted P1 and
three CPUs produce 61 hits, KOs at ticks 615 and 1027, and a team 1
win with 150 and 100 HP remaining. The previous throw profiles produced
72 hits and KOs at 703 and 1511 on the same executable. With the new
cue, retained hand and 40-unit speed, the first CPU star launches on
tick 10 and hits on 23 (previously 7 and 25). The headless and OpenGL command,
action, KO and final-state traces agree. This fixture uses the basic shot
and melee profiles, an authored stage and native combat rules.

## Battle timing

The native target is **60 simulation visits per second** during ordinary
active play. The following evidence is from the GG4E08 USA rev 0 DOL.

- Versus setup reads the signed table at `80434788` (−1, 300, 600,
  900). `80173EE0` multiplies the timed selection by 60 and stores it
  in both `+0x4C` and `+0x48` of the state pointed to by `80433934`.
  Story uses `limit × 60 + 59` at `80186E20`–`80186E30`.
- During the active scene, `800288FC` calls `80029164` when the
  `80052DA8` gate is clear. The coordinator runs its scene handler,
  calls `80029B58` at `800291BC`, then `80029434` at `800291C0`.
  `80029B58` decrements `+0x4C` by **one** and clamps at zero when
  `+0x45 == 4` and `+0x50`, `+0xD9` and `+0xEB` are clear.
  `80029434` reaches the actor loop `80053A2C` on the ordinary path.
  Each ordered actor goes through `80054070`. [Scene suppression and
  per-actor masks](battle-startup-recovery.md#actor-gate-and-pad-handoff)
  can inhibit dispatch. No general every-other-visit gate was found.
- The repeating part of `800527D8` starts at `800527EC`, after the
  initialization waits. Its frame end `8002A4D4` publishes the buffer
  and calls `802110D0` once at `8002A4F8` to wait for a retrace counter
  change. `80254A48` initially branches over its wait at `80254A84`;
  it retries there only when no drawing or available buffer was found.
  `80254E28` sets the NTSC retrace count to 60. The callbacks at
  `80254320` and `80254590` track and rotate buffers. This evidence
  supports the nominal clock; actual frame delivery under load, regional
  variants and individual time modifiers still need live measurements.

The [clock](../engine/gameplay/battle_clock.hpp) accumulates elapsed
nanoseconds times the rate and carries the remainder. Each elapsed second
provides 60 visits, including the final interval in a timed run. The native
host allows up to eight visits per batch and drops excess whole visits after
a stall. Live pause, restart and selection clear fractional time. The
[script driver](../platform/pc/battle_playback.hpp) consumes each input
sample once, including samples that restart or resume the world. Extra
presentations reuse the published pose. Late presentations can skip
intermediate draws while movement, AI, camera, audio and view-local fades
continue to advance in simulation order. Captures retain their script indices.
At 48 kHz a movement audio block contains 800 sample frames per visit.

Run the [clock unit test](../tests/unit/battle_clock.cpp) and the
[OpenGL playback comparison](../tests/host/battle_playback_smoke.py):

```sh
python3 -B tools/build_native.py --tests battle_clock,stage_viewport_render --jobs 2
PYTHONPATH=. python3 -B tests/host/battle_playback_smoke.py build/direct/gf_native
```

The latter generates a four-fighter Workshop fixture, or takes `--workshop DIR`
with `solo.roster` and `split.roster`. It compares live and scripted tick
counts over two seconds, then checks the scripted CPU, battle events and
final actor states against headless and explicit benchmark runs. It also
compares the OpenGL images at scripted sample 115.

### Real-time playback measurements

With the four converted Workshop fighters at 960×672 on the WSL desktop
host, five seconds of active play gave these results with audio off:

| View | Live presents | Scripted presents | Ticks in each run | Dropped ticks |
|---|---:|---:|---:|---:|
| Single | 1,068 | 1,063 | 300 | 0 |
| Split | 508 | 498 | 300 | 0 |

The scripted traces matched headless and benchmark playback in all 1,089
single-view and 710 split-view gameplay rows. Sample 115 matched the
benchmark image byte for byte in each view. At 3200×2240, a separate
120-sample split replay presented only 84 frames and dropped no ticks.
All 300 gameplay rows and the sample 115 capture still matched. These
comparisons check native playback at different render rates; they do
not measure original hardware performance.

### Four-fighter throughput

On the WSL desktop host at 960×672, 180 unpaced Workshop frames including
startup and with audio off gave the following rates. The single view uses one local player and
three CPUs; split uses two local players and two CPUs.

| Build | Single view (FPS) | Split (FPS) |
|---|---:|---:|
| Previous unoptimized desktop | 32.6 | 20.4 |
| Optimized compiler settings only | 109.8 | 72.1 |
| Optimized renderer and current walk packages | 131.0 | 84.8 |

The renderer reuses projections within each mesh and view and computes
normal cofactors once per referenced skin palette entry. Using identical
pre-input-change packages, the two optimized executables produced equal
traces and identical RGB captures at frames 0, 115 and 159 across four
Ninja and brake presets. The old scripted benchmark advanced once per
draw, so at 131 FPS it played about 2.18 times as fast as intended.
Reproduce that measurement only with `--demo-package-battle
--continuous-battle-demo --benchmark-battle --frames 180 --no-audio`.
Normal playback and `--seconds` runs use elapsed time.

## Integration checks

**First ranged moveset integration:** the [grounded rifle test](live-b-p076-checkpoint.md#native-grounded-rifle-test)
covers the four normal p076 fighters. It checks range exclusion, the
upper cue, stock, ordered allocation, a fresh repeat and the active
projectile speed clock. Next compare these against a scheduled repeat
with movement, target changes and cancellation. The [current recovery
priorities](borg-moveset-recovery-handoff.md#current-priorities) separate
uncredited functions from missing live comparisons.

The first visible deliverable is a side-by-side sequence: opening hold,
neutral stance, turn, jump, dash, attack and recovery. Check silhouette,
feet, body and weapon orientation, light response, screen position and
the exact visit each change occurs. A matched still can hide an early
landing, a one-frame muzzle lag or a camera that follows the wrong target.

### What can start now

| Starting point | Next change |
|---|---|
| The [normal roster](borg-recovery-coverage.md) has 206 authored-playable packages, 158 selected profiles and zero whole-Borg retail approvals. | Keep the entire roster runnable. Apply each verified shared capability across every supported binding and publish the exceptions. |
| Shared SDL/OpenGL rendering, package rigs, skinning, part mounts, split views and initial stage lighting run on Linux. | Replace camera proxies, qualify moving parts and lighting against textured actors, then compare complete frames. Windows execution remains unverified. |
| Sasuke now plays through ground jump, dash, recovery, momentum fall and landing. The roster CPU can use the recovered scan and selected pursuit calculations. | Compare a scheduled encounter with original input, target, action and camera histories. Check moving support, controller timing and lane blending. |
| Workshop provides reproducible native controls. Pinned retail stage data still requires the exact qualified path. | Add explicit portable stage support for the tested ST42 data and capabilities. Keep current refusals until the corresponding tests pass. |

## Delivery order

Land small changes in the existing systems. Begin **1–3** with deterministic
inputs while the recovery work proceeds. **4–6** share those poses and
events; start AI trace comparison as soon as the input boundary exists.
**7–9** finish the match and widen coverage. Every milestone needs a
playable capture and a repeatable test, including a control where the
feature should stay inactive.

### 1. Establish the simulation and capture contract

- Extend [NativeBattleMvp](../engine/gameplay/native_battle_mvp.hpp)
  and its [view](../engine/gameplay/native_battle_mvp_view.hpp). Use the
  existing fixed simulation step. Record original scheduler visit, actor
  update, animation sample, camera publication, displayed frame and audio
  event separately. Measure how they relate in each reference.
- Give every trace a content revision, stage, spawn, mode, player ports,
  input stream, RNG seed and draw order, round, seat and generation.
  Preserve previous/current pose and view when the original reads history.
  Capture each actor's selected record, clip lanes, root, key joints,
  active parts, sockets, shapes, stock, HP, target and emitted events.
- Establish call order from the roster (`1417`), actor (`1070`, `1354`),
  world and collision (`569`) traces. In retained steering runs the roster
  precedes the actor sampler. Keep pending target requests across that
  boundary. Record the actual producer of each field; avoid globally
  sorting all actors into an assumed input→motion→collision sequence.
- Render a completed state without advancing the simulation once per
  viewport. Retain diagnostics privately. Publish asset-free summaries
  of first differences and test scope.

**Pass:** identical inputs give identical gameplay events headless,
single-view and split-view with the same control basis. Rendering twice,
pausing or skipping a render cannot spend stock, advance a clip, reroll AI
or duplicate sound. Restart clears stale generation and camera history.

### 2. Reproduce the moving Borg

Use the [package loader and pose publisher](../engine/gameplay/native_battle_mvp_borg.hpp),
[shared model scene](../engine/gameplay/character_model_scene.hpp) and
[roster extractor](../tools/extract/retail_borg_roster.py).

1. Resolve exact normal/variant/form, model roots, rig, logical-joint map,
   local/common banks, part records, palette and scale at admission.
   Preserve absent banks, aliases, hidden records and nonzero body
   selections. Reject an unsupported selection before activating its seat.
2. Implement the proved program subset (`924`, `926`, `927`, `891`,
   `915`, `917`, `919`, `942`, `944`, `946`). Preserve all four program
   states, selected masks, primary/secondary motion ownership, waits,
   signed starts, clip-end carry, rates, loops, blends, interruption,
   pause and writeback order. Apply opcode `08` (`934`) at its selected
   command before the qualified floor test. Compare corrected actor Y,
   carried collision reference and launch origin across a clip restart.
   Avoid adding the height adjustment to local joints a second time.
   Bind events to their actual program visit, including skipped and
   repeated samples.
3. Carry transforms through parent, instance, envelope, shaped vertex,
   normal and attachment paths. Compare local and world matrices,
   visibility, floor offset, weapon socket and hit origin. Use the sampled
   pose the original consumer reads, including a prior pose if required.
   Avoid applying root motion twice.
4. Publish body and dependents (`1071`, `994`, `997–1001`, `189`) with
   independent lifetime and material clocks. Cover swap, detach, reattach,
   hidden parent, failed child allocation, bank change, KO and slot reuse.
   Keep an effect with its own owner distinct from a body mesh.

**Pass:** match the first changed joint and its descendants across
G-Red/Sasuke; `0202`/`020B` assembled bodies; `0208` Knight and `0503`
Dragon parts; [Shuriken Ninja's Cutter](borg-attack-visual-recovery.md)
through hand swap and return. Compare both views on the same visit.
The existing 16 and 7 part draws for `0208` and `0503` are smoke checks;
each part still needs the correct transform, visibility and material.

### 3. Match camera, lighting and final composition

**Camera.** Split battle now follows each local player's selected rival.
The lock-on test cycles P1 while P2 stays fixed and checks that neither
camera changes P1's body heading. Each published view belongs to its
round, actor generation and simulation tick.
Extend [follow](../engine/gameplay/battle_camera_follow.hpp)
and [projection](../engine/gameplay/battle_split_projection.hpp). Replace
the live target-height fraction, radius-derived width and zero offset
with verified sockets, dimensions, stance and camera operands. Compare
previous projection, pivot, height/radius correction, eye, interest,
roll, clip planes, viewport and scissor. Cover modes 0–4, lock, lost
target, occlusion, tall/Fly actors, replacement and alternate-slot
handoff (`114`, `149`, `159–161`, `163`, `169`, `207`, `208`, `2140`).
Use `11898` for descriptor setup. Check scalar roll first, then explicit
up vectors, view invalidation and roll conversion (`11877`, `11874`).
Compare near-vertical views before and after the camera getter.
Resolve the camera that actually submitted polygons. Keep split opt-in
until layout selection is established for each mode; retain shared view.

**Submission.** The [six model queues](../engine/gameplay/model_pass_queue.hpp)
now feed the [renderer](../engine/graphics/render_engine.hpp) separately
for each viewport. The native stage uses mask `0x0f` (queues 0, 1, 2);
active bodies and visible part slots use `0x47` (0, 1, 5). Each slot
has its own identity, including slots sharing one asset. Queue heads
are visited newest first. Deferred depth sorting stays within each queue.
`stage_viewport_render` observes the second actor, first actor and stage
in both opaque submissions. The global queue test runs 8,200 frames;
the startup limit remains in force. Compare original actor collection
order, prop and alternate masks, camera filtering, depth and overlays
(`103`, `104`, `2140`, `2148`, `12001`, `12003`) against a continuous view.

**Overlay order.** Reproduce the paired Remote Bomber reference: actor
strips (`1016`) between body lists 15 and 16, then the session quad
(`1018`) after list 16. Compare color and depth per viewport with each
overlay disabled in turn. Require an observed kind-2 packet before
enabling `1014` in a battle route.

**Shading.** Keep ST42's stage light list (`86`) separate from the four
cockpit lists (`88`). Reproduce the two-view Remote Bomber highlight and
its constant-matrix control with lights removed. Compare graphics commands
and final pixels separately. Follow `11842` into view-space
ambient, directional, point, spot and specular channels where selected.
Track light masks, attenuation, transformed normals, highlight coordinates,
UV generation, texture matrices, palette selection, wrapping, filtering,
material animation and per-draw overrides. Extend the shared material
representation and [GL backend](../platform/gl/gl_renderer.cpp) beyond
the current two-texture approximation as actual materials require.
Compare GX texture-combiner (TEV) color and alpha independently, including
register dependencies, rounding, clamp, alpha comparison, blend, depth
write, culling, fog and draw order. Reuse `99`, `101`, `2162`, `11730`,
`11796`, `11802–11803`, `12183`, `12186`, `12189`, `12192`. Preserve
explicit unsupported-material errors.

**Scene.** Qualify ST42 visual and collision alignment, stage props,
background, ground shadows, impact marks, trails, particles and fades
against reference captures. Determine the actual shadow producer and
receiver before choosing a technique. Implement [view-local obstacle
fading](stage-viewport-occlusion.md) by connecting camera segments (`638`)
to the recovered draw callback (`1945`). Preserve collision and the other
view's material. Test the texture-disabled dark alternate separately from
ordinary transparency.

**Pass:** match the original framing at its recorded aspect and resolution
before testing wider displays. Check `0107` in motion with and without a
highlight, two differently tinted instances, a translucent overlap and
a moving foreground obstacle. Save per-view color/depth and final frame
comparisons with HUD both off and on. Keep the full-window `640×449`
odd-height split regression. A queue trace alone cannot qualify pixels.

### 4. Match human controls, movement and terrain

- Sample held, pressed, released, inhibited, buffered and flick inputs
  at their original boundaries. Handle retarget, lock and assist
  separately from attack admission. Compare `1420` and `1422` through a
  real poll, request 4 and the next roster pass. Preserve the remembered
  target and test loss, replacement and no eligible target.
- Keep camera-relative movement, travel heading, body heading and temporary
  upper-body aim independent. Reproduce turns, acceleration, directional
  dash holds, settle, brakes, move cancellation, wall slide, ledge exit,
  ground slope, launch, air control, relaunch, descent and landing. Test
  collision and interruption at every phase boundary.
- The [ground movement pass](retail-roster-extraction.md#grounded-battle-test-movement)
  binds 181 turn/travel profiles, 120 looping walks, eight timed
  reselections, 101 direct idle returns and 17 damped stops.
  Compare short reversals, release during blend and re-entry
  against scheduled inputs. For the other stops, retain lower events
  `+1D0E/+1D0F`, blend state and damping inputs through exit.
- Extend [Sasuke](sasuke-air-points-checkpoint.md) program 12/clip `0:25`
  recovery beyond the flat-floor control. The split Workshop test enters
  recovery at tick 116, fall at 123, floor contact at 129 and landing at
  130. Preserve the optional separate
  air-point policy until its admission and reset are matched. Keep G-Red's
  meter, Blue Striker's nonboost recovery, hover-floor contact, glide,
  fixed airborne stance and special traversal as distinct capabilities.
  Use [family observations](borg-movement-families.md) to choose tests.
- Extend shared stage queries to floor/ceiling, slopes, edges, moving
  support, push-out, destruction and respawn. Check previous support,
  geometry refresh and carry order. Qualify static ST42 first. Admit
  moving props only with verified owner and collision lifetimes.

**Pass:** reproduce the 142 shared jump heights, apex 606.6 and steering
travel 305, then independently check touchdown and the following reset.
Keep Workshop's tick 78 stationary wind-up and tick 85 burst as native
regressions. Exercise all five turn sectors, chained movement, depleted
resources, steep contact and the same controls facing opposite cameras.

### 5. Join attacks, hits and visible reactions

Use [portable gameplay declarations](borg-gameplay-api.md) and the shared
world. Convert exact installer contexts and outcomes by move family.
Check the [moveset handoff](borg-moveset-recovery-handoff.md) for open
functions and original comparisons before promoting a basic attack.

| Work | First acceptance cases |
|---|---|
| Selection and timing | Neutral/directional/close, air/ground, hold, charge, release, cancellation, priority, cooldown, stock and reload (`1132`, `1440–1441`, `1488`). Check program event, muzzle, debit, allocation failure and first active shape separately. |
| Carrier and receiver | Follow spawn, aim, steering, lifetime, sweep, eligible teams, owner exclusion, stage hit, reflection, pass-through, child creation and reuse. Compare ordinary type-0 stop/late slot return with Machine Red's two-receiver continuation. |
| Collision and damage | Join `569`, `581–583`, `585`, `617`, `619`, `677`, `678`, `587`. Preserve pair order, filters, fresh/duplicate hit tokens, resistance, guard, healing, linked recipients, amount requested, actual HP removed and credited damage. Check simultaneous hits, empty pools and same-slot reuse. |
| Reaction and effects | Compare hit stop, local impact point, flash, sound, impulse, launch, wall impact, knockdown, invulnerability, recovery and get-up facing (`591`, `1317`, `1319`, `1322`). Cancel a Tau melee before publication and verify its allocation returns. |
| Broader moves | Expand to beams, melee chains, homing, ballistic and placed weapons, remote commands, sustained fields, shields, support, grabs, tethers and returning parts. Require reach, interruption and cleanup for each declared route. |

**Segment query `641` is recovered.** The original result can depend on
two previous guest stack words and guest address values. For `457` pin
the history produced by the preceding terrain call; test `415` separately.
Determine portable inputs or an equivalent verified rule for each reachable
case. Keep guest state in offline comparisons. Never substitute host
addresses, uninitialized native memory or guessed zeroes. If a history
cannot be derived, keep that exact compatibility branch refused.

**Pass:** Normal Ninja's grounded X reproduces its frame-22 debit, visit-48
completion and depleted refill on the qualified route. Preserve Sasuke's
authored timing separately. Check direct hit, wall, floor child, denied
child, survivor `180 → 172 → 155` and isolated `8 → 0` KO with one award.
Compare `1528`, `1872`, `1874–1875`, `2009–2010` against pose, effect
and audio timing, including a miss with no damage.

### 6. Drive CPU opponents and allies through ordinary inputs

Extend [PortableRosterAi](../engine/gameplay/portable_roster_ai.hpp).
The [scan and pursuit opt-ins](retail-roster-extraction.md#roster-cpu-scan-and-pursuit)
now exercise ordinary movement and attack admission. The native driver
owns decisions per round, seat and generation. Its clear ground approach
uses a rival position in place of a navigation node. The recovered
direction bits drive ordinary pad movement. The test compares
430 successive commands, accepted attacks and final states across headless
and split OpenGL for `0001`, `0000`, `000A` and `0107`.

Keep the authored CPU selectable. Add validated profile operands for
decision modes, timers, weights, range/charge gates, movement class,
target preferences, difficulty and proved special actions. Persist state
per round, seat and generation. Consume randomness in the observed order.

1. Match eligibility and dispatch (`403`, `404`, `419`), target ranking
   and goal refresh (`448`, `478`, `459`). Compare selected actor,
   remembered actor and teammate independently.
2. Add travel, obstruction, height and path decisions (`408`, `413–415`,
   `457–459`, `462–463`). Feed real stage and actor queries. Use the
   [18 recovered AI helpers](battle-recovery-handoff.md#2-borg-ai) to
   compare goal replacement, XYZ versus XZ arrival and steering cutoffs.
3. Add dodge (`439`), weighted attack (`443`), melee (`449`) and special
   actions (`492`). Compare desired stick, aim, button edges, queueing,
   rejection and actual move. CPU requests must pass the same action and
   resource checks as player input.

**Pass:** deterministic consecutive decisions in 1v1, ally 2v2 and a
six-seat encounter. Vary target ties, range boundaries, cooldowns, cover,
live projectile threats, depleted stock and KO/replacement. Compare
decision traces before evaluating match outcomes. No silent heuristic
substitution on a claimed recovered route.

### 7. Complete battle presentation and sound

- Bind the actual mode's entrance, camera cut, briefing, ready/go,
  control enable, pause/resume and time warnings. Compare when gameplay,
  presentation, HUD and audio each freeze or continue.
- Build the HUD from validated layout, font, icon and animation data.
  Use `2466`/`2469` for initialization and health changes; compare all
  four ports, damage lag, flashing, healing, display clamp and replacement.
  Add team Force, ammo/charge, mobility, timer, target/ally markers,
  off-screen indicators and result transitions. Compare safe areas and
  clipping per view. Hide debug labels in compatibility captures.
- Route original cue requests through shared audio. Check bank, variant,
  timing, voice priority, spatial gain, loop start/stop, pitch, hit pause,
  music transitions and retirement. Test simultaneous requests, missing
  resources and muted playback. Validate recorded samples and audible
  output independently of request logs.

**Pass:** a synchronized opening→combat→KO recording shows the original
HUD timing, readable split-screen markers and one sound per owned event.
No orphaned trails, loops, voice or markers after pause, replacement or exit.

### 8. Close the match and hand it back to the host

1. Use `7641–7643`, `7798`, `1074`, `516` to bind configured/saved Forces,
   teams, costs, levels, spawn ordering and readiness. Keep prepared
   resources separate from active actors, input admission and receiver
   publication. Cover one/two local players, allies and six seats.
2. Track HP zero, credit, Force debit, KO phase, receiver withdrawal,
   effect ownership and body retirement separately (`1145–1146`, `1462`).
   Reuse [reserve preparation](../engine/gameplay/battle_reserve_preparation.hpp)
   and the shared world. Verify `1053`, `1078`, `737` across funded
   replacement, unavailable resources and no reserve. Rebind cameras,
   HUD, audio and AI to the new generation only when ready.
3. Compare Tau → Time Bomber from request through natural delivery,
   first pose, first input, receiver readiness and first rendered attack.
   Keep supplied archive delivery and the Workshop replacement run as
   separate evidence. Test delayed and failed delivery, repeated KO and
   simultaneous exhaustion.
4. Resolve winner, timeout, notices, result draw and exit (`2099`, `2102`,
   `3690`, `3695` where selected). Honor the [result contract](battle-result-consumer-checkpoint.md).
   Keep unsupported ties, unfinished continuation, edited Borgs, stale
   attempts, cancellations and save failures outside award paths.
   Story and Challenge consume a validated result through their own
   content rules and engine-owned transactions.

**Pass:** play from Force selection to return, restart and play a second
match. Verify one debit and award per qualifying event, no stale owners
or growth in live allocations, and no progression on refusal.

### 9. Expand across the roster and qualify delivery

- Run the [extractor](retail-roster-extraction.md) read-only into fresh
  output. Diff all 206 definitions after every shared change. Group by
  selected installer, movement, pose bank, material, dependent-part
  behavior and action factory. Index clips automatically and use saved
  classifications as checks. Track exact exceptions per Borg.
- Keep normal, alternate appearance, level, temporary form, transformation,
  paired fusion, special actor and boss admission independent. Include
  Gold Hero return, Titan form changes, two-seat fusion and Galactic
  Emperor limb damage/phase changes. Verify ownership on interruption,
  KO and return before enabling each. No inferred gameplay from a model.
- Route authored and converted content through the same versioned,
  bounded [engine interfaces](architecture-directions.md). Keep retail
  identities in conversion tooling. Ship an asset-free executable with
  separately supplied content. Keep platform work under `platform/`.
  Verify Windows SDL/GL discovery, safe stage file access, input, audio
  and captures on an actual Windows build before claiming support.

## Review and release gates

| Check | Evidence required |
|---|---|
| Event order | Exact discrete states, IDs, generations, counters, RNG order, input edges, hit/retire visits and queue order. Stop at the first difference. Log injected inputs and unsupported branches. |
| Geometry and camera | Compare root, joints, sockets, normals, bounds, projection and screen-space anchors per visit. Preserve exact angle words where established. Use route-specific error bounds; retain the 1,440-sample ST42 correction comparison and its observed maximum `0.000488281` separately from live camera results. |
| Presentation | Align by event and displayed frame. Record resolution, aspect, crop, field mode, color space and viewport. Compare silhouettes, depth ordering, material regions, highlights, transparency, UI and timing separately. Calibrate repeat-capture variance before setting thresholds. Review stills and moving sequences. Never mask a missing part with a whole-frame average. |
| Regression | Run `native_air_point_policy`, `borg_gameplay`, `stage_viewport_render`, `attachment_transform`, extraction tests and relevant host smokes. Include `explicit_roster_smoke.py`, `retail_ninja_bomb_smoke.py`, CPU/stock/Force tests and original authored input-to-payload and mixed Workshop sweeps. Check both headless and OpenGL paths. |
| Stability | Test cold and warm load, long matches, pause, repeated restart, allocation exhaustion, reserve churn, two views and high effect counts. Measure simulation and render times separately on recorded hosts. Verify supported workloads sustain the simulation cadence without changing decision order. |
| Release scope | Maintain per-revision, stage, Borg, form, move, mode and feature status in the [coverage tracker](borg-recovery-coverage.md). Record original evidence, native implementation, last passing test, remaining assumptions and refusal reason independently. Require uninterrupted native and reference sequences for any full-match fidelity claim. |

The first review should show the same moving actor from both views, the
first differing pose or pixel if any, and the next unresolved producer.
That gives the recovery team a concrete question while native work
continues on already verified behavior.
