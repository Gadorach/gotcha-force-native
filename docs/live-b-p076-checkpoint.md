# Live normal B: single and paired p076 rifles

The [p076 receipt](api-map/gg4e08-live-b-p076.json) checks
Machine Red, Cyber Mars, Proto Red, and Proto Mars against
normal Sasuke using the original scheduler and the normal
common archive. The caster starts at X/Z `(280, 300)` on
`st42`. Each trial presses B once, on visit **12**.

At receiver X/Z `(900, 1100)`, all four select the close
group/state `1:1`, reach its VM cue on **24**, and make no
rifle debit or request through visit 40. This control offers
no spare carrier or shape and does not qualify melee contact.
At `(900, 2800)`, the same press selects ranged `0:0`.
Each ranged trial spends **one** channel-0 stock at `800C9F78`
on **28**, before any of its selected factory requests.

| Normal pilot | Ordered keys | Hit, with both cells offered | Shape return | Carrier and descriptor return |
| --- | --- | --- | ---: | ---: |
| Machine Red `0600` | 21 | 55: one 8 HP hit | 109 | 144 |
| Cyber Mars `0608` | 51, 52 | 68: two 8 HP hits | 134 | 162 |
| Proto Red `0616` | 62 | 55: one 8 HP hit | 109 | 144 |
| Proto Mars `061c` | 63, 64 | 68: two 8 HP hits | 134 | 162 |

The paired routes still ask for both keys with only one cell
free. Only the first request publishes in that control, and
it deals 8 HP. With no cells, payment and requests still
occur but neither shot nor contact exists. All ranged
trials end at four stock with a zero clock: neither partial
allocation nor total refusal refunds the debit.

With both carriers admitted, each Mars shot reaches its own
HP call on the same visit against the same receiver. The two
carrier tokens are distinct, and each credits 8 once. This is
not one carrier hitting a recipient twice. After contact, the
rifles remain published and move on the next visit; their
later exit tail begins with time left. The stage geometry
and scheduled passes are loaded, while the stage object's
bounds are declared. No new two-receiver continuation result
is claimed beyond the [earlier Machine Red study](retail-code-atlas.md#machine-red-one-carrier-two-receivers).

Portable stock helpers match **2,800** returning visits,
**12** debits and **18** ordered factory requests, including
the close controls. This matches stock and the observed
request order, not a native collision or pool-exhaustion
replay. The existing authored paired release and Machine
Red continuation opt-ins are unchanged.

The [two-receiver follow-up](live-rifle-team-checkpoint.md)
later qualified continuation for every exact key here and
expanded the scoped native opt-in.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. The p125 live B
receipt regenerated unchanged. Python unit discovery:
**1,303 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_stock_schedule --jobs 1
python3 -B -m tools.analyze.retail_live_b_p076 \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_stock_schedule /tmp/opencode/live-b-p076.json
```
