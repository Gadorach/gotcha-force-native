# Original opponent projection and joined camera orbit

The [pivot receipt](api-map/gg4e08-live-battle-camera-pivot.json)
extends the original mode-4 camera tests for Sasuke against Wing
Soldier and Sasuke against Quick Valkyrie. These are the same two
idle and Fly pairs, with real returning camera owners, a bound
opponent, and the lock byte clear.

The unrolled `8000FE60` path takes the opponent point from actor
`+50C` and uses the **previous** view matrix at `+394`. It projects
the point to the camera-space plane at −0.2. It keeps the horizontal
coordinate and subtracts the nearest vertical band edge if the
point is outside the band; inside the band, the vertical correction
is zero. The active view then transforms that correction back to
world space at a depth of `−2 × radius`, producing the point at
view `+324` used by the orbit step.

Both the ground and airborne band reads use 0.02–0.045 in these
layouts. Idle needs no vertical correction. The Fly trials reach
all three outcomes: below, inside, and above the band. This verifies
the correction and its previous-view dependency, not a new camera
fit against the animated body.

The portable path matches **1,440 original updates**. It also feeds
its computed world point into the existing [mode-4 orbit helper](live-battle-camera-orbit-checkpoint.md),
rather than passing the observed original pivot to that helper.

| Compared output | Maximum component error |
| --- | ---: |
| Camera-space correction | 0.0000000112 |
| World-space pivot | 0.0009765625 |
| Joined orbit and eye before angle handling | 0.00048828125 |

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced byte-identical receipts. Removing only the new
pivot rows reproduces the prior orbit reports byte for byte.
Python unit discovery: **1,349 passed, 146 skipped**.

This is not yet the final camera. Later angle and floor corrections,
higher-radius motion, rolled views, manual lock-on and display
projection remain separate. The live Battle Test camera is unchanged.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_camera_follow,battle_camera_pose --jobs 1
python3 -B -m tools.analyze.retail_live_battle_camera_pivot \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/battle_camera_follow /tmp/opencode/live-camera-pivot.json
```
