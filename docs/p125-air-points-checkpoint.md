# Normal p125 air points and landing reset

The [p125 air-point receipt](api-map/gg4e08-p125-air-points.json)
checks normal Angel Nurse, Angel Rescue and Nao. Each opens on
the original `st42` grids with a three-point limit and a full
meter. This compares the same three normal models as the
[short-ledge checkpoint](ledge-p125-checkpoint.md).

The bounded probes start from the loaded actor, then declare
the current state and the pulse or flick under test. All three
match the earlier [Sasuke point edges](sasuke-air-points-checkpoint.md):

- Takeoff requests do not spend a point. Ascent entry and an
  accepted airborne relaunch entry each spend one. Ordinary
  fall has a readiness gate; the tested active-dash path does not.
- A buffered air dash can start at the jump cap. Wind-up sets
  a zero used count to one and leaves a nonzero count alone.
- Landing entry clears the airborne cache before the following
  grounded resource visit resets used points.

The separate scheduled jump runs without a seeded count or
meter. Holding jump for 18 visits produces a spend on **13**,
fall on **23**, and pose-adjusted floor contact on **77**.
On **78**, landing clears the airborne cache but leaves one
point used. On **79**, the next grounded visit clears it.
All three return to idle on **95**. The meter stays full in
this particular trace; it is not a refill-rate comparison.
Every reported branch cut and scheduled sample matches
across the three models after their identity headers.

## Native opt-in

`--p125-air-points-test` replaces the authored combined
budget only on these three exact normal packages. It adds
the existing separate three-point count, dash seed-if-zero,
and next-grounded-update reset. The extractor checks the
normal member and actor record, current authored count,
and pinned proof. It does not alter the default roster,
native jump heights, air-dash chaining, or pose clocks.

The six installed gameplay profiles (baseline and opt-in
for each Borg) were parsed and run in the native scheduler
from local copies, not from a fresh roster extraction. The
first three jumps spend once in both versions and a fourth is
refused. At the cap, the authored combined budget refuses
dash; the opt-in allows it without another jump point.
The opt-in preserves the count at touchdown and resets it
on the next grounded update. This is point-accounting
agreement, not a match of the original input or timing.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts on **201** bounded
cuts and **324** returning world visits. The previous Sasuke
receipt regenerated unchanged.
Python unit discovery: **1,315 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests native_air_point_policy --jobs 1
python3 -B -m tools.analyze.retail_p125_air \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_air_point_policy /tmp/opencode/p125-air-points.json

python3 -B -m tests.host.p125_air_points_smoke \
  build/direct/native_air_point_policy /path/to/baseline/borgs /path/to/opt-in/borgs
```
