# Opt-in native placement deceleration and bob

`placement-flight=parent|speed-first-bob-v1|0.1|0|384|40|150|0.125`
selects an [authored motion policy](borg-gameplay-api.md#paid-placement).
The numbers above are the reviewed Bomber motion operands with an
explicit initial phase of zero. Neither extracted package declares the
row. Undeclared placements still use their existing velocity and timing.

## Ownership and refusals

- The paid marker obtains the launch point and fixed direction using
  the existing release path. A successful publication does not advance
  the new motion clock. Each later moving visit subtracts from speed
  first, then rounds direction × speed before adding the displacement.
- At the first nonpositive speed, the carrier remains at its current
  root. The stage height provider must return a finite, in-range
  height at that point. The engine then commits zero speed, a fixed
  phase read from the row, and a phase-compensated vertical anchor.
  Later bob visits advance phase before using the old anchor, and
  lower the saved anchor only if it exceeds the retained threshold.
  Height is not sampled again and the object is not marked grounded.
- No provider, a refusal, or an invalid/missing height closes the
  paid placement. It opens neither a bob nor an expiry area; stock and
  cell return on their existing separate visits. Unit-visit flight and
  shot-rate or shot-pull fields are not admitted in the same battle.
- Commands can close the parent before its next flight update. An
  authored terminal area takes the committed root, not a predicted
  bob point. Normal contact, guard, authored expiry, and placement
  shape publication still use the existing native paths; the new
  policy only supplies motion.

## What matches

The [loaded flight receipt](bomber-flight-checkpoint.md) supplies the
starting point, direction, speed, countdown and empty-grid floor for
Time and Remote. The native scheduler matches the carrier position,
speed, stop substate, phase, vertical anchor, threshold and countdown
on all **320** observed original visits with those supplied inputs.
This does not match native release animation,
draw poses, original randomness, stage-floor selection, expiry, or
damage. The native shape is still the authored proxy, not the original
role-preserving sphere/capsule publication.

The installed headless test separately enables the policy on a disposable
Time Bomber. It checks one stop at the expected visit with a nonzero
declared phase and an otherwise unchanged event trace. The native unit
test covers missing and invalid floors, lower floor anchors, phase wrap,
direct hits, expiry, and a command both before stop and during bob.
ASan/UBSan placement, KO Force, installed B and reserve checks passed,
as did the headless area, Remote X and legacy controls. Python:
**1,168 passed, 129 skipped**.

## Reproduce

Build the native test and headless host, then run:

```sh
python3 -B tools/build_native.py --tests native_placement_flight,native_projectile_placement --sanitize --opt 0 --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_flight_motion_smoke.py build/direct/native_placement_flight
PYTHONPATH=. python3 -B tests/host/placement_flight_smoke.py \
  build/direct/gf_native local/time-bomber-placement local/content/native-battle-mvp-v1
```

The motion smoke checks all 34 published receipt samples and a
continuous numeric reference. To compare directly against all 320
observed source visits, pass `--original-reports` with `time.report`
and `remote.report` from the qualified `--world-time-b-flight` and
`--world-remote-b-flight` fixture runs. The script checks both raw
report digests before comparing, and never installs the source reports.

## Next boundary

Match swept placement publication separately from motion so that the
same carrier, outgoing segment and receiving shape keep their exact
ownership. Prove threshold, midpoint, endpoints, and terminal root
with the same motion, and don't infer accepted damage from publication.
Retail keys **19/20** and package extraction stay unchanged.
