# Remote area receivers: exact rig identity, separate hit gates

The [receiver binding receipt](api-map/gg4e08-remote-receiver-binding.json)
joins the [loaded Remote geometry](remote-area-geometry-checkpoint.md)
to the installed normal rigs for Sasuke, Remote Bomber and Tau. All
**60 logical joints** match the record-zero descriptor, wrapper order,
and links for their own live source view. The same identities load
through the native rig validator; a different 20-slot rig's pose
profile does not bind.

**19 of the 20 receiving descriptors** select a normal logical joint.
The remaining descriptor is Tau's descriptor 1 with selector **`0x80`**.
It does not select bone zero. In discarded copies of the loaded visit-3
pair inlet, tagging bone zero leaves this receiver unchanged. Tagging
the separate source root matrix at actor `+0x1AA4` moves it 16 units
along X without moving Tau's slot-3 receiver or changing the registry.
This identifies a separate basis; it does not qualify its behavior
under arbitrary movement, rotation, or scale.

## Publication is not admission

The masks below use the same **20** body registry ordinals, least
significant bit first. The helper probes run before pair visitation;
the last two columns count actual kernel calls for the specified area.
No mask is a count of HP writes.

| Visit from first X | Area token | Relation eligible | Broad overlaps | Sphere calls | Capsule calls |
| --- | --- | --- | --- | --- | --- |
| 2 | 3 | `FFFFF` | `31B85` | `01000` | `00B85` |
| 3 | 3 | `C01FF` | `7FB85` | `40000` | `00185` |
| 8 | 3 | `001FF` | `F7BC7` | `00002` | `00001` |
| 19 | 4 | `FFFFF` | `30B85` | `00000` | `30B85` |

Previously hit bodies leave the relation mask for token 3 without
losing their published descriptors. A fresh token 4 restores
eligibility in this layout, but the eight capsule tests still miss.
In a separate visit-3 fork, setting only Tau's actor-owned target
mask bit `0x02` removes both Tau descriptors from relation eligibility
and suppresses its **4 HP** hit, with the receiver registry unchanged.
The descriptor role words in the receipt are evidence, not new native
flags to copy or a replacement for the actor's state.

## Installed release comparison

With the same declared starting roots and B edges, the normal Remote
package selects bones **4** and **8** for the two payments and bone
**1** for both directions. The slots agree; the live samples do not.

| B press | Original initializer | Native paid marker | World-point difference | Travel direction in this layout |
| --- | --- | --- | --- | --- |
| First | Visit 1 | Visit 2 | 56.787 units | Original −X; native approximately −Z |
| Second | Visit 6 | Visit 7 | 65.749 units | Original +X; native approximately +Z |

The native observation uses a genuine paid marker and current bound
pose. It leaves its authored animation and heading clocks in place;
it is not a resume of original actor state. These data do not isolate
how much of the difference is due to phase, body heading, or the
composed launch basis. Current receiver world poses are still
unmatched. Do not correct these two samples with a global yaw or
offset and then claim the original area layout.

No engine gameplay or extraction changes. Keys **19/20** stay
unbound. The [launch basis follow-up](remote-launch-basis-checkpoint.md)
isolates heading and sampling at the authorized markers; it does
not bind receiver sampling or terminal overlap.
The [terminal pose follow-up](remote-terminal-pose-checkpoint.md)
checks installed clip inputs at the original pair inlets and isolates
Tau's separate world-Y collider operand.

The receipt reproduced across O0/O1/O2 original modules and an
ASan/UBSan fixture using the installed native check. The earlier
geometry and Bomber pose-binding receipts reproduced byte-for-byte.
Both installed B controls and the swept-flight headless smoke passed.
Python: **1,172 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).
Use the unchanged normal installed Remote B package (the close-only
X opt-in is also accepted), Sasuke and Tau.

```sh
python3 -B tools/build_native.py --tests bomber_placement_launch --sanitize --opt 0 --jobs 1
python3 -B -m tools.analyze.retail_remote_receiver_binding \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/bomber_placement_launch /path/to/borgs local/content/native-battle-mvp-v1 \
  /tmp/opencode/gg4e08-remote-receiver-binding.json
```
