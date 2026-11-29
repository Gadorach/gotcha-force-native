# Original mode-4 camera orbit

The [orbit receipt](api-map/gg4e08-live-battle-camera-orbit.json)
extends the [live height comparison](live-battle-camera-height-checkpoint.md)
for Sasuke against Wing Soldier and Sasuke against Quick Valkyrie.
The same idle and Fly trials run with the same original camera
owners, bound opponent, group 0, and lock byte clear.

The fixture reads the camera **after** `8000FE60` projects the
opponent and **before** `800101C8` adjusts the angles. Between those
calls, the sampled part of `8000D11C`:

1. Makes a ray away from the projected opponent and scales it to
   the entering camera radius.
2. Moves the prior orbit point one quarter of the way toward that
   placement.
3. Places the eye at the entering radius along the updated ray
   from the anchor.

All sampled visits stayed in the ordinary bound-target branch,
with neither special steering bit in mask `00100020` set and
radius no greater than 1,000. The entering radius was 450 for
Sasuke, 550 for Wing Soldier, and 500 for Quick Valkyrie during
both idle and Fly. These are actor-camera values, not animated
wing extents.

The portable helper matches **8,640 components across 1,440
pre-angle updates**, with a maximum error of **0.00048828125
source units**. The captured intermediate eye is not interchangeable
with the final published eye. The projected opponent point is an
observed input, not a recovered `FE60` implementation. Higher-radius
blend weights, special steering, angle and floor corrections, and
manual lock-on remain separate. No live native camera changed.

The [later pivot comparison](live-battle-camera-pivot-checkpoint.md)
matches how the original derives that opponent point and feeds the
portable result into the orbit, up to the same pre-angle boundary.

GCC with the O2 source module and Clang ASan/UBSan with the O1
source module produced byte-identical receipts. Removing only the
new orbit observations reproduces both earlier live height reports
byte for byte.
Python unit discovery: **1,346 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_camera_follow,battle_camera_pose --jobs 1
python3 -B -m tools.analyze.retail_live_battle_camera_orbit \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/battle_camera_follow /tmp/opencode/live-camera-orbit.json
```
