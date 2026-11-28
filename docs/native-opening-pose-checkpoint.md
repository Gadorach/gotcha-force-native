# Opt-in native opening heading and idle phase

A standalone `GFROSTER 1` preset can declare a physical fighter's
initial body heading and idle frame without changing the package's
ordinary defaults. The package can separately choose an end-exclusive
idle sample period. For example, a supported slot can opt in with:

```text
opening-pose=2|0|9
```

and its gameplay profile can declare:

```text
idle-wrap=end-exclusive
```

Omit either declaration to keep its existing behavior. The
[roster](portable-content-v1.md#reusable-battle-test-rosters) owns
the starting values; the [package](borg-gameplay-api.md) owns its
idle sample period. The stage still owns spawn and floor selection.
This is an authored control, not a recovered constructor or idle
clock injected by a paid move.

## Scope

- Body heading is set once at round start. Target aim and the camera
  are not replaced, and movement may still turn the body.
- A seed is only applied on tick zero of a round. Native pose
  publication must see that tick and keep its consecutive sampling
  chain. Reentry to idle from a different role starts at zero;
  restarting the round reapplies the original declaration.
- The end-excluding policy only changes idle modulo. Its loaded
  last sample must be positive and integral, and the initial
  frame must be inside the declared loop. An invalid seed or a
  missing view update is refused, not replaced with a default sample.
- The opted seat needs ordinary normal animated grounded movement
  without cruise. Borrowed-source and reserve modes do not use this
  opening declaration.

## Actual paid-marker comparison

The installed Remote B test uses `+Z` and seed **9** in a disposable
scenario. The existing native paid markers run on visits **2** and
**7**, selecting idle frames **11** and **16**. They use the same
parity bones and stock debits and match the aligned heading-and-phase
samples of the [launch basis checkpoint](remote-launch-basis-checkpoint.md).
Target aim stays on −X. A second run with seed **115** crosses the
real marker seam to frame **1** instead of the inclusive period's
frame **0**.

The seed is chosen to align the two **native** marker times; the
original authorizations still occur a visit earlier in this layout.
The remaining original launcher Y shift comes from the
[grounded pose pass](remote-idle-pose-checkpoint.md). It is not
added or hidden by this feature. Current receiver world poses are
unmatched; extracted packages and retail keys **19/20** remain unchanged.

The ASan/UBSan marker, roster, gameplay, pose and reserve tests passed.
The installed B controls, swept-flight, close-only Remote X and
legacy headless controls passed, and the original idle receipt
reproduced byte-for-byte. Python: **1,179 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests bomber_placement_launch,battle_roster_preset,borg_gameplay --sanitize --opt 0 --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/opening_pose_smoke.py \
  build/direct/bomber_placement_launch build/direct/gf_native \
  /path/to/borgs local/content/native-battle-mvp-v1
```

The smoke reads unchanged normal Sasuke, Remote and Tau packages for
the numeric test. Its desktop roster control uses a disposable copy.
