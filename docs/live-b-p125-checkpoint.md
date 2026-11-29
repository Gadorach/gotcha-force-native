# Live normal B: Angel Nurse, Angel Rescue, and Nao

The [p125 receipt](api-map/gg4e08-live-b-p125.json) joins the
three normal Borgs that select controller profile `p125` to the
[detached type-0 contact cohort](type0-contact-cohort-checkpoint.md).
The original scheduler loads each model and its own archive on
`st42`, with its caster root at X/Z `(280, 300)` and normal
Sasuke at `(900, 1100)`. Each trial presses normal B once, on
visit **12**.

| Normal Borg | Factory key and call site | Paid and published | Hit | Shape returned | Carrier and descriptor returned |
| --- | --- | ---: | ---: | ---: | ---: |
| Angel Nurse `0900` | 24 / `80079CC8` | 19 | 41 | 42 | 44 |
| Angel Rescue `0908` | 99 / `80079CD8` | 19 | 41 | 42 | 44 |
| Nao `090d` | 100 / `80079CE8` | 19 | 41 | 42 | 44 |

The original debit at `80079C8C` spends one from channel 0.
Each admitted shot removes **17 HP** and credits only its owner.
As in the [earlier live B replay](live-b-carrier-checkpoint.md),
contact marks the carrier before the attack shape leaves the
published list. The three-visit carrier hold is later than HP
or shape return.

The same press also pays when no carrier is offered, or when
the carrier allocates but its opening shape cannot bind. With
no shape, the carrier and descriptor return on **21** without
contact. Neither failure refunds stock. Mode 0 leaves stock at
nine and the clock at zero through visit 340 in all nine trials.
The portable stock helpers match **3,060** world visits and nine
paid requests.

The three original reports match after removing only the model
in the header and the verified factory call site. This includes
the sampled launch and flight roots in the straight layout.
The keys are not interchangeable: Nao's static steering
operand is **2**, versus **1** for the two Angels. No general
steering match, native cue binding, or alternate form is implied.
The existing authored slot opt-in remains unchanged.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. The earlier live
B carrier and stock receipts regenerated unchanged. Python
unit discovery: **1,300 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_stock_schedule --jobs 1
python3 -B -m tools.analyze.retail_live_b_p125 \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_stock_schedule /tmp/opencode/live-b-p125.json
```
