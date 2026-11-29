# Join Remote Bomber's published receiver shapes and area roots

The [geometry receipt](api-map/gg4e08-remote-area-geometry.json) follows
the existing [loaded Remote cascade](remote-area-cascade-checkpoint.md).
It joins the paid B placement cuts to the actual two key-20 roots and
checks all **20** body descriptors at four ordinary pair inlets. No
actor, pose, stock, token or shape is edited in the retained run.

## Which shapes are hit

The registry contains nine shapes each for Sasuke and Remote, and two
for Tau. Eight are capsules. All 20 match their normal AFS descriptor,
role word and matrix selector. Tau's descriptor 1 uses the separate
`0x80` root matrix, not logical bone 0.

| Visit from first X | Token | HP write | Original receiver |
| --- | --- | --- | --- |
| 2 | 3 | Remote self, **4 HP** | Sphere descriptor 10, matrix slot 5 |
| 3 | 3 | Allied Tau, **4 HP** | Sphere descriptor 2, matrix slot 3 |
| 8 | 3 | Opposing Sasuke, **17 HP** | Sphere descriptor 12, matrix slot 9 |
| 19 | 4 | None | Eight broad candidates, no geometric narrow overlaps |

The three hit descriptors come from the receiving side at the original
amount call and are joined to the already-verified HP writes. The
extra geometric masks are **not** pair admission: other overlapping
shapes can be excluded by relation or an already-consumed token.

Across **80** publications, the archive-local centres and capsule
endpoints transformed by their actual published matrices agree within
**0.0001** units; each core radius matches exactly at the observed
actor scale of 1. The separately stored broad fields agree within
**4 binary32 ULPs**, including the squared capsule update. Visit 3
keeps visit 2's centres and endpoints as history. Pair displacement
is zero at these inlets, so this does not qualify nonzero correction.
The [broad-history follow-up](remote-broad-history-checkpoint.md)
verifies that the actual consumer adds the squared capsule field as a
radius, and compares the effects of centre travel and field units separately.

## The areas are not at the launch points

Before each placement initializer reaches its first random call, pose
**12** uses point slot **4** and negative signed direction, and pose
**11** uses point slot **8** and positive direction. Both directions
come from slot **1**. The original B visit leaves each parent at its
launch point with speed **5** and countdown **600**.

On each sampled positive-speed movement visit the first carrier adds
the key-3 speed step `BDCCCCCD` (approximately **−0.1**) to its binary32
speed before moving along its unchanged signed direction. The reference
matches all five successive updates of the first carrier and the
sibling's position and speed after five updates. The first parent's
root before X and the sibling's root at its zero-HP write become the
corresponding area centres with no extra position offset.
A constant-speed comparison from the *same original point and
direction* puts each area **1.5 units** farther along its path. This is
an operand comparison, not a claim that the alternate position changes
the outcome or that native and original release poses match.

## What stays unbound

No native gameplay or extraction changes. Keys **19/20** remain
unbound. The [authored pose receiver](native-placement-area-receiver-checkpoint.md)
does not yet carry the original descriptor flags, special root binding
or strict capsule tangency. The native B proxy still uses constant
speed. The [loaded flight follow-up](bomber-flight-checkpoint.md)
checks the stop and early bob separately for Time and Remote.
The [receiver binding follow-up](remote-receiver-binding-checkpoint.md)
joins normal joint identities but finds different installed Remote
launch points and directions on the authored clocks.
The [damage follow-up](remote-area-damage-checkpoint.md) joins the
selected receivers to the ordered amount inputs and HP writer without
changing publication or admission.

The same receipt reproduced across O0/O1/O2 recomp modules and
an ASan/UBSan fixture. The prior narrow replay reproduced byte-for-byte.
Python: **1,164 passed, 129 skipped**. This tests a bounded loaded layout,
not live arena flight, changed-rate
motion, original hardware or whole-game equivalence.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_area_geometry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-area-geometry.json
```
