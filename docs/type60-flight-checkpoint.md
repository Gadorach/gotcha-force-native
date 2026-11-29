# Original Patra carrier launch and early flight

The [flight receipt](api-map/gg4e08-type60-flight.json) adds
read-only call cuts to the [live `st42` casts](live-type60-checkpoint.md)
and [live `st03` ledge cast](live-size-ledge-checkpoint.md).
The same four original X inputs, placements, pose programs and
contacts run; filtering out the added cuts reproduces the
previous world reports byte for byte.

## Birth and aim are separate

Normal Patra's key-0 carrier transforms **`(-10, 0, 90)`**
through the current **joint-7** matrix before aiming. Birth
publishes a radius-50 attack and a speed-15 vector, without
taking a powered movement step or decrementing its 480-visit
life. A locked launch aims from that new root toward the
caster's cached aim point. The unlocked launch instead uses
the **joint-1 Z basis**; joint 7 still supplies its position.
The [normalization follow-up](type60-normalization-checkpoint.md)
distinguishes the locked aim normalization from the factory's
final normalization on both launch paths.

On `st03` the original birth root is approximately
`(1181.980, 264.120, 4175.923)`. The
[installed authored sweep](native-posed-size-ledge-checkpoint.md)
starts at approximately `(1217.354, 142.483, 4120.121)` and
uses its own target-height rule. Matching the joint number
and attack radius did not match the release pose or flight.

## Powered visits

| Live route | Birth | Sampled powered visits | Scheduled target updates |
| --- | ---: | --- | ---: |
| `st42` unlocked miss | 19 | 20–27 | 0 |
| `st42` grounded contact | 30 | 31–36 | 3 |
| `st42` jumping contact | 30 | 31–41 | 5 |
| `st03` ledge contact | 30 | 31–36 | 3 |

The handler adds **5 before movement**, saturating at **45**.
It normalizes and scales once for the ramp, then the movement
helper normalizes and scales again. This second pass can change
the vector by a few float steps even when no turn is scheduled.
The locked routes call the turn helper with the recorded
**3.0** operand and the current centre of Sasuke's
**descriptor 7** every second powered visit, not with the
launch cache. This is distinct from the descriptor-9 sphere
sampled for core growth in the earlier receipt. The unlocked
countdown does not run. The row supplies **50** to the range
gate; the sampled locked prefixes do not exercise lock loss.
The [lock-loss follow-up](type60-lock-loss-checkpoint.md)
tests the sphere threshold and countdown in discarded copies
of two of those powered inlets.

The portable comparison matches four joint transforms and **31**
speed, rescale, and endpoint steps. It takes both normalized
directions and the final selected displacement from the source;
it does **not** reproduce normalization estimates or solve
steering. The motion endpoint matches the world root before
contact in this sample. On all three contact visits the world
publishes a different root; this comparison does not identify
that later writer. All four key rows share the listed static
operands, but only key 0 ran live. There is no new runtime or
default-package binding.
The [turn/contact follow-up](type60-turn-contact-checkpoint.md)
identifies that writer and compares the scheduled rotation
without promoting the aim lock into a hit recipient.

GCC with the O2 source module and Clang ASan/UBSan with
the O1 module produced byte-identical receipts. Python unit
discovery: **1,252 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests carrier_flight_math --jobs 1
python3 -B -m tools.analyze.retail_type60_flight \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/carrier_flight_math /tmp/opencode/type60-flight.json
```
