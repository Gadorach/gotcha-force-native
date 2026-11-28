# Normal Bomber B: placement gate and launch origin

The [context and origin receipt](api-map/gg4e08-bomber-b-context.json)
uses the original start-placement path to put loaded normal Sasuke
and either normal Bomber **28** or **300** units apart on the same
horizontal axis. Sasuke stays neutral. This follows the
[paid placement receipt](bomber-b-placement-checkpoint.md) but keeps
input selection and the initializer separate from contact.

## Close B is not a fallback in the tested normal profiles

| Model | Installed config | Fresh B at 28 units | Fresh B at 300 units |
| --- | --- | --- | --- |
| Time Bomber (`0106/0`) | `80335F48` | Pays and requests key 2, pose 10 | Same |
| Remote Bomber (`0107/0`) | `80336060` | Pays and requests key 3, pose 12 | Same |

Both installed configs have ordinary B mode **1** and close-B mode
**−1**. For these loaded visits the original pad edge reaches the
installed owner post callback; the Bomber makes no normal selector
call and does not run the close callback at `80131598`. The close row
used for the authored preview belongs to another installer config,
`80335E30`; it is not an observed normal close/far split. This does
not infer a distance threshold, a moving-state policy, or a universal
rule for all contexts or other models.

The owner callback admits placement only when the early counter
`+0x694` is nonpositive and channel 0 can pay. A declared starting
counter of **1** is zero at the hook and permits a placement; a
starting **2** leaves **1** and refuses before paying. With an open
counter and zero stock, fresh B creates no carrier, does not fall
back to close B, and still leaves the counter at **5** in this
unit-rate visit. These are seeded gate controls, not a measured
cooldown from a preceding fight.

## The point and direction come from different matrices

After the actual paid bucket entry, the fixture isolates the original
initializer with the same carrier, owner, and FP state. It stops before
the countdown RNG, first flight step, shape bind, or any contact.
The observed world root equals the current owner pose matrix applied
to the local point:

| Pose | Owner matrix slot for point | Local point (rounded) | Direction |
| --- | --- | --- | --- |
| Time 10 | 8 | `(32.116, 25.874, 0)` | Slot 1, positive quarter-turn |
| Remote 12 | 4 | `(-32.116, 25.874, 0)` | Slot 1, negative quarter-turn |
| Remote 11 | 8 | `(32.116, 25.874, 0)` | Slot 1, positive quarter-turn |

The Remote 11 control declares stock **7** before fresh B so the
post-debit count is even (**6**). It verifies the parity route, not a
naturally scheduled second placement. All three origins keep the
separate initial speed scale **5**.

The fixture retains the original boot register **GQR5 =
`0x00070007`** so the signed 16-bit yaw operand is read correctly.
Clearing just that register at the exact Time initializer inlet keeps
the point but changes the direction from a quarter-turn to a tiny
turn. That control is a harness artifact, not a source trajectory.
Earlier placement/return receipts do not substitute for this signed
direction check.

**No native binding or package defaults change.** The matrix numbers
above are SDK pose slots, not verified package bone ordinals. The
existing authored close B and native placement opt-in stay separate
until that mapping is qualified. Remote commands, terminal areas,
full arena contact, and physical hardware remain out of scope.

The [pose-binding follow-up](bomber-pose-binding-checkpoint.md) maps
these slots to exact installed bones without claiming that their native
animation samples match this original visit.

The [consecutive-B follow-up](bomber-b-sequence-checkpoint.md) observes
the unit-rate cooldown opening and both Remote poses in joined visits,
including a second press after each original refund schedule.

All **11 controls**, including **7 initializer cases**, matched
across O0/O1/O2. ASan/UBSan reproduced the receipt byte-for-byte.
The previous loaded placement, dual-scene entry, and Time Bomber
expiry receipts also reproduced unchanged. Python: **1,129 passed,
129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate),
then use a qualified original module:

```sh
python3 -B -m tools.analyze.retail_bomber_b_context \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-bomber-b-context.json
```
