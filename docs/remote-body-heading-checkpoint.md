# Source reaction body heading and its pose-rate inlet

The [body-heading receipt](api-map/gg4e08-remote-body-heading.json)
extends the original [Remote post-hit replay](remote-post-hit-checkpoint.md).
It separates the body yaw `+0x72`, remaining turn `+0x5AA`, signed
step `+0x7E`, body goal `+0x5AC`, and flight yaw `+0x5AE`.
No actor state is injected into the retained run.

## Entry and above-floor turn

`8005CC00` copies the accepted reaction yaw into the flight yaw.
In the observed normal clip branch it separately selects a four-way
sector from the **opposite reaction heading relative to the old
body**. It subtracts that sector's quarter-turn from the opposite
heading to snap the body, loads the signed span from the sector row,
and calls `80066EC0` to divide the span by the bound program's
`+0x1B38` field. The first `80066F1C` step already runs on the hit
visit, before the body moves.

| Recipient | Flight yaw | Sector | Snap before first step | Span / divisor | Body yaw after the hit visit | Body yaw at landing |
| --- | --- | ---: | --- | --- | --- | --- |
| Remote | `3F74` | 3 | `FF74` | +16,384 / 116 | `0001` | `275C` |
| Tau | `8998` | 0 | `0998` | 0 / 120 | `0998` | `0998` |
| Sasuke | `C026` | 1 | `0026` | −16,384 / 120 | `FF9E` | `D6FA` |

The step consumes `+0x1DC8`, the prepared pose rate. It equals the
previous completed `+0x1DCC` in all **148** observed turn calls.
The sampled rates are **1, 1.5 and 2** while the travel rate stays
at **1**. The detached replay of the later **145** pose-program
calls changes none of the five turn fields at those calls; three
discarded lane masks also leave them unchanged. This does not
qualify the full pose-rate producer for other scenes or programs.

The existing shared portable turn helper matches the **three
allocations**, **148 original steps** and **nine rate controls**.
For example, forcing zero pose rate on Remote's positive residual
completes the turn, while Sasuke's negative residual waits. The
discarded controls do not move the root or change sampled locals or
HP. A rate is not a unit movement step or a camera turn.

## Landing and recovery

Body yaw is unchanged after the last subtype-5 step in these three
runs. Flight yaw still holds the accepted launch bearing at landing.
The first subtype-11 handler on visits **58/61/66** (Remote, Tau,
Sasuke) copies **body to motion yaw**, not the reverse. The completed
neutral continuation holds those headings through visit 100.

## Warmed receiver cuts and validation

The body-turn trace agrees with all **15** source receiving and late
look cuts at visits **2, 3, 8 and 19**. The ordinary cut on each
actor's hit visit still uses the pre-pair yaw; the late cut uses the
new turn. By visit 19 the source body yaws are `F542`, `1111`, and
`0998` for Sasuke, Remote, and Tau. The installed
[look comparison](native-remote-look-cuts-checkpoint.md) reproduced
its existing receipt byte-for-byte: Remote's **9.664048-unit**
receiver gap on visit 19 remains.

GCC `-O2` and Clang ASan/UBSan agreed with the O2/O1 source modules.
The earlier post-hit receipt also reproduced byte-for-byte. Python
`unittest` discovery under `tests/unit`: **1,210 passed, 146 skipped**.

This qualifies the sampled snap and turn branch on supplied pose
rates, not detector/roll branches, source pose-rate selection in
general, or a native body controller. No live behavior, default
package or retail key **19/20** changes.
The [authored native follow-up](native-area-heading-checkpoint.md)
uses the arithmetic with a constant declared pose rate.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_reaction_heading,gred_movement_motion --jobs 1
python3 -B -m tools.analyze.retail_remote_body_heading \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-body-heading.json \
  --turn-probe build/direct/battle_reaction_heading
```
