# Remote B release: separate heading from sample time

The [launch basis receipt](api-map/gg4e08-remote-launch-basis.json)
follows the two paid B presses from the
[loaded Remote area geometry](remote-area-geometry-checkpoint.md).
It compares the original initializer to the real installed native
marker, then varies the sampled heading basis and idle frame
independently. The retained runs do not change.

## Heading

Both original markers see actor yaw `0000` and a published actor base
pointing along world **+Z**. With the same declared starting roots,
the installed native battle starts Remote facing its opponent along
**−X** and keeps that heading in this neutral input sequence.
Consequently, the same signed bone-local launch operands produce
original travel along **−X / +X**, but native travel approximately
along **−Z / +Z**.

The original controls change only the initializer's inputs in
discarded copies:

- Turning both already-published sample matrices by −90° about the
  actor root rotates the launch point and direction accordingly.
- Changing only the actor yaw word *after* matrix publication leaves
  both output words unchanged. The initializer consumes the matrices,
  not a second heading decision.
- Supplying the previous completed matrices shifts the point by
  **0.137 / 0.125** units without changing direction. This isolates a
  sample-time difference in the same heading.

The independent native test uses the installed idle clip and shared
pose and launch helpers. Its baseline reproduces both actual
authorized native markers bit-for-bit. Rotating only the sampled
body basis to +Z reduces the remaining direction-vector distance
to about **6 × 10⁻⁸** on both launches.

## Phase

The original published cursor advances **126 → 127** and **131 → 132**
on the two press visits. The native paid markers sample idle frames
**2** and **7**. Sampling the immediately preceding native frames
changes the point slightly and leaves the direction unchanged.

The installed idle clip has end sample **116**. Passing the original
cursor scalars through the current **117-sample** native modulo
selects frames **10 / 15**. An explicitly end-excluding comparison
uses period **116** instead and selects **11 / 16**. These are
discarded samples of the same installed clip, not a runtime change.

| Installed comparison | First point error | Second point error |
| --- | ---: | ---: |
| Actual paid marker | 56.787140 | 65.749241 |
| Source-aligned heading only | 0.893502 | 1.144695 |
| Aligned heading, source cursor, current modulo | 0.126388 | 0.114264 |
| Aligned heading, source cursor, end-excluding comparison | **0.009934** | **0.013107** |

The last comparison agrees in X and within one binary32 step in Z;
nearly all remaining error is vertical. This does **not** prove the
original loop rule or explain the vertical remainder. Follow the
original idle sample through its wrap and isolate the remaining
translation before proposing a shared phase policy. Keep any initial
heading choice separate from aim and camera control.

No gameplay, extracted package, or original receiver binding changed.
Keys **19/20** remain unbound. The receipt reproduced across
O0/O1/O2 recomp modules and ASan/UBSan fixtures. The preceding
receiver-binding receipt reproduced byte-for-byte. Both installed
B controls and the swept-flight smoke passed. Python:
**1,176 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).
Use the same unchanged packages as the
[receiver binding checkpoint](remote-receiver-binding-checkpoint.md#reproduce).

```sh
python3 -B tools/build_native.py --tests bomber_placement_launch --sanitize --opt 0 --jobs 1
python3 -B -m tools.analyze.retail_remote_launch_basis \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/bomber_placement_launch /path/to/borgs local/content/native-battle-mvp-v1 \
  /tmp/opencode/gg4e08-remote-launch-basis.json
```
