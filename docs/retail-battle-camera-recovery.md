# Original battle camera recovery

The [normal camera operand census](api-map/gg4e08-normal-camera-operands.json)
joins all **206 normal actors** to the spec record selected by their
installer. The camera reads actor fields, not the rendered mesh bounds:
the loaded actor copies 14 float operands from spec `+B8` to actor `+88C`
starting at `8005677C`. There are **42 distinct operand rows**. Six normals
use a nonzero selected spec record, so reading just the first record would
give the wrong ownership on those actors.

| Normal actor | Ordinary target height | Minimum distance | Maximum distance |
| --- | ---: | ---: | ---: |
| Sasuke | 160 | 450 | 550 |
| Flame Dragon | 900 | 2,200 | 2,600 |
| G-Red | 180 | 500 | 600 |
| Wing Soldier | 200 | 550 | 700 |
| Quick Valkyrie | 200 | 500 | 600 |

These are pre-scale source inputs, not measured on-screen ranges.
`8000C660` uses the height and maximum distance in the first camera
pose. The ordinary group-0 follow path `8000CDC0 → 8000FC2C` uses
the same height and the min/max distance pair, along with the actor's
current root, pose offset, and scale. In this branch wing span is not
an input to the fit.

## Keep the live controller separate

The [existing first-follow comparison](battle-scene-mvp.md#first-spawn-world-camera-follow)
matches the first unbound-target update and source floor probe.
`8000C918` dispatches on actor `+3F1`; the table contains six entries
at `802C3894`. The first-follow proof does not qualify the other
states or continuous lock-on, later target switches, or projection.

A private read-only diagnostic attached to the existing Wing Soldier and
Quick Valkyrie idle and Fly replays. In both, the original camera owner
mask (`scene+15DB`) stayed zero; no `8000C918` call ran, and the twelve
camera records were inactive. Those movement receipts cannot tell us
how the camera behaved in an original match. The
[camera-enabled replay](live-battle-camera-height-checkpoint.md)
now runs `8000685C` and `8000BB70` before the normal actor offers
and lets `8000BDA4` activate the real camera records. It compares
continuous height smoothing with a bound opponent and no manual
lock, not the entire orbit or renderer.
The [low-radius orbit comparison](live-battle-camera-orbit-checkpoint.md)
then matches the intermediate eye from the observed projected opponent
point. The [joined pivot comparison](live-battle-camera-pivot-checkpoint.md)
now matches the ordinary opponent projection from the previous view
and feeds that result through the same orbit. The later clamps remain
separate.

The [native Fly framing fix](native-type2-fly-checkpoint.md) is interim:
it stops the proved wing-driven zoom without changing collision,
targeting, or the movement basis. The original camera is not yet
bound in the live Battle Test.

```sh
python3 -B -m tools.analyze.retail_battle_camera_operands \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /tmp/opencode/normal-camera-operands.json
```
