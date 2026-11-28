# Remote's neutral idle loop and launch height

The [idle pose receipt](api-map/gg4e08-remote-idle-pose.json) follows a
neutral continuation of the same loaded Remote, Sasuke and Tau scene,
then replays the two actual paid B visits from the
[launch basis checkpoint](remote-launch-basis-checkpoint.md). It
separates the sampled local pose from the later grounded adjustment.

## One neutral period is 116 visits

The scene returns from **123** neutral coordinator visits. Remote's
raw cursor advances from **126** to **249** and never resets at the
sample seam. The observations include the opening pose and all
20 local quaternions, translations and scales in each pose digest.

- All **8** overlapping observations repeat at a distance of **116**,
  including the sampled world translations. None repeat at **117**.
- At cursors **230, 231, 232, 233**, the local bone-1 Y samples match
  installed clip frames **114, 115, 0, 1**. The installed end sample
  **116** duplicates frame 0 in that lane.
- Across all **124** observations, the end-excluding comparison of
  bone-1 local Y gives **80** exact words, **43** one-ULP differences,
  and **1** two-ULP difference. The corresponding 117-sample
  comparison has no exact Y matches in this window.

This establishes the **observed neutral, unit-rate period** and
its wrap for this clip/layout. It does not change the native clock,
qualify other clips or rates, or identify a universal original
animation update rule.

## What lowers the paid launch point

At both authorizations the original publisher runs first-world
composition, selects ground table slot **0** (`80046F08`) through
`80046E7C`, then runs second-world composition and the look pass.
Replaying those exact stages agrees bit-for-bit with the full
publisher and the initializer's consumed matrices. The installed
local sample and the original first-pass bone-1 Y agree at both
paid cursors. The difference is introduced **after** local sampling:

1. The grounded pass adds its Y velocity at `+0x1D60` into the
   bone-1 translation adjustment at `+0x1D58`.
2. Second-world composition uses the changed adjustment in the
   launch bone's world translation. The look pass does not change
   either selected matrix in this inlet.
3. In a discarded fork, restoring only the first-pass Y adjustment
   before second-world composition restores the earlier height.
   The same authorized initializer then takes the substituted
   matrices. X, Z, direction, stock and the selected point slot
   do not change.

| B press | Source cursor → clip frame | Original grounded launch Y delta | Point difference after restoring first-pass Y, compared with aligned native sample |
| --- | --- | ---: | ---: |
| First | 127 → 11 | −0.009933472 | 0.000030518 |
| Second | 132 → 16 | −0.013092041 | 0.000034120 |

The restoration is a causal control, **not** a proposed correction:
the original retained release keeps its grounded result. Neither
a new idle loop alone nor a fixed offset on B reproduces that pose
pass in other scenes.

This replay made no gameplay, package, receiver sampling, or key
**19/20** binding change. The later [native opening pose opt-in](native-opening-pose-checkpoint.md)
qualifies heading and phase at the paid marker without adding this
grounded pose adjustment. Keep current receiver geometry and accepted
damage separate from both.
The [ground-spring checkpoint](remote-ground-spring-checkpoint.md)
identifies the foot lifts and prior velocity, and shows which receiver
bases the adjustment alone cannot match.

The receipt reproduces across O0/O1/O2 and the ASan/UBSan test
fixtures. The previous launch-basis receipt reproduced byte-for-byte.
Both installed B controls and the swept-flight smoke passed.
Python: **1,179 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate),
using the same normal installed packages as the launch-basis check.

```sh
python3 -B tools/build_native.py --tests bomber_placement_launch --sanitize --opt 0 --jobs 1
python3 -B -m tools.analyze.retail_remote_idle_pose \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/bomber_placement_launch /path/to/borgs local/content/native-battle-mvp-v1 \
  /tmp/opencode/gg4e08-remote-idle-pose.json
```
