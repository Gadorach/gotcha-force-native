# Live look comparison at the warmed Remote cuts

The [live look receipt](api-map/gg4e08-native-remote-look-cuts.json)
joins the installed Remote terminal sequence to the original warmed
cuts at relative visits **2, 3, 8 and 19**. It samples **12 pre-pair
poses** from the actual receiving queries and **three late poses**
from the completed view after hits. No source pose, target or cache
is fed to the running native round.

## What matches and where it diverges

- The native and source choose the same target seats and make the
  same prefix-damping decisions at all **57** observed actor visits.
  The target points are not always identical: the largest gap on
  the four cuts is **1.922447 units**.
- On visit **2**, all three ordinary driven angle pairs match.
  Remote's joint-12 translation differs by only **0.000035 units**,
  and its basis by less than **0.0000002** per element. The native
  late publisher also writes the same Remote cache pair as the
  original on that hit. The actual joint-12 receiver centre matches
  within **0.000069 units**, versus **3.438271** without look.
- Actor roots match on all **15** cuts. Body yaw does not: by visit
  19 Remote differs by **4,369 binary-angle units** and its applied
  cache differs by up to **9,834 units** on one axis. Substituting
  only source cache angles on the discarded native no-look basis
  leaves a **0.407179** matrix-element residual. Removing the two
  measured body yaws as well reduces that basis residual below
  **0.0000003**. This does not remove all translation differences:
  Tau, for example, retains a **0.310517-unit** relative joint-12
  translation gap on visit 8. By visit 19 Remote's actual driven
  receiver differs by **9.664048 units**; enabling look is not an
  across-the-board pose match.

## Detached tail controls

The replay uses the real sampled matrices and native target/angle
inputs. Those inputs reproduce all **12 committed** native tail
outputs exactly. The three pre-pair poses on their actor's hit visit
have only a detached ordinary-tail result: the live round writes the
late tail instead.

Each control replaces one inlet without rebuilding the sampled
matrix or rerunning pair admission:

| Source operand substituted | Changed XY outputs out of 15 | Changed heading gate |
| --- | ---: | ---: |
| Target point | 1 | 0 |
| Body yaw at the tail gate | 1 | 1 |
| Reference and driven matrices | 6 | 0 |
| Entering cache words | 4 | 0 |
| Tail reset bit `0x01000000` | 5 | 0 |

The recurring **tail** reset is distinct from the accepted-hit
**pose** reset. For Remote on visit 3, the native and source use
the same applied XY and target point. The native tail writes
`035D/F72E`; supplying just the observed tail-reset bit changes
that to `01A3/FBE4`, close to the original `01A6/FBD3`. This
control does not retroactively clear the world matrix. The bit's
full lifetime and the source body-yaw update are not qualified here.
The [lifetime follow-up](remote-look-lifetime-checkpoint.md) joins
the bit's clear to recovery-program completion rather than landing.
The [source body-heading follow-up](remote-body-heading-checkpoint.md)
qualifies the separate body-turn arithmetic on the observed rates.

The live run retains the earlier paid points, narrow masks, HP,
credit and 141 above-floor position matches. Runtime policy, default
packages and retail keys **19/20** are unchanged.

The O1/O2 source modules and Clang ASan/UBSan and GCC `-O2` native
probes produced the same receipt. The earlier detached look receipt
was unchanged, and the installed terminal smoke passed. Python:
**1,221 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_actor_look_tail,bomber_placement_launch --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_look_cut_comparison.py \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/bomber_placement_launch build/direct/battle_actor_look_tail \
  "$GF_BORG_ROOT" "$GF_STAGE_ART" /tmp/opencode/gg4e08-native-remote-look-cuts.json
```
