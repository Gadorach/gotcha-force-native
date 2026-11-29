# Original Patra swept-pair selection

The [selection receipt](api-map/gg4e08-type60-selection.json)
samples seven visits in the same live key-0 casts as the
[turn/contact checkpoint](type60-turn-contact-checkpoint.md).
The turn and contact reports stay byte-identical after filtering
out the extra observations. No receiver, aim lock, or winner is
inserted into the world.

Relation eligibility is checked in a discarded copy of the
published pair inlet. The returning pair trace records actual
broad calls and actual narrow-kernel entries. Each narrow call
is replayed on its captured scratch inputs: both the outcome
and the accepted point agree with the live rank call. The
receipt retains sphere and capsule geometry separately. It
does not treat the raw broad field as the core radius.

## What wins

On the nearest route, the score is the squared distance from
the **receiver centre to the sweep start**. It is not a score
from the attack's broad midpoint, and it does not rank by the
narrow kernel's selected contact point. The selected point is
used later for the root and midpoint shift.

| Route | Visit | Narrow tests | Positive | Actual winner | Winner if ranked by contact point |
| --- | ---: | ---: | ---: | ---: | ---: |
| `st42` unlocked miss | 27 | 4 | 0 | — | — |
| `st42` grounded, preceding visit | 35 | 4 | 0 | — | — |
| `st42` grounded | 36 | 7 | 3 | Descriptor 10 | Descriptor 6 |
| `st42` jumping, preceding visit | 40 | 4 | 0 | — | — |
| `st42` jumping | 41 | 5 | 3 | Descriptor 9 | Descriptor 4 |
| `st03` ledge, preceding visit | 35 | 4 | 0 | — | — |
| `st03` ledge | 36 | 9 | 6 | Descriptor 12 | Descriptor 6 |

The four miss visits each pass broad phase on four capsules,
then reject all four at narrow phase. The hit visits include
both sphere/capsule and capsule/capsule decisions. The aim
lock is descriptor 7 on the locked routes; it is not the
winner or a substitute for the ranking call.

The portable test matches all **12 squared score words** and
all seven selection outcomes, using the original narrow
decisions as inputs. A separate authored tie control keeps
the last tied admitted shape. The point-distance comparison is
only a counterfactual on the same positive candidates, not a
time-of-impact solver. This checkpoint used the source narrow
decisions; the [narrow follow-up](type60-narrow-checkpoint.md)
matches their geometry and supplies portable decisions to the
same ranking test. Neither changes the runtime/package binding.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. The existing
pair-targeting unit test passed in both builds. Python unit
discovery: **1,258 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests carrier_selection,battle_pair_targeting --jobs 1
python3 -B -m tools.analyze.retail_type60_selection \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/carrier_selection /tmp/opencode/type60-selection.json
```
