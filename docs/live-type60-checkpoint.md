# Live normal Patra Witch X: contact, size, and the receiving sphere

The [comparison](api-map/gg4e08-live-type60.json) starts with archive-loaded
normal Patra Witch (`0902/0`) and Sasuke (`000A/0`) on the original
`st42` collision grids. One processed X edge enters the installed
cast program. Its ordinary program update emits `(1,1)` **18**
visits later. The release consumes that event, pays one
channel-2 stock (**2 → 1**) and calls `8014452C` for key **0**.
The new carrier then binds group **6**, step **7**, and publishes
its radius-50 sphere. Neither the event, a socket matrix, the
carrier pose nor a contact token is supplied.

| Sasuke route | X / release | Observed contact |
| --- | --- | --- |
| Same-height receiver in a different declared starting position | 1 / 19 | Miss through visit 63 |
| Grounded receiver in the targeted layout | 12 / 30 | Visit **36** |
| Same starting slot as the grounded case, with a held jump | 12 / 30 | Visit **41** |

The jumping and grounded casts need not have identical trajectories.
The comparison feeds ordinary input to the loaded actors and checks
the resulting world geometry; it is not a height-only substitution
inside a frozen broad or narrow query.

## What contact owns

Both accepted contacts call the ordinary HP writer with **0**.
Sasuke stays at **180 HP**, and the tested credit and damage ledgers
do not change. They request a separate type-33 effect on Sasuke
with arguments **`(1,1)`**. No effect cell was offered, so neither
request allocates one. The retained world still queues **`+1`** for
Sasuke, reaches `800681E4` with the applied and target scales still
at **1.0**, and ends the visit with target **1.4** and timer **900**.
The retained token does not refresh it. Attack publication closes
the next visit; the carrier is inactive three visits after contact.
Free-list reuse was not tested. The miss keeps the original scale
and starts no timer.

## Collider and support timing

The live normal Sasuke descriptor-9 sphere keeps its **22**-unit
core radius on the contact visit. On the next visit, the **current
collider scale** is about **1.05** and the core grows to **23.1**.
It reaches **30.8** after nine growth visits. The stored broad
radius can differ even before contact because the animated centre
moves. It is not the scaled core.

The ordinary step dimension uses the **entering** applied scale,
as in the [scaled ledge comparison](scaled-ledge-checkpoint.md).
On the first growth visit, the refreshed limit is still **40**
while the sphere is already larger; on the next visit the step
limit is **42**. The portable numeric test matches both fields
on all **189** returning visits. It does not supply a native
caster, mutable rig or dynamic ground-drop binding.
The [portable size lease](native-size-lease-checkpoint.md) also
matches the timer and the target/applied scale split on these visits.
The [authored sphere binding](native-size-receiver-checkpoint.md)
does not install Patra's retail cast or change the default
packages. Allocated type-33 behavior, retail expiry in a live
round, and other receiver shape kinds remain separate.
The [allocated-effect follow-up](type33-recipient-effect-checkpoint.md)
offers one cell at each known contact and tracks its separate
model, heap and descriptor lifetime.
The [live ledge follow-up](live-size-ledge-checkpoint.md) uses
the normal original cast to change Sasuke's decision at a
natural `st03` ledge.
The [original sibling follow-up](live-type60-siblings-checkpoint.md)
compares the other three keys in the same `st42` layouts.

GCC `-O2` and Clang ASan/UBSan passed the numeric probes. The
O2/O1 source runs produced byte-identical receipts, and the earlier
scaled-ledge receipt was unchanged. Python unit discovery:
**1,234 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests live_size_consumers,scaled_support_step --jobs 1
python3 -B -m tools.analyze.retail_live_type60 \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_size_consumers /tmp/opencode/live-type60.json
```
