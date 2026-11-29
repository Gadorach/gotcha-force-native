# Short ledges that distinguish the native default

The [threshold receipt](api-map/gg4e08-ledge-thresholds.json)
tests ordinary, unit-scale walks on two original stages. It
uses all three unmodified collision grids per stage. The
geometric face pairs identify the approach; the replay
independently queries the floor at each **accepted** endpoint.
Each neutral and analog-only control stays at its declared
starting slot for four returning world visits.

| Stage and drop | Normal Borg | Limit | Crossing | Default 45-unit verdict |
| --- | --- | ---: | --- | --- |
| `st03`, 50 → 5 | Sasuke (`000A`) | 40 | Visit 20: keep Y, then fall | Snap |
| `st03`, 50 → 5 | Acceleration Ninja (`0004`) | 50 | Visit 20: snap | Snap |
| `st03`, 50 → 0 | Sasuke (`000A`) | 40 | Visit 13: keep Y, then fall | Fall |
| `st03`, 50 → 0 | Acceleration Ninja (`0004`) | 50 | Visit 13: snap at equality | Fall |
| `st01`, 70 → 0 | Neo G Red (`0629`) | 60 | Visit 14: keep Y, then fall | Fall |
| `st01`, 70 → 0 | Alien Worm (`0501`) | 70 | Visit 71: snap at equality | Fall |

The native comparison uses those six endpoint pairs and checks
both the observed limit and the unmodified default. All six
observed-limit decisions match; **three** differ from default.
At **45** exactly, the default snaps. At **50** and **70** exactly,
the matching authored limits also snap: only a strictly larger
drop causes departure.

The actor pass and completed world still differ. On the visit
after an accepted snap, Acceleration Ninja's actor pass stays at
Y=5 or Y=0; the completed world raises it to about 42.215 or 44.641,
respectively. Alien Worm's next actor pass is at Y=0 while its
next completed world reaches about 69.995. These later corrections
do not change what the walk step decided.

This qualifies three named operands for an [installed opt-in](installed-short-ledge-checkpoint.md)
rather than promoting a roster-wide coefficient table. Nearby geometric
paths can encounter another floor or a stage correction. No
package defaults, movement paces, world corrections, or dynamic
size/support bindings changed.

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced byte-identical receipts. The earlier cohort and
scaled ledge receipts were unchanged. Python unit discovery:
**1,241 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests native_ground_drop_limit --jobs 1
python3 -B -m tools.analyze.retail_ledge_thresholds \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_ground_drop_limit /tmp/opencode/ledge-thresholds.json
```
