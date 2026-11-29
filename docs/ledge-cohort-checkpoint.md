# Eight unscaled ordinary ledge crossings

The [cohort receipt](api-map/gg4e08-ledge-cohort.json) follows
eight archive-loaded normal Borgs across the same unmodified
100-unit drop on `st42`. Seven were not in the
[first natural crossing receipt](natural-ledge-checkpoint.md);
Machine Red repeats as a control. Claw Robot's separate size
comparison is unchanged.

Each actor opens at `(3920, 110, -950)`. The original processed
direction bit and stick byte drive the walk until the actor pass
first crosses the edge. The neutral and analog-only controls
each stay on the upper plane for four completed visits. No
positions after opening, sizes, or action selectors are injected.
All eight retain unit applied size, unchanged HP and credit,
and the exact ordinary class throughout the replay.

| Normal Borg | Observed limit | Crossing visit | First static landing | Idle at lower plane |
| --- | ---: | ---: | ---: | ---: |
| Sasuke (`000A`) | 40 | 15, fall next visit | 31 | 53 |
| Acceleration Ninja (`0004`) | 50 | 15, fall next visit | 30 | 58 |
| Claw Worm (`050D`) | 35 | 139, fall next visit | 174 | 195 |
| Alien Worm (`0501`) | 70 | 79, fall next visit | 108 | 129 |
| Drill Robot (`0401`) | 80 | 23, fall next visit | 45 | 72 |
| Neo G Red (`0629`) | 60 | 16, fall next visit | 31 | 53 |
| Victory Duke (`0621`) | 150 | 9, snap | — | 22 |
| Machine Red (`0600`) | 140 | 11, snap | — | 24 |

The six falling actors keep **Y=110** on the crossing and enter
ordinary fall on the next visit. The first landing sample can
sit above or below the plane; adding its pose clearance gives
**Y=10**. Both high-limit actors snap to **Y=10** during the
crossing. On the next visit their actor pass is still at Y=10,
while the completed world puts them at Y≈109.882 without
ordinary fall or landing. Do not use the completed next visit
as the verdict of the earlier walk step.

The two Worms need a longer approach than the other actors.
Alien Worm briefly raises its grounded root to about **113.127**
on the upper approach, then returns to 110 before crossing.
That excursion is recorded separately, not treated as a new
support rule or as a claim about Worm flight.

The native endpoint comparison uses the three original grids
and the accepted X/Z at each crossing. It selects both of the
same planes and matches all eight actor-pass keep/snap outcomes.
It does not match the source approach, fall, landing or world
correction clocks. There are no new package rows or dynamic
size/support bindings. Other normal classes, particularly the
200-unit candidates with additional archive roles, are not
admitted by analogy.

The [short-ledge follow-up](short-ledge-checkpoint.md) checks
45-, 50-, and 70-unit edges that distinguish named limits from
the native default.

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced byte-identical receipts. The earlier natural and
scaled receipts were unchanged. Python unit discovery:
**1,238 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests native_ground_drop_limit --jobs 1
python3 -B -m tools.analyze.retail_ledge_cohort \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_ground_drop_limit /tmp/opencode/ledge-cohort.json
```
