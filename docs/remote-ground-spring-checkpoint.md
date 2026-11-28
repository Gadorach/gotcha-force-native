# Remote's grounded pose spring and leg boundary

The [ground-spring receipt](api-map/gg4e08-remote-ground-spring.json)
joins both paid Remote B visits to the original first-world matrices,
static floor queries, and grounded second-world matrices. The complete
publisher and the paid initializer agree on all 20 final matrices.
The earlier [idle receipt](remote-idle-pose-checkpoint.md) isolated the
height change; this check identifies its inputs and what it does not explain.

## The smaller foot lift wins

The qualified normal Remote inlet has scale **1**, a flat floor at **0**,
and a foot clearance of **15.86** (binary32 `417DC28F`). Logical joints
**16** and **19** each supply a first-world foot. Their candidate lift is
`floor + clearance − foot Y`. The handler chooses the smaller accepted
lift, not the mean or the larger one.

At both paid visits, keeping only foot 16 reproduces the live result.
Keeping only foot 19 changes it. Disabling both queries still carries
three quarters of the prior velocity into the pose. Clearing just the
prior velocity leaves the foot contribution. All ten paired control
outcomes match the shared scalar kernel bit-for-bit.

For this mode the binary32 order is: normalize the chosen lift by actor
scale; compute `fma(3, prior_velocity, normalized_lift)`; multiply by
`0.25`; add that velocity to the **current** first-world bone-one Y
adjustment. Prior **velocity** carries across poses, not the previous
pose's full adjustment. This does not change the gameplay root, floor
contact, or support selection.

## Installed pose comparison

The installed probe uses the shared pose composer and spring kernel with
the measured flat-floor operands. It starts its velocity at zero, without
borrowing any original state. After one **116-sample** warmup loop, **78
of 124** aligned bone-one heights are bit-exact; the maximum height
error is **0.000015259** units. A cold start is distinct.

| Projection at aligned native marker | Cold point error | After one idle period |
| --- | ---: | ---: |
| 2, clip frame 11 | 0.006179885 | 0.000030518 |
| 7, clip frame 16 | 0.001480417 | 0.000034120 |

These are diagnostic projections through the same split pose query,
not new outputs from the engine's paid markers. The actual markers
still match the [opening-pose control](native-opening-pose-checkpoint.md).
The original startup velocity and non-neutral pose behavior are not
qualified by the warmup.

## Why this is not a receiver fix

A discarded original fork applies only the new Y adjustment and
rebuilds the pose. It reproduces bones **0–13** exactly at both paid
visits. The full grounded pass also changes the bases of **14–19**;
translation alone cannot reproduce them. In particular, Remote's
receiver capsules **4** and **5** select bones **15** and **18**.
Using those exact descriptors with the spring-only matrices leaves
endpoint errors up to approximately **0.0992** units in this layout.
These are endpoint projections, not newly observed pair hits.
The later [leg-pose checkpoint](remote-leg-pose-checkpoint.md) qualifies
the two-bone and foot-basis computation on the same paid poses.

No package defaults, installed assets, runtime release behavior, or
retail keys **19/20** changed. Qualify current leg composition and
receiver publication separately before attempting terminal overlap
and damage admission.

Both receipts reproduced byte-for-byte, including the new replay with
the ASan/UBSan fixture wrapper. Native ground-world and installed marker
checks passed at GCC O2 and Clang O0 with ASan/UBSan. The installed Time
and Remote B controls and the headless opening-pose smoke also passed.
Python: **1,182 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).
Use the same installed normal Sasuke, Remote and Tau inputs as the
launch-basis and idle checkpoints.

```sh
python3 -B tools/build_native.py \
  --tests battle_ground_world,battle_grounded_world,battle_actor_look_tail,bomber_placement_launch \
  --sanitize --opt 0 --jobs 1
python3 -B -m tools.analyze.retail_remote_ground_spring \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/bomber_placement_launch /path/to/borgs local/content/native-battle-mvp-v1 \
  /tmp/opencode/gg4e08-remote-ground-spring.json
```
