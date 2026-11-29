# Live type-4 Dragon flight meter

The [receipt](api-map/gg4e08-live-dragon-air.json) covers six exact
normal Dragons on relocated original `st42` collision grids.
Flame, Plasma and Blizzard select `p060`; Fire, Thunder and Ice
select `p061`. All six open as movement type 4, resource policy 1.
The fixture waits 64 neutral world visits for the opening
landing to finish. It gives no substitute meter or pose state.

| Input after the opening | Original result across all six |
| --- | --- |
| Grounded directional flick | Walk and stop; no ground dash or meter charge. |
| Held jump, then release | Selector 4 requests takeoff on visit 1. Ascent spends 100 on 52, then 25 each active visit through 110. Release enters fall on 111. |
| Held jump, then airborne flick | The flick requests wind-up on 56 without a debit. Handoff spends 200 on 88, then active dash spends 15 per visit through 119. Recovery starts on 120. |

The shared charge helper was observed at the actual calls, with the
actor, cost index, caller, and unit rate checked. The live resource
and phase reports match across the six. Their trajectories do not:
for example, at release in the straight-jump trial the `p060` root
is at Y=732 and the `p061` root at Y=371.

## Contact, landing, and refill are separate

| Trial | Floor contact | Airborne cache clears | First refill |
| --- | ---: | ---: | ---: |
| Straight jump and fall | 194 | 195 | 196: 8,450 → 10,000 |
| Air dash and recovery | 151 | 152 | 153: 9,160 → 10,000 |

The plain fall also publishes two **Dragon-owned attack shapes**
from visit 141 through floor contact. They leave on the landing
entry. The air-dash recovery does not publish those shapes in this
layout. Neither actor takes damage, so this is publication evidence,
not a move hitbox, HP, or reaction binding. Both flight trials still
report the landing selector at the 260-visit cutoff, with full
meter and the cache cleared. No later return to idle is claimed.
The [separate contact checkpoint](live-dragon-fall-checkpoint.md)
uses two closer layouts to identify which wing hits and how much HP is
removed.

The shared portable resource helpers match **4,680** returning
visits and **570** actual charge calls, including refill before
movement and the published tail. The jump-count byte stays zero
through these trials. The archived `09F = 5` field is not evidence
for porting the p125 jump-point policy to this movement type.

The [earlier Flame Dragon work](borg-controller-audit.md#flame-dragon-type-4-takeoff-and-airborne-dash)
was a detached comparison. This extends its resource evidence to
real scheduled input for six exact normal actors. It does not
implement native type-4 locomotion, floor damage, or a new
meter binding. No runtime or package defaults changed.

The [second cohort](dragon-air-cohort-checkpoint.md) covers the other
six normal type-4 actors, with different dash handoff timing and
two different archived cost vectors.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. The previous p125
air-point receipt regenerated unchanged.
Python unit discovery: **1,318 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_dragon_air_meter,normal_flame_dragon_movement --jobs 1
python3 -B -m tools.analyze.retail_live_dragon_air \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_dragon_air_meter /tmp/opencode/live-dragon-air.json
```
