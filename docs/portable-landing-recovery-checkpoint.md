# Portable flat landing slide and recovery

The [recovery receipt](api-map/gg4e08-remote-recovery.json) follows the same
three actors as the [original landing trace](remote-landing-checkpoint.md).
It compares the detached [landing/recovery proposal](../engine/gameplay/battle_landing_recovery.hpp)
with **45** direct handler visits and **21** discarded controls. It compares
the root, speed and deltas, collider offset, pose rate and mode, idle lane
presence, and scoped phase or lower-state return. It does not execute the
original pose programs in the native engine.

## What the replay distinguishes

| Inlet | Observed result |
| --- | --- |
| Landing entry | The handler queries its own floor, clears the collider offset and vertical motion, and travels with half the incoming planar speed. |
| Drag | Computes binary32 `speed × 0.95`, then travels. The program-end flag schedules the stop for the next visit. Without that event the drag phase continues. |
| Stop | Stops planar travel, restores unit pose rate, and enters landing wait. |
| Landing wait | A current program end selects recovery. A discarded held-word change also selected recovery with the program still unfinished. |
| Recovery entry and wait | The observed branch is stationary, with pose rate 2 on entry. The idle lane returns at unit rate. Pose mode can change separately; neither event returns the lower state to idle. |
| Recovery end | The current recovery program end permits the lower-state return. It does not grant input by itself. |

Both subtype handlers call the pose-program step at `8004CD24` in the
watched phases. The fixture replays that call separately and verifies
what it publishes to its handler. The regular trace stops sliding after
the end at handoff **+2**, selects recovery at **+8**, opens the idle
lane and selects pose mode 0 at **+10**, and returns the lower state
at **+15**. These are observations, not frame-count rules.

In discarded forks, masking bit `0x02` of the actor's lane mask
(`+0x579`) keeps an unfinished program from reporting its end at
**+2**, **+8**, and **+15**. The same mask change at **+10** lets the
idle lane reopen while keeping the previous pose mode and lower state.
Seeding just the end byte (`+0x1D0E`) at **+4** and **+11** advances the
respective lower phase early. The separate `+0x5B4=0x200` fork checks the
landing exit request without synthesizing an authorized pad event.

## Boundary

The proposal requires a caller-selected flat plane and the supplied
slide axis. It never chooses a surface, moves a live actor, changes
gameplay grounding, advances a pose clock, or reopens input. The
authored [pose-aware landing](native-area-pose-landing-checkpoint.md)
keeps its ordinary standing snap. An additional
[clip-program opt-in](native-area-recovery-program-checkpoint.md) can
consume the proposal after that snap. Roll or directional
recovery branches, slopes and moving supports, and retail keys **19/20**
are not enabled by this checkpoint.

The O1 and O2 source modules produced identical receipts with the
ASan/UBSan and optimized (FMA contraction enabled) probes. The earlier
landing and post-hit receipts reproduced unchanged.
Python: **1,196 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_landing_recovery --jobs 1
python3 -B -m tools.analyze.retail_remote_recovery \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/battle_landing_recovery /tmp/opencode/gg4e08-remote-recovery.json
```
