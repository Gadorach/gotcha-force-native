# Portable recipient size lease

[`BorgSizeLease`](../engine/gameplay/borg_size_lease.hpp) owns a
temporary size offset, target, applied scale and visit counter for
one recipient. The contact resolver still decides which recipient
was struck and whether the token is fresh. Only fresh, already
resolved **zero-HP** contacts may queue a size request. A size
request cannot write HP or award damage credit, and does not depend
on allocating a visual effect.

The contact queue, scene consumption and size clock are separate:

- Fresh signed steps batch per recipient. An opposing batch can
  sum to zero without restarting a timer; no accepted contacts
  means there is no batch to consume.
- Consumption changes the target, not the applied scale. A changed
  nonzero offset starts 900 visits. Exact cancellation keeps the
  old clock; an already retained contact has no effect.
- The size clock ramps by 0.05 in binary32. On the expiry visit,
  the target returns to base before that visit's ramp. The raw
  index can advance even if lookup stays clamped to the same row.

The authored API checks table bounds and reachable scales and
refuses unsupported step values and queue overflow instead of
wrapping. It does not infer a roster member's table or permissions.

## What matched

- The [live Patra/Sasuke runs](live-type60-checkpoint.md) compare
  the portable clock, target, applied scale, step limit and core
  radius on **189 returning visits**. The limit uses the entering
  scale; the radius uses the current applied scale. The previous
  live receipt is unchanged.
- The [20 detached single-contact cases](api-map/gg4e08-type60-scale.json)
  compare mask refusal, table-bound clamping, first and last active
  samples, expiry and return. The
  [10 detached repeat cases](api-map/gg4e08-type60-refresh.json)
  compare separate and batched contacts, cancellation, stacking
  and the retained-token negative control.

These comparisons do not qualify live retail expiry, mutable rigs,
visual-effect lifetime or dynamic support. The
[installed posed sphere follow-up](native-size-receiver-checkpoint.md)
binds the lease only to an authored collision lane. It preserves
the fixed drop limits and default packages.

Both comparisons passed with GCC `-O2` and Clang ASan/UBSan.
The O1/O2 source runs reproduced the existing live receipt
byte for byte. Python unit discovery: **1,235 passed, 146 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests live_size_consumers,scaled_support_step --jobs 1
python3 -B -m tools.analyze.retail_size_lease \
  "$GF_RETAIL_ROOT/sys/main.dol" build/direct/live_size_consumers
```

For the fresh 189-visit replay, use the
[live type-60 reproduction](live-type60-checkpoint.md#reproduce)
with the rebuilt `live_size_consumers`.
