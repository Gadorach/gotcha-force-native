# Normal type-2 X Fly

The [receipt](api-map/gg4e08-type2-fly-cohort.json) verifies X Fly on
all **19 normal Wing and Valkyrie Borgs**. The original normal
profiles have no ordinary or charged X action row. In these scheduled
trials, fresh X instead selects movement state 32 from idle, ascent,
or glide. Each route includes a matching no-X control. A separate
grounded route presses X again after Fly is active.

| Fly event | Observed behavior |
| --- | --- |
| Fresh X | Selects 32 and sets the airborne and refill-inhibit bits; no meter charge on that visit. |
| Handoff, four visits later | Charges 450 and selects 33. |
| Active Fly | Charges 80 per visit. Releasing X does not exit. The air count does not change. |
| Empty exit | The last active visit clamps the meter to zero. The following visit selects recovery 34 without another charge. |
| Fresh X during active Fly | The second press on visit 30 selects recovery without charging that visit. The meter stays at 7,630. |

Refill stays inhibited through recovery and the transition to ordinary
fall. The first refill is two visits after the fall selector appears.
After exhaustion, all 19 refill to full in five visits while still
airborne. The early exit usually refills in the air in two visits.
Beam Wing Blue and Red are the exception in that layout: they contact
the floor first, and the first refill occurs on landing entry. The
gate still sees the old airborne bit on that visit; it follows the
inhibit bit, not the floor or airborne state.

In all four Fly trials, Beam Wing Blue and Red (`p137`) publish three
actor-owned attack shapes on the first active debit and remove them
on recovery selection. The other 17 do not publish an attack shape
on these routes. Neither actor loses HP. This establishes publication
and removal, not Beam Wing damage, contact, or hit history.

The shared portable resource helpers match **58,520 scheduled
visits and 7,372 debit calls** using the original sampled recovery
flags, cost indices, rates, and before/after states. No meter or
selector is seeded into the world visits. No native Fly controller,
combat binding, or package default changed. Other movement types,
steered Fly and pose/trajectory parity remain outside this checkpoint.

The later [native Fly opt-in](native-type2-fly-checkpoint.md) reuses
the verified meter and toggle timing with explicitly authored motion.

GCC with the O2 source module and Clang ASan/UBSan with the O1 module
produced byte-identical receipts. The previous glide receipt
regenerated unchanged.
Python unit discovery: **1,333 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests normal_type2_glide --jobs 1
python3 -B -m tools.analyze.retail_type2_fly_cohort \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/normal_type2_glide /tmp/opencode/type2-fly-cohort.json
```
