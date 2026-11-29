# Authored carrier-to-recipient integration

[`authored_carrier_join`](../tests/unit/authored_carrier_join.cpp)
joins the portable carrier, collision, size lease and effect
timing in one asset-free test. It uses authored poses and a
12-visit flight budget. It is not an installed package test or
a replay of Patra's trajectory.

| Test visit | Result |
| ---: | --- |
| Birth | Joint matrix transforms `(-10, 0, 90)` to `(0, 20, 0)`. Cached aim sets speed 15 without moving or spending a flight visit. |
| 1 | Speed ramps before movement. The held shape waits without turning. |
| 2 | The current shape centre replaces the launch cache for the scheduled turn. The turn reaches the 3° cap. |
| 3 | The held shape's owner becomes ineligible. The carrier clears the shape, freezes the countdown and continues straight. |
| 4 | Restoring the aim owner does not reacquire a shape. The sweep hits a different recipient. |
| 5 | The selected recipient's applied scale reaches 1.05. A funded effect snapshots that scale and the recipient's current joint, not the contact point. |
| 36 | The funded effect clock reaches return after a separate hidden visit; the recipient's size lease still has 868 visits. |

The contact visit includes a relation refusal, two narrow
hits and one broad-only miss. Nearest ranking selects
recipient **2**, shape **9**; ranking the same accepted contact
points would select recipient **3**, shape **4** instead. The
carrier takes the selected root and midpoint correction after
the full movement step. Aim identity is never used as contact
identity.

The funded and unfunded arms have identical corrected roots
and size timelines. A size-excluded arm still finds the same
contact but stays neutral. A later swept probe distinguishes
the grown and neutral collider dimensions. Retaining the
accepted contact does not enqueue another size batch.

[`character_carrier_visit.hpp`](../engine/gameplay/character_carrier_visit.hpp)
uses approximate normalization and explicit current shape
inlets. [`character_carrier_sweep.hpp`](../engine/gameplay/character_carrier_sweep.hpp)
uses native **linear** broad bounds and source-shaped nearest
ranking over frozen sphere and nonparallel capsule geometry.
Missing eligible geometry, duplicate handles and a parallel
narrow pair refuse rather than become misses. Neither helper
owns stock, stage arbitration, contact history, HP, or resource
allocation. No runtime or generated package behavior changes.
The [installed follow-up](native-authored-size-carrier-checkpoint.md)
opts one paid sphere-only lane into the shared native scheduler.

The new test and ten related C++ regressions passed with GCC
`-O2` and Clang ASan/UBSan. The authored test produced identical
output in both builds. Python unit discovery: **1,271 passed,
146 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests authored_carrier_join --jobs 1
```

No retail inputs are needed.
