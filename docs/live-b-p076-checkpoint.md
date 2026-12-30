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

## Native grounded rifle test

The [extraction option](retail-roster-extraction.md#grounded-rifle-action-test)
binds the four exact normal rows to the shared Borg scheduler. No model
ID enters native action selection. A Machine Red example:

```text
stock=shot-stock|5|300
projectile=shot|bullet|1|80|0|0|0|12|300|8|ignore-floor
projectile-spatial-ramp=shot|0.5|160
move=basic-shot|b|10|grounded|41|3:11
turning-volley=basic-shot|1200|3072|30|8|20|3:0|5|11|5|20|4
release=basic-shot|16|shot-stock|1|shot
```

The omitted socket and contact rows are required. The close control
excludes the ranged action. `8006A104` installs the row before the
stock probe. `3414/800C95D8` starts the turn and the 30-step aim clock.
`3415/800C96C0` temporarily uses zero VM step for an existing event,
restores the step for the turn and reads the updated event before
release. `3424/800C9F40` sets the 20-step repeat aim budget and
eight-step rearm clock before attempting one debit. Each requested
shot gets its own allocation attempt and contact identity.

`3416/800C97BC` buffers fresh B before VM advancement and checks a
ready repeat before ordinary cancellation. On the ground it requests
`2:1` with duration/mode `(4,1)` or authored defaults for a negative
event. The directional opcode consumes duration only. The prefix
writes the cue immediately, including during a blend. With entry at
`+0` and settled aim, the native initial debit is `+16`. A press at
`+17` produces the request at `+25` and the next debit at `+26`.
The [synthetic VM comparison](../tests/unit/turning_volley_clock.cpp)
checks the adapter's cue, centre cursor and completion every visit:
`+41` for one shot, `+55` with that repeat. Only the initial payment
has a matching scheduled original control here.

`8006A104` installs the target and `8006BF80` refreshes it on repeat.
The native actor tracks the installed seat, generation and membership
separately from pending aim. Cycling to a different rival during a
shot leaves the first bearing intact. `8006660C` and `8006EC84` gate
aim and launch. For these zero-offset, bearing-255 shots an absent or
coincident target uses resident matrix 0's Z column from the same pose
as the muzzle. Native seat bits and participation stand in for the
original class-zero records.

`80083E64` and `800C3D2C` normalize the launch direction, place the
carrier one unit from the socket and initialize the active timer to
300. `800C4540` and `800C4088` use the current speed before adding
0.5 and clamping. The single shots start at 80 and cap at 160;
both Mars carriers start at 50 and cap at 120. The [key-21 witness](api-map/gg4e08-rifle-speed.json)
covers the original cap. The live p076 observations cover each key's
initial speed and increments before exit. The native tests use a long
unobstructed sweep to exercise both caps independently.

**Stand-ins and exclusions:** unit-step centre poses omit directional
mixing and the complete actor VM. Pending rival selection, target centre,
movement, jump cancellation, interruption and cleanup are
provisional. The shot uses the unguided path; anchor updates, original
shape pools, exit tails and descriptor custody remain unsupported.
Workshop uses native collision, damage and presentation. Neither the
original contact visits nor its pixels have been matched. Close B
melee, airborne successor selection, X and alternate forms remain
outside this test.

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
