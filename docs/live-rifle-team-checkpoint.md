# Live p076 rifles across two receivers

The [source receipt](api-map/gg4e08-live-rifle-team.json) extends
the [one-receiver p076 replay](live-b-p076-checkpoint.md). The
original scheduler loads a p076 caster and two normal Sasuke
actors in separate seats and gives them opposing teams. The
second Sasuke starts at X/Z `(960, 3035)` on `st42`, or at
`(1400, 3035)` in the offset control. The caster and the first
receiver keep their previous starting positions.

| Normal caster | Keys | First receiver | Second receiver on path |
| --- | --- | --- | --- |
| Machine Red | 21 | visit 55, 8 HP | visit 58, 8 HP |
| Cyber Mars | 51, 52 | visit 68, 8 HP per carrier | visit 72, 8 HP per carrier |
| Proto Red | 62 | visit 55, 8 HP | visit 58, 8 HP |
| Proto Mars | 63, 64 | visit 68, 8 HP per carrier | visit 72, 8 HP per carrier |

Each HP call names the original carrier. The two Mars carriers
keep different tokens, and each token remains the same at both
receivers. There is no repeated hit on either receiver or
extra stock debit. Offsetting the second receiver leaves the
first HP calls unchanged and removes only the second hits.
The carriers continue to move after contact and return later.
Portable stock helpers match **1,760** visits, **8** debits and
**12** ordered factory requests. This is not a general claim
about type-2 carriers, simultaneous contact by a single shot,
or original hardware timing.

The third body uses its own original archive delivery. The
fixture reserves enough wrapper cells for all three actors
and places its replay heap above their motion buffers; this is
not a claim about retail heap sizing.

## Native opt-in

The existing `continue-once-per-actor` row now accepts **two
distinct direct shots** on one grounded press release when
both shots opt in and share one paid marker. Each carrier keeps
its own recipient history. Mixed policies, continuation on
longer release sequences, stock-return pairs, and paired
`stop-and-hold-slot` still refuse. No runtime allocation or
contact algorithm was replaced.

The extractor's existing
[`--projectile-continuation-test`](retail-roster-extraction.md#machine-red-projectile-continuation-test)
now opts in the four exact normal p076 B packages. Machine
Red keeps its older evidence too; the other three join the
new two-receiver proof by exact member, key order and paid
release. Nothing is added to default packages.

A fresh GCC desktop build and headless comparisons on
copies of the four installed packages kept their existing
first hits and single debit. Under the opt-in, each shot hit
a separate second recipient; offsetting it removed those
hits. The test verifies the contact policy, not original
timing, damage or flight. It is not a fresh roster extraction.
The native unit also verifies that a refused second socket
does not cancel the first carrier or refund stock.

The source receipts were byte-identical on GCC/O2 and Clang
ASan/UBSan with the O1 module. The previous p076 receipt
regenerated unchanged.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_stock_schedule,native_projectile_contact_tail --jobs 1
python3 -B -m tools.analyze.retail_live_rifle_team \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_stock_schedule /tmp/opencode/live-rifle-team.json

python3 -B -m tests.host.retail_projectile_continuation_smoke \
  /path/to/gf_native /path/to/baseline/borgs /path/to/opt-in/borgs --cohort
```
