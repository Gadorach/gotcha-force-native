# Tau's idle translation scale

The [Tau idle receipt](api-map/gg4e08-tau-idle-pose.json) explains the
local-Y difference in the [terminal-pose comparison](remote-terminal-pose-checkpoint.md).
The installed motion bank is byte-identical to the source AFS role.
The difference is not a different clip or a constant Y offset.

## The source uses scale slot 1

The initializer at `8004BB14` divides the class value at `+0x68` by
four values at `+0x58..+0x64`, storing the binary32 ratios at
`actor+0x1DD4..+0x1DE0`. For normal Tau's selected idle lane,
slot **1** is `94.59 / 102.48`, or **`3F6C4A56`**
(approximately **0.92300928**). The joint-one sampler at `8004ACDC`
applies the selected factor to the local **X, Y, and Z** translation.
The original data has separate scale slots; the idle selection does
not establish which one other programs use.

On visits **2 and 3** from the first X, two discarded runs change
only the selected scale to **1** and stop after the publisher and
before hit admission. Both recover the unscaled joint-one sample:

| Visit | Resolved frame | Largest difference from installed raw XYZ |
| --- | ---: | ---: |
| 2 | 25 | 0.000000022 units |
| 3 | 26 | Bit-identical |

Multiplying each source unity sample by the live factor reproduces
all three original local words exactly. No other joint translation,
rotation or scale changes in either fork. The gameplay root and HP
also stay unchanged. The later retained post-hit sample is the
already scaled visit-3 local pose, not a fresh sample to rescale.

## Neutral cycle

In a separate copy with both paid parents present but no X, **125**
snapshots cover a full idle cycle and its repeated samples. The
resolved frame wraps **119 → 0** while the source cursor continues
increasing. Local pose digests repeat after **120** visits. The
probe compares the installed clip at those resolved frames; it does
not assume the current native idle clock already wraps that way.

| Projection over the observed frames | Maximum local XYZ error |
| --- | ---: |
| Installed sample, unscaled | 7.260224387 units |
| Exact selected factor on all three axes | **0.000007630 units** |
| Factor rounded to 92% | 0.283775965 units |
| Exact factor on Y only | 0.062563194 units |

This qualifies the source operand and the sampled idle curve,
not a whole-rig translation change or a generalized retargeting
rule. No runtime policy, package, or retail key **19/20** changed.
The [authored idle-joint scale](native-idle-joint-scale-checkpoint.md)
now supplies that scoped factor to the shared sampler. It uses an
explicit playback window and does not rescale retained local poses.

The O1/O2 source modules and ASan/UBSan reproduced the same receipt.
The earlier terminal-pose receipt reproduced byte-for-byte.
Python: **1,209 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests tau_idle_pose --jobs 1
python3 -B -m tools.analyze.retail_tau_idle_pose \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/tau_idle_pose "$GF_BORG_ROOT" \
  /tmp/opencode/gg4e08-tau-idle-pose.json
```
