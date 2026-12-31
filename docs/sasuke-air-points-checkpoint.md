# Normal Sasuke: jump points, air dash and landing

The [loaded normal `000A/0` replay](api-map/gg4e08-sasuke-air-points.json)
distinguishes four events: requesting a jump, entering the jump, entering an
air dash, and resetting the used count. This is a three-point **jump** count,
not a shared jump/dash budget and not a flight meter.

| Boundary | Original observation | Native Battle Test |
| --- | --- | --- |
| Ground takeoff | Selector 4 leaves 0 used; ascent entry spends the first point | Accepted jump moves and spends on the same update |
| Air relaunch | A conditioned pulse below the cap can request selector 8; entry, not the request, spends. Ordinary fall also requires readiness; active dash does not. | A fresh native jump spends immediately below the cap, including from an active dash. This does not reproduce the source readiness gates. |
| Air dash | Buffered flick admits wind-up at each count. The request leaves the count alone. Wind-up changes 0 to 1 and leaves 1, 2 and 3 unchanged. The meter stayed at 10,000. | An opted-in accepted air dash seeds 0 to 1. It spends no additional point and can still dash at the jump cap if the authored dash gate allows it. |
| Landing | Landing entry clears airborne state but preserves the count. The first following grounded resource update clears it. | With the opt-in, native touchdown preserves the count. The next grounded update clears it before native input processing. |

