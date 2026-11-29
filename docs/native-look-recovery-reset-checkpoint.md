# Authored look-tail reset through area recovery

A recipient with `pose-look-tail` and an exact clip-driven
`area-reaction-recovery` program can explicitly combine them:

```text
pose-look-tail-reset=area-recovery-v1
```

This row is required for the combination. It adds no timer and does
not change either default. A look tail and a recovery program must
both be declared on the same recipient. Existing refusals still
apply, including borrowed poses and reserve handoffs. A flat
standing spring also needs the separate
[clip-exclusive opt-in](native-ground-clip-recovery-checkpoint.md).

## Ownership

- An accepted area flight seed starts the recurring tail reset on
  the hit visit. It transfers to recovery only if native landing
  and the recovery entry sample are accepted. While either owns
  the actor, the look tail starts its **next-cache computation**
  from zero and still uses the prepared target point.
- The positive-HP pose reset is separate. It can clear the current
  display angles on the hit visit even if flight is refused. On
  subsequent visits the current pose still uses its carried inlet.
  Paid launch and receiving queries do not write either state.
- Clip-program completion releases the tail before the terminal
  frame is published. That exact frame still displays, and fresh
  input still waits until the next visit. Landing, pose markers,
  grounding, and expiration of a retained-local lease do not
  complete the program. Refused or cancelled flight or recovery
  releases the reset unless a new accepted seed takes ownership.

This is authored native behavior inspired by the [source reset
lifetime](remote-look-lifetime-checkpoint.md), not a binding of the
original recovery program. No source visit counts, body headings,
pose springs or angle words are borrowed. Default packages and
retail keys **19/20** remain unchanged.

## Verification

The installed witness uses two different terminal frames on a normal
rig. Both land at tick **29**; terminal frames **30** and **36** release
the tail at ticks **48** and **54**, respectively. The terminal sample
keeps input closed, and fresh input is admitted on the following
visit. Refusing the first and second recovery samples in separate
runs releases the tail without undoing the hit. Detached tests cover
wall cancellation and supersession without a replacement seed.
ASan/UBSan and GCC `-O2` agreed, and the existing three-Borg terminal
smoke passed unchanged. The prior source look-lifetime receipt
reproduced byte-for-byte.
Python: **1,224 passed, 129 skipped**.

```sh
python3 -B tools/build_native.py \
  --tests battle_actor_look_tail,native_projectile_placement,bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-retained-pose "$GF_BORG_ROOT" "$GF_STAGE_ART"
```
