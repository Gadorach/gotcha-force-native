# Normal support departure and alternate aircraft contact

The [source receipt](api-map/gg4e08-static-support-departure.json) compares
four archive-loaded normal Borgs on the same original flat `st42` plane
at Y=10. After scene opening, each departure fork supplies only an
unsupported starting root Y. Previous Y, movement selection, falling
velocity, contact, neutral return, and renewed input then come from
the original actor visits before the scene world tail. This is not a
natural walk off a ledge or a test of a saved support owner.

| Normal Borg | Departure | Static contact | Neutral | First renewed direction |
| --- | --- | --- | ---: | --- |
| Gatling Gunner | Drops 39/40 stay neutral; 41 selects ordinary fall on visit 1 | 13, ordinary landing | 39 | 40, selector 13 |
| Machine Red | Drops 139/140 stay neutral; 141 selects ordinary fall on visit 1 | 15, ordinary landing | 41 | 42, selector 13 |
| Carrier Helicopter | Supplied 141-unit separation; alternate idle countdown selects fall on 20 | 83, directly to alternate neutral | 83 | 84, selector 38 |
| Flying Saucer | Same supplied separation; alternate fall on 20 | 70, directly to alternate neutral | 70 | 71, selector 38 |

## Separate boundaries

- **Ordinary correction:** `80068DF8` compares the queried floor to
  previous Y `+0x30`, not the current root or a visual offset. For a
  strict drop it keeps incoming root Y, selects fall, and seeds timer
  `+0x698` to 30. The detached gate has not installed the landing
  callback or changed vertical speed. Two discarded history controls
  lower only previous Y to equality; both stay neutral and accept the
  queried height.
- **Ordinary contact:** the scheduled lower handler sets velocity and
  callback `80065E64`. The **26** pre-contact updates match integration
  with old velocity before adding the declared acceleration. Gatling
  Gunner's contact root is about **2.245325**; its current logical
  offset of **7.754675** puts the contact at 10. Machine Red's root
  snaps straight to 10. The callback selects landing while the
  airborne cache remains set. The next landing visit clears it.
- **Alternate aircraft:** their opened neutral state already has the
  airborne cache set. `80068DF8` is called but returns on `0x40`
  before querying its height. The distinct lower-38 idle path counts
  down `+0x568`, then selects lower 39. Both aircraft reach the same
  static continuation without using the ordinary 30-visit timer.
  The continuation selects their neutral immediately, retaining the
  airborne cache even when fresh direction reaches alternate travel.

The shared [portable step comparison](../engine/gameplay/character_support_step.hpp)
matches all six threshold verdicts and both history controls. The
existing static numeric step and G-Red correction call it with their
own reference Y. This shares arithmetic, not a new movement owner:
ordinary authored packages, G-Red's existing pose/offer permissions,
and the aircraft packages are unchanged. Timing, alternate fall,
dynamic contact, and native support admission are not inferred from
the comparison. Meter was full on the ordinary runs, so the receipt
does not establish a new refill or jump-point rule.

The [natural ledge follow-up](natural-ledge-checkpoint.md) takes the
two ordinary actors from real upper-floor placement into a shared
100-unit drop, without the supplied suspended-root fork.

GCC `-O2` and Clang ASan/UBSan passed the numeric, G-Red correction,
and native ledge tests. Their O2/O1 source comparisons produced the
same receipt byte-for-byte, and the previous Nurse/Wing source
trace was unchanged. Python unit discovery: **1,222 passed,
146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py \
  --tests character_support_step,gred_ground_correction,native_source_walk_ledge --jobs 1
python3 -B -m tools.analyze.retail_support_departure \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/character_support_step /tmp/opencode/static-support-departure.json
```
