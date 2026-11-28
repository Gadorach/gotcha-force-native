# Loaded Remote sibling: terminal choice and stock return

The [cascade receipt](api-map/gg4e08-remote-area-cascade.json) continues
the [loaded Remote area replay](remote-area-policy-checkpoint.md) from
the completed visit where the first area removed its sibling's **1 HP**.
Remote has already paid for both placements. The original B and X edges,
both placements, and the sibling HP writer all run before the fork.
Nothing in the live inlet is seeded or reset.

Visit numbers below are relative to the **first X**. The sibling takes
the hit on visit **5** and still has countdown **595** at the following
factory request.

## Terminal choice

| Input on visit 6 | Observed branch | Factory request |
| --- | --- | --- |
| No new X | Zero HP, `800E0B18` | Key 20 at the sibling's root |
| Fresh X, with the same free resources | Command, `800E0AAC` | Same key and root |

In the fresh-X control the owner latch is armed at actor-pass end and
clear at the factory inlet. X wins this tested arbitration without
paying anything. Both choices close the same sibling shape on visit 6.
The original channel-0 writer `800E0E7C` returns one unit on visit
**7** (`7 → 8`), and the sibling cell returns on **8**.

## Child admission is independent

The resource controls withhold only free storage at that same inlet.
They do not replace or edit either live shape.

| Offered resources | Observed second area |
| --- | --- |
| Carrier, descriptor pair, and shape | Binds token **4**; publishes next visit. |
| No carrier cell | No child carrier is allocated. |
| Carrier but only one view descriptor | No child carrier is allocated. |
| Carrier and descriptor pair but no shape | Child enters cleanup without publishing; its cell returns on visit 8. |

All cases keep the same sibling stock and cell return visits. On
admission the second area reuses the **first parent's already-freed
carrier cell**, not the still-owned sibling cell. Its token and
record-22 view are distinct from the first area's token **3**.
It does not replace that area: the first shape and carrier return
on visits **18** and **51**, the second on **23** and **56**.

## Body credit is not inferred from publication

The first area still deals **17 HP** to opposing Sasuke on visit 8.
Its earlier self and ally hits remain separate. **The second area
writes no body HP in either admitted run.** At visit 19, its sole
published shape has radius 387.5. The original relationship and broad
geometry helpers both pass four Sasuke receiving descriptors and four
Remote descriptors; no Tau descriptor passes both. This does
not qualify a narrow contact or settle which later gate caused the
no-hit result on its own. The [follow-up narrow replay](remote-area-narrow-checkpoint.md)
shows those candidates reach the capsule kernel and miss on all
published visits in both arms.

Time's [prior zero-HP cascade](api-map/gg4e08-scene-bomb-cascade.json)
has the same relative paid-parent return schedule, but does record
body hits from its second area in a different layout. No universal
second-area damage or immunity rule follows from this Remote replay.
Native gameplay and extracted packages are unchanged.
The later [authored area-to-placement contract](native-placement-area-cascade-checkpoint.md)
tests selective object contact and the terminal arbitration
without binding the retail area.

All **251 returning coordinator visits** (11 shared, 240 follow-up)
matched across O0/O1/O2 and ASan/UBSan. The earlier loaded Remote
area policy, first-X and Time cascade receipts reproduced byte-for-byte.
The native scaled-area and extracted close-only X controls still pass.
Python: **1,156 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_area_cascade \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-area-cascade.json
```
