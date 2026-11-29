# Remote terminal look inlets: target point and cache reset

The [look-inlet receipt](api-map/gg4e08-remote-look-inlets.json)
extends the [carry trace](remote-look-carry-checkpoint.md). It keeps
the earlier 57 ordinary publishers, three late publishers and their
completed cache values unchanged.

## The target is already prepared before the pose

The coordinator runs `8002945C → 8006AE60` before the actor pose
publishers. In all **57** observed ordinary visits, mode **1** prepares
the target tuple: `+0x504` is the selected shape, `+0x508` is the target
actor, and `+0x50C` is a copy of the selected shape's centre from the
**previous completed publication**. The mode-1 callback is `8006BA60`.
Sasuke uses Tau's descriptor **2**; Remote and Tau both use Sasuke's
descriptor **7**. Using the target actor's current root instead is not
an equivalent inlet: the largest measured substitution moves the
target by **107.94 units**.

The ordinary look tail receives that tuple without changing the
published matrices. On the three hit visits the late publisher
receives the **same prepared target**; it does not select a new point
from the post-hit pose. These are observed target selections, not a
reimplementation of the original target search or mode switching.

## The reset is earlier than the late look tail

The ordinary accepted-hit path reaches
`8005C290 → 8005C694 → 8005C15C`. The latter is the scoped reset leaf.
Its class-list loop uses the ordinary configured slots **12, 2, 7, 11**
and writes each slot's Z, Y and X halfwords to zero. It separately clears
logical joint **1** and the three `+0x1D64` look words. These are
distinct from the late look tail's own pre-aim XY reset.

The **12** discarded reset comparisons seed distinct nonzero angle
words without rerunning pair admission. Calling `8005C080` alone
does not clear the cache. With `+0x661 = 10`, `8005C15C` bypasses
the angle clears. Putting the `FF` terminator at the head of the
list leaves only the fixed joint-1 and `+0x1D64` clears. These controls
keep the root, target, HP, hit token and sampled locals unchanged.

## Portable comparison

The detached probe supplies the two **already composed** source
matrices for joints 3 and 12, the prepared target point, row limits,
and the pre-publication cache. The shared native look-tail helper
derives its own inverse, local direction, quantized angles and next
cache; it does not receive the original arctangent outputs or
retrofit the current matrices.

It matches all **38 aimed angle sets** and **63 completed cache
pairs** exactly, including the three late writers and the blocked,
missing-target, and skip controls. The largest local target-vector
error is **0.000126 units**. These are supplied-input comparisons,
not a continuous native target or cache replay.

This checkpoint adds no live target producer or cache owner. The later
[authored native look cache](native-pose-look-cache-checkpoint.md) reuses
the helper without binding default packages or retail keys **19/20**.

The O1/O2 source modules and the Clang ASan/UBSan and GCC `-O2`
probes produced the same receipt. The prior carry receipt reproduced
byte-for-byte. Python: **1,218 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_actor_look_tail --jobs 1
python3 -B -m tools.analyze.retail_remote_look_inlets \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-look-inlets.json \
  --look-probe build/direct/battle_actor_look_tail
```
