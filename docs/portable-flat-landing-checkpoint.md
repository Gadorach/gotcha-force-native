# Portable flat landing candidate

[`battle_flat_landing.hpp`](../engine/gameplay/battle_flat_landing.hpp)
separates two pieces of the [original landing comparison](remote-landing-checkpoint.md):

- The **collider offset** takes an explicit current root, sampled world
  joint heights, heights from one to four selected foot probes,
  and the allowances and weight. It selects the lowest qualified term
  and computes the nonnegative world-Y offset. It does not sample a rig,
  recover missing feet, move the actor or reuse the previous offset.
- The **floor candidate** takes the attempted and previous roots, the
  offset, and an already selected plane. Only the flat, unattached,
  callback-free route is supported. It compares `attempted Y + offset`
  with the plane height. It rejects a separating approach when squared
  displacement is above the tested cutoff, preserving separate
  binary32 squares and sums. On acceptance it proposes
  `floor Y − offset` and leaves the attempted X/Z unchanged.

The caller owns selection of the plane and the exact body and
pose inputs. Unsupported, above-plane, separating and invalid
results leave the destination untouched. The candidate does not
authorize motion, set grounded state, choose a support, zero
velocity, start a slide or advance a recovery program.

## Matched scope

The portable test reads the original selected inputs and outputs:
**5** offset writes, **12** accepted roots and **9** refusals,
including equality, one-word-above, rising and retained-earlier-offset
controls. The original results match bit-for-bit and no refusal
writes a candidate. Detached controls exercise nonzero plane height,
unsupported surfaces, missing foot samples and directional-cutoff
rounding.

ASan/UBSan and GCC `-O2` (with FMA contraction enabled) passed.
Python: **1,193 passed, 129 skipped**.

The numeric step does not pick its own pose operands or approve stage
contact. The [authored live consumer](native-area-pose-landing-checkpoint.md)
supplies both and keeps the native standing-root policy separate from the
numeric candidate. It does not bind retail keys **19/20** or the source
slide, recovery program or input readiness.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_flat_landing --sanitize --opt 0 --jobs 1
python3 -B -m tools.analyze.retail_remote_landing \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-landing.json \
  --landing-probe build/direct/battle_flat_landing
```

`--landing-probe` only adds the numeric comparison; the original
landing receipt is byte-identical.
