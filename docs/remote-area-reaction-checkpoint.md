# Remote key-20 contact direction

The [direction receipt](api-map/gg4e08-remote-area-reaction.json)
joins the three naturally admitted body contacts to the existing
[post-hit trace](remote-post-hit-checkpoint.md). It observes the two
angle calls inside `800300BC` and cuts before the amount calculation.
The original writer’s angle words are already present there. All
**20 controls** run only the angle leaf in discarded copies; they
do not rerun collision, damage, HP writes or movement.

## Root, angle and launch are separate

- Key 20 selects mode **1** and signed table offsets **`0, 32`**.
  The input vector is the recipient object’s root minus the **area
  object’s** root. Changing only the receiving shape centre, the body
  yaw, or the separate credit owner’s position leaves both words
  unchanged. Switching the detached leaf to mode 3 instead reads
  the two shape centres and changes the result.
- Yaw uses `atan2(x,z)`. Pitch uses the negation of
  `atan2(y,x*x+z*z)`, **without a square root**. Raising the recipient
  root changes pitch but not yaw. The two angle results are rounded
  through binary32, scaled to turn units and converted by a signed
  halfword store. The leaf subtracts the signed table offsets in
  steps of 256 **after** conversion. Coincident roots take the
  `(0,0,-1)` fallback and write `7FFF/E000` with this row.
- The later lower-state handler uses the resulting absolute yaw and
  negated pitch to seed travel. It does not use body heading. The
  observed magnitude is **40** and remains a separate input.

| Hit visit | Recipient | Yaw / pitch words | First-root error with fixed 45° outward launch |
| ---: | --- | --- | ---: |
| 2 | Remote | `3F74 / E17A` | 1.449528 |
| 3 | Tau | `8998 / E07A` | 0.467861 |
| 8 | Sasuke | `C026 / E01B` | 0.103544 |

The error column uses the same original roots for both calculations.
It accounts for the launch-angle difference in the [live authored
witness](native-terminal-sequence-checkpoint.md), not later motion or
any difference in the native release coordinates.

## Portable comparison and limits

The shared [airborne helper](../engine/gameplay/battle_airborne_reaction.hpp)
can now calculate the absolute angle words and seed an upward launch
from supplied roots, signed offsets and magnitude. It matches all
**23** observed angle pairs and all **three** first airborne roots
bit-for-bit, without importing source angles, axes or velocities.
The angle-to-flight step refuses horizontal, vertical and downward
pitch. The helper uses host trig: this comparison does not qualify
arbitrary angles, air movement beyond the earlier supplied-axis
receipt, or original landing.

This comparison changed no live policy. The later
[authored origin reaction](native-area-origin-reaction-checkpoint.md)
opts an individual area into the helper without changing default
flight, direct-hit presentation, receiver publication or HP writes.
Time’s key 19 has the same three **static** operands at its own
row; it was not executed here. Neither retail key is bound.

The O1/O2 source modules reproduced the same receipt. The portable
angle comparison passed under Clang ASan/UBSan and GCC `-O2`; the
earlier post-hit receipt and 141 supplied-axis steps reproduced
unchanged. The native placement regression and installed terminal
smoke passed. Python: **1,212 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_airborne_reaction --jobs 1
python3 -B -m tools.analyze.retail_remote_area_reaction \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-area-reaction.json \
  --angle-probe build/direct/battle_airborne_reaction
```
