# Authored pose-aware landing for area reactions

An animated, grounded normal recipient can opt into a pose-aware landing gate
for [authored terminal-area flight](native-area-airborne-reaction-checkpoint.md):

```text
area-reaction-landing=flat-pose-v1|body-probe|foot-a|foot-b|centre-allowance|foot-clearance|weight
```

The three probe indices are distinct logical joints in `2..31` and must
bind in the recipient's rig. Logical joint 1 is the centre sample.
Allowances are in `[0,300]` and weight in `[0,1]`. This row neither
creates an attack nor changes receiving shapes, HP admission, launch
parameters or stock. Profiles without the row keep the previous
root-height handoff. Static, non-normal and cruise bodies, special
damage bodies, trailing chains, the legacy presentation-only pose hold
and presentation Y offsets are not supported by the row.

## What the native visit owns

- At an attempted root at or below the selected flat plane, the engine
  borrows a read-only joint sample from the current round's bound view.
  The view composes the current flight pose (including an active retained
  local sample) at the attempted root and existing heading. It cannot
  advance animation, republish the view or choose the floor.
- The [portable gate](portable-flat-landing-checkpoint.md) computes the
  height of the collider. A root can cross the plane without landing.
  Continued flight still needs same-plane stage selection, clear native
  partitions, solid peers and arena bounds. The native peer sweep does
  not let a below-plane root pass underneath standing actors.
- On acceptance, native contact must approve the attempted X/Z before
  the engine commits them. Native landing snaps Y to the standing plane
  and uses its existing landing state and resource resets. The portable
  gate's offset-relative root is **not** the published standing root.
  There is no second movement or new action admission on that visit.
- Missing, invalid, stale or foreign pose samples and failed contact
  checks do not publish any part of the proposed step. They release the
  reaction to ordinary native movement, which can land independently.
  A speed-limit handoff can still occur before the pose gate.

The existing `placement-area-reaction-handoff` trace now distinguishes an
unavailable pose (`7`) and an accepted pose floor (`8`); the ordinary floor
handoff is still `0`. No retail extraction, keys **19/20**, or original
recovery-program playback are enabled. In particular, the source floor
snap, landing slide, dynamic support, program completion and input
readiness are not claimed to match this authored policy.

A separate [authored recovery row](native-area-recovery-program-checkpoint.md)
can now start a native slide and clip-driven recovery after this gate.
Profiles without that row still use ordinary native landing.

## Verification

Detached engine controls exercise a deferred crossing, missing and
incomplete pose data, a blocked crossing and a changed contact height.
The installed-rig test samples the live and retained local pose, rejects
a stale view, and checks the native landing snap. All of those controls
passed under ASan/UBSan. The original landing and post-hit receipts were
unchanged. Python: **1,193 passed, 129 skipped**.

The desktop headless smoke also passed with a recipient opt-in, alongside
the prior ordinary flight and retention controls.

```sh
python3 -B tools/build_native.py \
  --tests native_projectile_placement,bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-retained-pose "$GF_BORG_ROOT" "$GF_STAGE_ART"
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_reaction_smoke.py \
  build/direct/gf_native "$GF_BORG_ROOT"
```