The original fixture opens two archive-loaded normal actors, then uses bounded
branches of the loaded Sasuke actor. The matrix declares the current selector,
input, and readiness state. The dash and relaunch cases run the original
request gates; accepted cases then enter the relevant lower handler up to a
verified call boundary. The landing case tests resource logic before and after
landing entry, not floor collision. The
[earlier scheduled witnesses](borg-controller-audit.md#takeoff-relaunch-and-landing)
provide the separate walk-off and lower-floor landing evidence. All 67 new
observations matched O0/O1/O2; the prior dual-scene entry and melee receipts
also reproduced byte-for-byte.

The [extractor opt-in](retail-roster-extraction.md#sasuke-air-points-test)
replaces only the authored `air-action-budget=3` on the qualified normal
Sasuke package. The native tests keep the combined-budget control, the
jump-only control without seeding, and a grounded dash that cannot seed.
They also check a relaunch from an active native dash and refusal at the jump
cap. Neither matching account transitions nor loading the generated package
matches the full original controller: input conditioning, pose clocks, dash
budget/chaining, support terrain and live HUD drawing remain outside
this binding.

Fresh baseline and opt-in extractions each produced 206 normal packages.
Of 2,894 file pairs, only Sasuke's gameplay and source index and the
top-level extraction receipt differed. On the built headless host, both
generated Sasuke packages produced the same eight grounded-B events,
including a 7 HP authored hit. Native movement assertions ran separately
in the unit fixture, including under sanitizers. This was not a 206-Borg
runtime comparison.

## Ordinary ground travel

Normal Ninja (`0000`) and Sasuke (`000A`) independently bind the same
movement record and motion bank. Both now request walk `0:1` with no
initial displacement. `8005F3A0` chooses `10 / 9.5 / 9 / 8.5 / 8` from
front through back, retains the entry heading and interpolates 11–19
turn updates. `8005F578` uses 12 on the update after turning completes;
`80066E40` then spends 0.04 of the remaining signed angle per update.
The former fixed entry of 9 was the side-sector operand. The preview
pace of 5 belongs to the solo lab.

The walk wraps before sample 25. `8005F6C0` clears speed immediately
and requests program `0:31`; `8005F624` requests the corresponding upper
lanes. Both new descriptors force unmirrored playback. Program 31 aliases
the looping idle, which blends for ten updates and continues past blend
completion, wrapping before sample 120. The [real-bank test](../tests/unit/native_battle_mvp_borg.cpp)
checks socket/display agreement through both transitions and all 20
joints against direct samples after blending. The [VM test](../tests/unit/character_motion_loop_clock.cpp)
checks the repeated sample at blend completion. Scheduled original
controller comparisons remain open.

The [picker regression](../tests/host/interactive_ninja_smoke.py) drives
both normal packages and the practice versions through the desktop input
mapper. With the older continuous input, raw Y `-9000` routed to `-19`
and sustained 12 units per update. With `walk-stick=30`, the same input
stops both Ninjas on tick 20. Restarting on tick 21 interrupts the idle
blend without displacement. The next forward step uses 10. A clean release
on tick 53 followed by a reversal selects 8, and the later side step uses
9. The actor and matrix-0 XZ stay fixed throughout the neutral intervals
even while the camera settles. These are sampled inputs; a release and
re-press between simulation samples can still appear as one continuous hold.

## Grounded throws

For normal `0000` and `000a`, moving B keeps the nine lower joints
walking and steers the eleven upper joints. Stationary B requests
separate upper and lower clips. The return samples the unblended lower
target and extends when the interrupted lower blend has more time left.
Ordinary and practice keep separate durations, repeats and stock.
Record 15 spins around local Y relative to the flight vector.

The seven primary type-14 throws (`0000/02/03/08/0a/0b/0c`) use the
40-unit speed and stage query from `8006F11C` and `8006F268`.
The 600 countdown runs before travel, including the immediate visit,
allowing 599 segments. `8006F388` queries the stage between current
and previous positions. Native swept contacts give a wall priority
on a tie. This does not restore the two original impact effects.

Only Normal Ninja and Sasuke have qualified two-lane seed-zero poses.
Their upper program sets `+1CEF` on unit-rate visit 9. `8006FE54` checks
the moving aim before the program update; outside ±18432 it selects
`2c030005`, which resets the phase and routes to `8006FB44`.
The stationary request clears planar velocity. `8006FC24` uses turn
selector 193, reading 4864 at actor record `+AE` at unit rate. Both
handlers spend the 30-visit budget on unsuccessful turns only.

`8006EE14` tests joint 7's negative X against the target from the
muzzle (`8006C334`): 60 degrees for Normal Ninja, 85 for Sasuke.
`80083D60` supplies the accepted direction. Native stars keep the launch
vector as requested. The source also has a conditional retention path:
`8006AE60` sets `+7D2 & 4` for a target inside the applicable far range.
At action admission `8006A140 → 8006BDA8` copies that byte to `+D0`,
the selected shape/owner to `+C8/+CC` and shape `+64` to `+518`. Nonzero
`+6B8` clears both pointers and the flags. `8006B1F8` refreshes `+518`
from the retained shape. For an accepted noncoincident throw `80083E04`
clears the projectile's shape unless bit 4 is set. `80083874` can also
drop it on owner invalidation or within the 100-unit shape cutoff.
With a surviving reference `80083AD4` can call `8006C440 → 8006C1C8`
every fourth visit for a turn of at most three degrees. The forward
fallback clears the reference unconditionally. Live retention and the
frequency of that correction need an original moving-target trace.

Use `--target-anchor-test --retained-throw-test` with the normal-only
source-pace and basic-shot conversion for the ordinary retained point.
`8006660C` and `8006672C` check the attacker's membership before using
the refreshed `+518`. Changing the HUD lock during wind-up does not
transfer membership. On moving arc refusal, `8006FE9C → 8006A3D0 →
8006A104` installs the new selection before the stationary successor.
The tests cover a locked rival moving during wind-up, losing its shape,
changing the HUD lock before and after release, and an explicit re-entry
that transfers membership and pays once.

The native actor chooser, smoke gate, body heading for caller matrix Z,
last published simulation pose for the socket and action-frame cue remain
stand-ins. A recipient without a bound point uses the native centre-height
proxy. The practice Sasuke override keeps its authored repeats and original
five-field `throw-aim`. The other five star profiles retain their authored
release clocks and aim. Linked targets, `+6B8` effects, original scheduling,
time scaling and conditional in-flight corrections remain open.

`8006F708` creates independent dagger and held-bomb children. The native
binding keeps dagger record 11 on joint 7, then uses the source mode-1
mount on joint 13 when the B hand changes at visit 9. The native action
boundary still ends the swap. X mode 2 keeps the dagger in hand. The
held bomb appears on visits 10–21 with positive stock. Precise draw-back
timing remains open. The [neutral chain preview](borg-attack-pipeline-recovery.md#neutral-chain-battle-preview)
keeps the dagger in hand while the separate projected slash travels and
fades. See also the [X test](retail-roster-extraction.md#normal-ninja-and-sasuke-grounded-x-bomb-test).

Shuriken Ninja's regular rear mount uses record 7 and the initial
five-step turn. The X phases and child lifetime remain open. Sapphire
and Ruby Knight bind shield 10 and lance 13. Their bright magenta
appearance and missing body effects still need material and child tracing.

## Ground dash and jump

The native roster binds both Ninjas' four ordinary dash clips through
[`ground-dash-timing`](borg-gameplay-api.md#profile). Forward and backward
reach the cue at frame 11; the side clips reach it at frame 7. Holding
uses four drive updates starting at the cue. The package contains settle
speeds sampled from each clip's root track. The left curve matches all 13
retained settle returns at visits 912–924. The native controller uses its
entry direction and shared body contact throughout. The original flick
buffer, mid-dash turning and independent upper-lane timing remain open.

## Ordinary ground-jump trajectory

Fresh retail conversions of normal Sasuke declare
[`ground-jump`](borg-gameplay-api.md#profile) from the bound actor record.
The native trajectory starts at 26.1 units per visit and uses 0.1 gravity
for 11 visits. The fall phase starts on visit 12, with gravity 1 and
camera-relative steering at 5 units per visit. This is independent of
the air-point opt-in. Native input still starts the jump immediately and
uses its own relaunch, dash, landing and pose clocks.

The flat native replay matched all 142 shared airborne heights in the
retained neutral and +32 stick traces within 0.001 world units, including
the 606.6-unit apex. The steered jump travels 305 units by touchdown.
The native flat floor now clamps on visit 72 and enters grounded landing
on visit 73. The qualified rise and fall clips are `0:7` and `0:8`;
landing uses `0:9` for the native six-update window.

## Air-dash wind-up and active trajectory

Fresh conversions bind wind-up clip `0:14`. Entry halves the accepted
planar velocity and vertical velocity without moving the root. The next
5–9 updates apply those reduced rates and the wind-up gravity while the
body turns toward the selected heading. The duration is selected by
the turn angle. The active phase begins on the following update.
The split-screen Workshop run entered wind-up at tick 78 and the
level 30-unit burst at tick 85. A separate side-dash playback matched
the joint positions from the individual clips throughout all eight
wind-up poses and 31 active poses.

The active phase binds `air-dash-drive` to clip `0:23`, looping
from frame 5. The active phase starts with zero vertical speed and a
30-unit planar step. Subsequent active updates subtract 0.18 from planar
speed and 0.2 from vertical speed. The source timer supplies 30 updates
after entry. The native unobstructed test gives a 93-unit drop across
the active phase. All 14 samples after the pose wraps repeat their
expected clip frames within 0.0001 units of joint translation. The
split-screen Workshop test enters the dash at the three-jump limit with
the separate-count opt-in enabled and keeps the used count at three.

## Continuous Workshop run without transitions

Program 12 selects descriptor 13 and clip `0:25`. In the split Workshop
fixture the drive ends at tick 115 with 24.6 planar speed. Recovery runs
on 116–122 with retention 0.99, gravity 1 and independent stick drift 5.
The frame-5 pose repeats on the final wait. Fall switches to `0:24` on
123 and preserves momentum. The 55-unit collider offset clears then;
the floor request is on 129 and landing entry on 130. Jump points reset
on the following grounded update. Interrupted recovery, an accepted
charge and a drop away from a pending contact have separate unit cases.

The headless and OpenGL traces agree for 150 updates at 640×449 with
no restart. The [pose test](../tests/unit/native_battle_mvp_borg.cpp)
compares 20 transformed bone points per visit against independent clip
playback for 43 samples, including all seven recovery visits. These
comparisons use native sampling on both sides.

```sh
PYTHONPATH=. python3 -B tests/host/retail_battle_motion_smoke.py \
  build/battle-accuracy-cmake/gf_native local/sasuke-air-points --opengl
```

## Air-dash transitions

With `--air-dash-blends`, the four ordinary requests use these local
bindings on Normal Ninja and Sasuke:

| Phase | Selector | Program | Descriptor | Clip | Mode-1 duration |
| --- | ---: | ---: | ---: | --- | ---: |
| Wind-up | 15 | 10 | 10 | `0:14` | 2 |
| Drive | 16 | 11 | 11 | `0:23` | 4 |
| Recovery | 17 | 12 | 13 | `0:25` | 4 |
| Carried fall | 6 | 13 | 14 | `0:24` | 10 |

`800487EC` adds one to the duration operand and seeds the clock with
delta. `8004A00C` holds the incoming frame and requests it again at
completion. `8004CD24` tests the old motion before advancing it.
At unit rate recovery therefore shows frame zero at ages 0–4 and
finishes on age 10. `800617E4` checks lower completion after motion
and contact, then sets `+590` to 1 for the selector-6 fall request
at `8005FE04` / `8005FECC`.

In the 150-tick exercise wind-up still starts at 78 and drive at 85.
Recovery now spans 116–126. Fall starts at 127, removing the 55-unit
offset. Landing stays at 128 on the installed stage and 130 on flat
Workshop. The new [pose test](../tests/unit/native_battle_mvp_borg.cpp)
compares 63 samples per Ninja with a motion-only two-lane VM using
the packed tracks. It checks each transformed joint, the drive loop,
the recovery wait, release sockets and same-tick redraws. This is a
native comparison. The original flick buffer, variable playback rates,
non-flat landing and full controller timing remain open.

## Normal Ninja airborne binding

`--normal-ninja-air-test` checks Normal Ninja's own AFS member 485 and
the exact `8006F4F8` installer. Model zero uses `802D3DC8`; only model
ten takes the `802D3EE0` override. Both 280-byte configurations are
identical. The normal actor records, movement program roots, selector
table `802D3FF8` and motion bank also agree. The body models remain
separate. This is a static equivalence check of the scoped operands;
the scheduled Sasuke replay remains specific to Sasuke.

Configuration byte `+11` is zero. `800565AC` therefore writes policy
zero to `+7CD`. The ordinary ascent and relaunch increment `+747`,
the request gates read the limit 3 from data `+9F`, and the dash
wind-up increments only an empty count. The grounded reset uses the
previously cached airborne bit. The opt-in reuses the existing native
jump, wind-up, drive, recovery, fall and landing owners. Native
admission, air relaunch speed, body response and non-flat landings
remain provisional.

The 150-tick mobility exercise matched both Ninjas' movement samples
in split Workshop and on the installed stage. The ordinary bomb demo
also jumps at tick 57, before the frame-22 release at tick 64.
Normal Ninja now releases higher. In the solo Workshop test the actor
contact moved from 72 to 73 and the wall contact from 70 to 71.
The split fixture moved from 71 to 73 for actor contact and retained
70 for the wall. Reverting just the ground-jump trajectory and its
clip bindings in a disposable control restores the previous ticks.
Debit, release, damage amounts and motion sound frames stay unchanged.

## Reproduce the air-point fixture

Build the original fixture with the [phase fixture flags](retail-code-atlas.md#shared-action-gate),
substituting [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp).
Then run against a qualified local DOL, AFS and unmodified recomp module:

```sh
python3 -B tools/build_native.py --tests native_air_point_policy,normal_sasuke_air_points --jobs 2
python3 -B -m tools.analyze.retail_sasuke_air \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual_scene_entry_fixture /path/to/gGG4E08_recomp.so \
  build/direct/native_air_point_policy /tmp/opencode/sasuke-air-points.json
```
