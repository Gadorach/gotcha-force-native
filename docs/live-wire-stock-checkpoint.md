# Live Thunder Wire stock and resource custody

The [receipt](api-map/gg4e08-live-wire-stock.json) follows normal
Thunder Robot `0404` against normal Sasuke `000a` on `st42`. Both
bodies start from the same loaded scene. Only the X press and
availability of one spare carrier and one spare shape vary between
trials. The opened channel 2 has mode 3, capacity 1, and no timer
preset.

An X press on visit **12** pays on **28**. The no-press control
leaves the channel full and issues no request.

| Resources offered | What happened on 28 | What happened later |
| --- | --- | --- |
| No carrier | Debit, factory request, then stock grant at `800DA0AC`. No carrier, descriptor or shape used. | No repeat grant. |
| Carrier, but no shape | Debit and factory request acquire a carrier and descriptor. The group-8 bind attempt publishes nothing; `800DA274` restores stock. | Carrier and descriptor remain occupied on 29 and return on **30**. No second stock grant accompanies cleanup. |
| Carrier and shape | Debit and factory request acquire a carrier and descriptor. The group-8 bind publishes a shape. No stock grant. | The wire remains published, with stock still empty at the pre-contact cutoff on **50**. |

The portable debit and return helpers match the channel's current,
previous, and clock fields at the observed calls and on all **590**
returning world visits. That comparison receives the original call
order; it does not run a native wire or infer a generic refund rule
from a failed allocation.

The [earlier detached replay](retail-code-atlas.md#stock-returns-owner-gates-and-thunder-wire-exits)
covers declared descriptor refusal, stage-bounds return, and invalid
owner exits. This live comparison does not extend those claims to a
full admitted lifetime. No HP or damage credit changed in the
returned visits. Linked contact, admitted-wire retirement, and native
binding remain unqualified. No generated package or runtime changed.

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced byte-identical reports and receipts. The prior
live B stock receipt also regenerated unchanged. Python unit
discovery: **1,287 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_stock_schedule --jobs 1
python3 -B -m tools.analyze.retail_live_wire_stock \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_stock_schedule /tmp/opencode/live-wire-stock.json
```
