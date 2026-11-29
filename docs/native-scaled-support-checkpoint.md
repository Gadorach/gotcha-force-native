# Entering size for support, current size for collision

The authored `scaled-ground-drop-limit=entering-scale-v1|coefficient`
row freezes a downward limit from the recipient's **entering applied
scale**. The walk uses that limit at its accepted X/Z. The later size
clock and posed sphere publication still use the current scale; a new
contact changes only the target at the end of the visit. Fixed
`ground-drop-limit` rows keep their old meaning.

The installed test loads normal Patra Witch and Sasuke models and
motion banks, then supplies authored casts, a normal posed sphere
and a flat 100-unit ledge. It does not install retail scale rules
or reproduce the source cast's trajectory or the world-tail correction.

At the decisive shrink crossing (tick **43**) the entering scale is `3F3FFFFF`
(about **0.75**) and the 140-unit coefficient yields `42D1FFFF`
(about **105**). The walk snaps down. On that same visit the sphere
already uses **0.70**: a wide probe misses, and a slightly closer
probe hits. Both probes would have hit the larger entering sphere.
The next refresh is **98**, but cannot undo the completed snap.

| Authored control | Limit at crossing | Decision |
| --- | ---: | --- |
| Shrinking, entering scale ≈0.75 | ≈105 | Snap |
| Same approach a visit later, entering scale 0.70 | 98 | Drop |
| Same later step with a fixed 140 row | 140 | Snap |
| Unit scale, coefficient 80 | 80 | Drop |
| Settled growth to 1.4, coefficient 80 | 112 | Snap |
| Settled growth, dash over the same edge | Default 45 | Drop |

Only the authored recipient's ordinary downward support test changes.
The profile refuses a simultaneous fixed row, missing size receiver,
non-unit base or products above 300. Missing or foreign terrain is
refused, and existing size-lane restrictions still apply. There are no
new default or extraction bindings, no pose or mesh resize, and no
uphill, peer, projectile or movement-speed scaling.

GCC and Clang ASan/UBSan produced identical installed traces.
Both rebuilt numeric tests reproduced the earlier 112 dimension
words and eight source verdicts; the short-ledge receipt was
unchanged. Python unit discovery: **1,243 passed, 146 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_size_receiver,scaled_support_step,native_ground_drop_limit --jobs 1
build/direct/native_size_receiver "$GF_BORG_ROOT" "$GF_STAGE_ART"
```

Run [`retail_scaled_ledge`](scaled-ledge-checkpoint.md#reproduce) with
the rebuilt numeric test to compare the dimension helper against the
previous source receipt. The authored installed test does not require
the source replay module.
