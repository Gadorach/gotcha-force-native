# Live B stock clocks and paid requests

The [receipt](api-map/gg4e08-live-b-stock.json) joins the
[detached stock lifecycle](api-map/gg4e08-stock-lifecycle.json)
to live B on two normal casters on `st42`: Tao Master `0801`
and Gold Hero `0802`. At the declared wider spacing, they
select the prior [type-0 release sites](projectile-contact-checkpoint.md)
rather than the close melee route. No carrier cell is offered:
the comparison observes a paid **factory request**, not a
successful emission. There are no attacks published, HP
changes, or damage-credit writes in the returned visits.

| Route | First paid visit | What the refill clock does |
| --- | ---: | --- |
| Tao Master, mode 1, cap 5 | 23 | First debit leaves 4 and starts 300. The second debit on 63 sees 260 after that visit's refill decrement, then adds 300 and leaves 3. Visits 324 and 623 restore one stock each. |
| Gold Hero, mode 0, cap 10 | 21 | The first nine debits do not start a clock. The tenth, on 533, leaves 0 and starts 300. Visit 833 restores the entire cap at once. |

The original refill helper ran once per returning visit, at
unit rate. Its entry precedes the observed check-only calls
and committing debits. The failed debit made no factory
request; each successful one made a request even with no
cell available.
The portable stock arithmetic matches the live operation
inlets and world tail on all **2,700** visits.

## Empty stock does not settle the later cue

Gold Hero's press on **612** is followed by an empty debit
refusal on **621**. The separate press on **831** reaches
a check-only refusal with the clock at 2. Refill restores
stock on **833**, and a committing cue on **840** spends
one without a new press. Removing just the 831 press keeps
the same refill on 833 but removes the debit on 840. This
distinguishes the empty check from later cue admission; the
portable comparison receives the original call order and
does not implement or verify Gold Hero's input buffering.
The [native cue comparison](native-stock-cue-checkpoint.md)
tests the existing authored entry check and later debit
separately.
The [live carrier follow-up](live-b-carrier-checkpoint.md)
offers the original carrier and shape cells, then compares
contact and retirement without changing the stock clock.

Kung-Fu Master `0800` was not replayed through B in this
fixture. His opening requests a class-2 visual, then reaches
an unsupported write at `800BDA08` when that resource is
absent. The witness stops there without supplying a
replacement. This is a limitation of this loaded inlet,
not a stock refusal or a claim about normal retail startup.

No runtime, stock defaults, carrier binding or package
generation changes.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. The earlier
live type-60 sibling receipt also regenerated unchanged.
Python unit discovery: **1,283 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_stock_schedule --jobs 1
python3 -B -m tools.analyze.retail_live_b_stock \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_stock_schedule /tmp/opencode/live-b-stock.json
```
