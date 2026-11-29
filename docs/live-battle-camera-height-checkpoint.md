# Original battle camera during idle and Fly

The [live camera receipt](api-map/gg4e08-live-battle-camera-height.json)
now follows two real camera records through the original battle
scheduler. The two exact normal pairs are Sasuke against Wing
Soldier and Sasuke against Quick Valkyrie, on the unedited `st42`
collision grids. Each pair runs a neutral control and an X Fly
trial through exhaustion and into falling.

The fixture declares two participants and the local selection
before offering their exact archives. `8000685C` publishes the
participant mask and count, `8000BB70` initializes the camera
records, and the original coordinator runs alias selection and
camera activation. The fixture supplies the exact common archive
for the original camera-body allocator. It doesn't inject a
camera position, target or follow mode.

Both cameras return on every visit after the first opening update.
Through the idle and Fly trials they use view mode **4**, actor
camera state **1**, group **0**, and a **bound opponent** with
the lock byte clear. The height lane is the original call
`8000D138 → 8000FC2C`. This is not the previously verified
unbound-target first-follow route, nor an explicit player lock-on.

## What actually moves the view

| Camera owner | Sampled radius | Root Y at Fly visit 126 | Target Y at visit 126 |
| --- | ---: | ---: | ---: |
| Wing Soldier | 550 | 1,207.199 | 1,392.649 |
| Quick Valkyrie | 500 | 1,207.199 | 1,392.649 |

The idle target Y is 210 for both pilots in these layouts.
During Fly they follow the actor upward while the radius stays
constant. Sasuke's camera stays at radius 450 in both layouts.
The actual height lane uses the configured height, entering view
scale, previous height and target Y, current root Y, and pose
offset. Nothing in this checked lane fits the animated body.

The shared portable height helper matches both written float
words **bit for bit across 1,440 updates on 720 scheduled visits**.
The receipt also records the source eye and radius, but does not
claim a portable orbit, pitch/yaw continuation, floor occlusion,
manual lock-on, or projection match. No live native camera changed;
the interim Fly framing fix still applies.

The [next orbit comparison](live-battle-camera-orbit-checkpoint.md)
follows those same records from the projected opponent point to
the intermediate eye, before the original angle handling.

GCC with the O2 source module and Clang ASan/UBSan with the O1
source module produced byte-identical receipts. The earlier
camera-disabled Wing Soldier Fly report regenerated unchanged.
Python unit discovery: **1,343 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_camera_follow,battle_camera_pose --jobs 1
python3 -B -m tools.analyze.retail_live_battle_camera \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/battle_camera_follow /tmp/opencode/live-camera-height.json
```
