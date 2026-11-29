# Remote key-20 hits: launch, retained pose and recovery

The [post-hit receipt](api-map/gg4e08-remote-post-hit.json) follows all
three existing accepted body hits in the [Remote cascade](remote-area-cascade-checkpoint.md)
through **100 returning visits**. A neutral continuation after the area
cells retire adds no further HP writer. The earlier area geometry and
terminal receiver inlets are unchanged.

## Contact does not move the root

The isolated original pair pass writes each recipient's HP, token,
contact clocks and reaction angles. It does **not** move the root,
set launch velocity, discard the active idle lanes or resample the
local pose. The returning coordinator visit then enters the same lower
state **`0x3E`** and subtype **5** handler (`8005CC00`) for all three
recipients. It clears the idle lanes and seeds velocity while the
actor remains at its old root for that visit.

The replay of the scalar launch leaf (`8005ED38`) reproduces all three
seeds. On these inputs its launch table index is **4**, magnitude
**40**. The original sine and cosine of the negated reaction pitch
split that magnitude into vertical and planar speed. The handler
copies the accepted reaction yaw to the **movement** yaw. Body yaw
remains independent: in discarded first-step controls a quarter-turn
of body yaw alone does not redirect travel, while the same change to
the movement yaw redirects X/Z without changing vertical travel.
The [contact-direction follow-up](remote-area-reaction-checkpoint.md)
now derives those angle words from the accepted area and recipient
roots, independently of body heading and shape-centre overlap.
The [body-heading follow-up](remote-body-heading-checkpoint.md)
joins the separate sector snap and signed turn to the prepared pose
rate, without changing the flight yaw.

## The airborne rule and pose clock are separate

At the supplied unit rate, movement first adds the current velocity
to the root using the retained motion yaw, then advances planar speed
by binary32 **−0.1** and vertical speed by **−1.2**. The comparison uses
the original trig operands and the explicit binary32 product and
addition boundaries. It matches **141** consecutive above-floor
airborne updates across the three bodies. The comparison stops
before the first predicted nonpositive height; it does not replace
the source floor solver.

The local pose initially retains the pre-hit sample while the root
moves. The existing ground mode **3** damps pose velocity by **0.8**
and adds it to *current local Y* rather than carrying the whole prior
adjustment forward. That arithmetic matches **148** mode-3 visits.
The contact gates count 4, 3, 2, 1, 0 independently of the sampled
local hold, pose spring and root flight.
The [authored reacting spring](native-reacting-spring-checkpoint.md)
reuses that arithmetic while native area flight owns the pose,
without binding the original pose-mode clock.

| Recipient | HP removed | Contact visit | Exact airborne updates | Following visits with the initial local pose | Landing handoff | Idle lower state |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Remote | 4 | 2 | 46 | 27 | 49 | 64 |
| Tau | 4 | 3 | 47 | 33 | 52 | 67 |
| Sasuke | 17 | 8 | 48 | 31 | 57 | 72 |

## Landing is a separate observed handoff

In this layout subtype **10** is the first landing handoff. A
nonpositive ballistic height alone does not identify that visit:
Tau crosses the floor-height reference one visit before its handoff.
The sampled handoffs have different Y values. All three then reach
pose ground mode **1** one visit later, stop planar motion by the
third visit, and enter recovery subtype **11** on the eighth. Pose
mode **0** returns on the tenth; ordinary lower idle returns on the
fifteenth. They stay idle with unchanged HP and root positions through
visit 100. These are scoped phase observations, not a portable
landing routine.
The [landing follow-up](remote-landing-checkpoint.md) isolates the
pose-derived collider-height term and the subsequent program-end
gates in this same layout.

No live native reaction, extracted package, damage rule, or retail key
**19/20** was changed. The [portable above-floor step](portable-airborne-reaction-checkpoint.md)
matches the verified numeric branch without owning the pose, collision,
landing or idle return. The four-tick contact gate and the native
presentation-only hold are not movement rules.

The O1 and O2 recompilations reproduced the receipt byte-for-byte,
including with the ASan/UBSan fixture wrapper. The earlier terminal
pose receipt reproduced unchanged. Python: **1,190 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_post_hit \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-post-hit.json
```
