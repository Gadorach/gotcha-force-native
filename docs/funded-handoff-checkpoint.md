# A declared reserve is not an active fighter

The [funded handoff receipt](api-map/gg4e08-world-funded-handoff.json)
joins a real KO debit to the original same-seat Tau → Time Bomber
replacement. It repeats the [previous two-row queue](world-ko-handoff-checkpoint.md)
with the Force gate enabled and **180 Force** at the start.

- The surviving Tau hit leaves 43 HP and **180 Force**. The lethal hit
  requests 14 HP, removes 1, and the returning KO visit debits **90**.
  Neither the HP writer alone nor the archive request debits Force.
- The old Tau's body cells return on visit 63. Its archive owner and
  four view wrappers return before the request for member 504 on visit 65.
  Without the delivered owner, the old generation cannot read input or
  publish receivers.
- After exact declared delivery, the same physical seat advances from
  generation 1 to 2. Time Bomber starts at **220 HP**, stocks **10 / 3**,
  and caches **220** as its *future KO cost*, while the team still has
  **90 Force**. Delivery and startup do not spend that cost. Processed
  input first reaches the new actor on post-delivery visit 83, and ordinary
  receiving shapes publish on visit 140.

The source selects no winner through these boundaries. The queue was explicitly
declared; the balance did not create the reserve or pay for entry. The disc
request is still a hard cut; the witness does not emulate physical I/O.

## Native preparation boundary

[`BattleReservePreparation`](../engine/gameplay/battle_reserve_preparation.hpp)
provides a checked body-preparation path for one exact declaration in a
two-seat Force trial. It is not a live replacement API.

| Boundary | Native disposition |
| --- | --- |
| Declare | Before the first tick, pin the round, outgoing seat and exact parsed reserve definition. No new actor slot. |
| Reach the refusal | Require `continuation-required`, a recorded KO on that seat, its old definition still bound, and nonzero Force on both teams. The surviving seat, a post-hoc declaration, a stale round or an exhaustion win does not authorize preparation. |
| Prepare body | Accept only the declared normal grounded melee package and its bounded model, rig, pose and motion roles. Use the shared Borg loader on a detached object. A foreign definition, partial delivery or duplicate successful preparation is refused. No texture upload or pose publication. |
| Release and commit | The [owned-body trial](owned-body-retirement-checkpoint.md) returns presentation. The [gameplay retirement trial](gameplay-seat-retirement-checkpoint.md) uses that separate receipt to vacate the old seat. Commit remains unimplemented. A prepared body is not an owner return or a generation advance. |
| Resume | **Not implemented.** A new generation must have its own action/stock/history state and readiness. Input and receiving publication stay separate. Do not carry slot-indexed effects or input into the successor just because a physical seat number matches. |

The installed native test uses the actual normal Tau and Time Bomber
packages. It reaches the authored Force refusal, then prepares Time
Bomber's body. The round stays frozen with two slots and the defeated Tau
still owning seat 1. No native input, HP, stock, collision, actor generation,
or gameplay clock is published for the reserve. Positive Force does not
open a replacement path by itself. The existing desktop refusal stays in
force.

The [native release audit](reserve-release-audit-checkpoint.md) verifies
which old owners remain at this refusal. Prepared body data is still
not authority to retire them.

All 36 source observations matched across O0/O1/O2, and the earlier
handoff, Force result and match-end receipts reproduced byte-for-byte.
The installed reserve preparation and two native regression tests
passed under sanitizers.

## Reproduce

Generate the [Tau accounting package set](ko-force-accounting-checkpoint.md),
which also includes the normal Time Bomber melee package. Then:

```sh
python3 -B tools/build_native.py --tests battle_reserve_preparation --jobs 1
build/direct/battle_reserve_preparation --installed local/tau-ko-force
```

Build `retail_dual_scene_entry_fixture.cpp` with the
[phase fixture flags](retail-code-atlas.md#shared-action-gate), then combine
the original and native observations:

```sh
python3 -B -m tools.analyze.retail_funded_handoff \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/battle_reserve_preparation local/tau-ko-force \
  /tmp/opencode/world-funded-handoff.json
```
