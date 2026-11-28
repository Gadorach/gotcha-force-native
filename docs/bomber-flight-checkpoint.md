# Paid Bomber flight: deceleration, stop and bob

The [loaded replay](api-map/gg4e08-bomber-flight.json) starts with a
real B press for each normal Bomber, against the same loaded Sasuke
in the initialized empty grid. Each run completes **160** coordinator
visits from that press. The paid placement remains the same dual-role
object; stock and body HP do not change again during this window.

| Normal package | Paid key / pose | Signed travel in this layout | Initial countdown |
| --- | --- | --- | --- |
| Time `0106/0` | 2 / 10 | +X | 180 |
| Remote `0107/0` | 3 / 12 | −X | 600 |

Both launch points and directions match the earlier
[loaded initializer cuts](bomber-b-context-checkpoint.md). Remote's
visit-6 position also matches the first parent in the
[area geometry replay](remote-area-geometry-checkpoint.md).

## Stop clock

- **Visit 1:** publishes at the launch point with speed **5**.
- **Visits 2–51:** adds the binary32 **−0.1** speed operand before
  translating along the fixed launch direction. Visit **51** still
  has positive speed `36290000`; the position words no longer change,
  but the carrier has not stopped.
- **Visit 52:** the next subtraction crosses zero. Speed clamps to
  zero; position does not move. The callback saves an anchor and
  initializes the phase, then queries floor height. The first
  varying-height position is not produced until visit **53**.
- **Visits 53–160:** X and Z stay anchored. Each update adds `0x180`
  to the signed-angle phase and computes height from the saved anchor
  plus `40 × sin(phase)`. Both runs pass the crest and descend below
  their stop height. The countdown continues while bobbing.

Two discarded forks start at the same naturally moving stop inlet.
Lowering only the empty grid's floor fallback from **0** to **−100**
lowers the anchor decay threshold from **150** to **50**. Height still
uses the old anchor on that update; the saved anchor then drops by
**0.125** while above the threshold. This is not a hard output-height
clamp. Changing only the stop RNG input byte selects `0x1000` instead
of `0000`. The callback adjusts anchor height to compensate for the
new initial sine phase without moving the root on the stop visit.
Neither fork replaces the retained run or claims a random distribution.

## Published shape is separate from the carrier root

The same radius-20 sphere descriptor publishes a swept capsule when
the distance between the previous and current centre exceeds **0.5**.
The capsule stores the two actual centres as endpoints, with their
midpoint as its broad centre and radius plus half travel as its broad
bound. Smaller moves keep a sphere at the current centre and add full
travel to its broad bound. Both models have the same observed shape
sequence:

| Effective shape | Visits |
| --- | --- |
| Sphere | 1, 46–52, 86–104 |
| Swept capsule | 2–45, 53–85, 105–160 |

Horizontal flight and vertical bob both use this publication rule.
The swept midpoint is **not** the position a terminal area inherits.
The result joins motion to the shared
[sphere sweep mechanism](retail-code-atlas.md#moving-sphere-attacks-a-swept-capsule-on-the-changed-rebuild),
not to any new accepted HP path.

The receipt matched across O0/O1/O2 modules and an ASan/UBSan fixture.
The earlier Remote geometry receipt reproduced byte-for-byte. Both
installed B tests and the close-only Remote X smoke passed. Python:
**1,168 passed, 129 skipped**.

This replay made no gameplay or extraction changes. The later
[native placement motion opt-in](native-placement-flight-checkpoint.md)
matches carrier motion on supplied inputs. The independent
[swept shape opt-in](native-placement-swept-shape-checkpoint.md)
matches publication on those inputs without binding the retail areas.
Real-stage floor ownership,
changed-rate updates, late expiry, hardware and whole-game parity
are not qualified.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_bomber_flight \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-bomber-flight.json
```
