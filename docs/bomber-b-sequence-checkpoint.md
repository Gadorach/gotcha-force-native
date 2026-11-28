# Normal Bomber B: consecutive placement and refunds

The [sequence receipt](api-map/gg4e08-bomber-b-sequence.json) joins
two fresh B presses for each exact normal archive member: Time Bomber
(`0106/0`) and Remote Bomber (`0107/0`). Both use the original loaded scene
with a neutral Sasuke 300 units away. Each case retains the same actors,
controller history, stock, clock, and live carriers across complete
original coordinator visits. No stock or cooldown is seeded between presses.

The first press is visit **1**. With the incoming secondary rate at
**1**, it leaves the owner counter `+0x694` at **5**. The early actor
update spends that rate before the owner hook sees the counter. The
hook sees **4, 3, 2, 1, 0** on visits **2–6**. The tested fresh press on
visit **5** does not pay and is not queued: keeping it held on visit
**6** still does not fire. Releasing and pressing again pays on visit
**8**. In the control with a fresh press on visit **6**, it pays
immediately and leaves the counter at **5** again.

## Choice at the paid factory inlet

| First paid visit | Time Bomber factory poses | Remote post-debit stock | Remote factory poses |
| --- | --- | --- | --- |
| First shape published and remains active | `10`, `10` | `7`, `6` | `12`, `11` |
| No carrier cell; stock returned on visit 1 | `10`, `10` | `7`, `7` | `12`, `12` |
| No shape cell; stock returned on visit 2 and cell on visit 3 | `10`, `10` | `7`, `7` | `12`, `12` |

Remote selects pose **12** for the observed odd post-debit count and
**11** for the even count, not by toggling on each press or each factory
request. Both admitted Remote parents retain their own pose tokens
and distinct shapes; each shape appears once in both contact lists.
The [origin](bomber-b-context-checkpoint.md) and
[pose-binding](bomber-pose-binding-checkpoint.md) receipts establish
the corresponding opposite point and direction queries separately.

The refusal cases withhold only the named cells at the inlet and offer
them later, once that refusal's return is complete. Neither refund
rewinds the clock or queues B. No close callback, body HP or credit
change occurred. The empty-stock case in the earlier context receipt
separately shows that an open fresh B can set the counter without a
debit; the sequence does not exhaust an unseeded full stock pool.

**Scope:** this is joined original execution at unit rate, not a
fixed wall-clock delay for all actors. The
[actor-prefix receipt](api-map/gg4e08-contact-frame-prefix.json)
separately identifies the incoming-rate consumer under declared
contact-clock controls on Sasuke; this replay does not join slowed
Bomber visits. The stage dispatch is a declared initialized empty
stage, not a full arena trajectory/contact comparison. No native
schedule, Remote X, terminal area, or hardware equivalence is claimed
by this replay. The [native follow-up](native-placement-schedule-checkpoint.md)
uses the unit-rate gate separately from the authored release marker.

All **8 cases / 52 coordinator visits** matched across O0/O1/O2.
The ASan/UBSan fixture produced the same receipt. The prior context,
loaded placement, and pose-binding receipts reproduced byte-for-byte.
The installed Time Bomber headless smoke and its close-B control
also passed. Python: **1,139 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate)
and use a qualified original module:

```sh
python3 -B -m tools.analyze.retail_bomber_b_sequence \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-bomber-b-sequence.json
```
