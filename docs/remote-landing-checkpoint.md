# Original landing probe and recovery handoffs

The [landing receipt](api-map/gg4e08-remote-landing.json) follows the
same three accepted key-20 hits as the [post-hit trace](remote-post-hit-checkpoint.md).
It adds four floor-probe cuts and replays **45** landing and recovery
handler visits from their observed inlets. The earlier area, HP,
motion and pose-retention observations stay unchanged.

## Tau crosses the root-height reference before it lands

The actual subtype-5 handler calls `800677B0` after movement and its
pose-program step. At these cuts the floor query selects height **0**
and normal **(0,1,0)**. The contact test compares that height with
binary32 `actor root Y + collider offset (+0x6D0)`. On the accepted
flat branch it stores `floor Y − offset` back to the gameplay root.
The root can therefore still be below the plane after the handoff.

| Visit from first X | Recipient | Attempted root Y | Offset | Probe result | Published root Y |
| --- | --- | ---: | ---: | --- | ---: |
| 49 | Remote | −16.878 | 8.762 | Accept | −8.762 |
| 51 | Tau | −11.928 | 20.765 | Refuse | −11.928 |
| 52 | Tau | −41.576 | 1.450 | Accept | −1.450 |
| 57 | Sasuke | −28.863 | 0 | Accept | 0 |

In discarded forks, clearing only the offset makes all four probes
accept on the same selected plane. Descending equality accepts; one
binary32 step above it refuses. At that same equality, changing only
the previous Y to make the displacement upward also refuses. The
probe itself neither debits HP nor selects a recovery program.

## The collider term comes from the pose and the current root

The watched `8004D08C` branch uses logical bone 1’s world height with
a centre allowance, a separate body probe relative to the current
root, and the two named foot heights minus clearance. It selects
the lowest of those terms, makes it relative to the root, weights
the result, and clamps below zero. The measured outputs match
bit-for-bit on the supplied operands.

In this branch the centre term is `bone1 Y − 0.5 × allowance`
and the body-probe term is `root Y + 0.5 × (probe Y − root Y)`.
After selection, the scale is the supplied weight times binary32
`0.7`. The receipt preserves the original rounding order.

Tau has two observed writes at visit 51. The actor prefix writes
about **0.851**. A second call from `80048704`, at the attempted
root, uses the same sampled joint inputs but writes **20.765**.
That is the offset read by the refused floor probe. In a discarded
fork, keeping the earlier **0.851** instead makes the same probe
accept. The retained visit still refuses. This does not explain why
the source schedules that second call, or qualify all collider-offset
branches, slopes or moving supports.

## The landing program is not a fixed countdown

The lower reaction still owns the body after the floor probe
succeeds. Its subtype **10** handler selects a new floor Y,
clears the collider offset and vertical motion, and travels with
**half** the incoming planar speed. The next visit uses **0.95**
times that speed before movement. The third stops planar movement.
Those roots and speed writes match the captured handler outputs.

The neutral subtype-10 and subtype-11 transitions follow program-end
events (`+0x1D0E`) on the observed visits. In a discarded subtype-10 phase-3
fork at handoff **+4**, changing only the held-word `+0x5B4` to
`0x200` selects subtype **11** without seeing the ordinary end
event or returning the lower state to idle. The unedited run makes
that subtype change at **+8**. This is a field control, not a proof
of an authorized pad shortcut.

The original idle lane and pose ground mode **0** return at **+10**.
The lower state remains non-idle until a separate program end at
**+15**. Use the earlier idle-lane return as pose evidence, not as
input readiness or a general 15-visit landing timer.

No extracted package or key **19/20** was changed. The
[portable flat landing candidate](portable-flat-landing-checkpoint.md)
matches the numeric cuts with supplied inputs. The
[portable recovery follow-up](portable-landing-recovery-checkpoint.md)
also isolates the slide and program events, including a fork where the
idle lane reopens without changing pose mode.

The O1 and O2 modules reproduced the receipt byte-for-byte, including
with the ASan/UBSan fixture wrapper. The earlier post-hit receipt and
portable above-floor comparison passed unchanged. Python:
**1,193 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_landing \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-landing.json
```
