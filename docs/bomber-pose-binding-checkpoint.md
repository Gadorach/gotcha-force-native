# Map Bomber launch slots to native package bones

The [pose-binding receipt](api-map/gg4e08-bomber-pose-binding.json)
joins the [original B initializer](bomber-b-context-checkpoint.md)
to the converted normal record-zero rigs. It verifies **which
matrix to sample**, not whether the authored native pose matches the
original launch frame.

| Source matrix slot | Package logical bone | Time Bomber descriptor | Remote Bomber descriptor | Use in the qualified placement |
| --- | --- | --- | --- | --- |
| 1 | 1 | `000126D8` | `00012C38` | Direction basis for poses 10–12 |
| 4 | 4 | `00012828` | `00012D88` | Point for Remote pose 12 |
| 8 | 8 | `00012988` | `00012EE8` | Point for Time pose 10 and Remote pose 11 |

The offsets are relative to the HSD data block. Both wrappers happen
to use the same order for these slots and the same 20-joint topology.
That is not a general identity between a traversal ordinal and a
logical bone, or a reason to reuse one Borg's pose profile on the other.
Their root and joint descriptor identities differ.
The launch point bones are also distinct from the separate visible
hand-part attachment slots 7 and 11.

## How the join was checked

1. In each of the seven qualified origin cases, the original loaded
   actor's normal wrapper links and order agree with both the relocated
   record-zero descriptor tree and the live SDK joint tree.
2. A fork of that state runs the original body publisher `80056AA8`
   until its body queue call. It copies all **20** logical matrices to
   the matched live joints. A separate control tags the X translations
   of slots 1, 4 and 8; just those three destinations change. No draw
   queue runs and the tag does not drive a placement.
3. The installed package check uses the shared native rig, pose, and
   Borg loaders with exact converted normal assets. The native world
   pose and package bone access retain those identities. A swapped
   wrapper order and the other model's pose profile are both refused,
   even though the slot counts match.

No runtime binding or package defaults changed. A portable placement
still needs distinct point and direction samples from the authorized
pose, including Remote's signed parity route. This checkpoint does
not port the source animation frame, cooldown, remote command,
terminal contact, or graphics hardware.

The later [split launch query](placement-launch-pose-checkpoint.md)
uses these bones in authored release controls, not in the extracted
retail gameplay rows.

All seven publication cases matched across O0/O1/O2. The instrumented
original fixture and installed native check reproduced the receipt
under ASan/UBSan. The preceding B context and placement receipts
reproduced byte-for-byte. Python: **1,132 passed, 129 skipped**.

## Reproduce

Use the opt-in package set from the
[pending-reserve extraction](pending-reserve-checkpoint.md). Build
[`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate),
then run:

```sh
python3 -B tools/build_native.py --tests bomber_pose_binding --jobs 1
python3 -B -m tools.analyze.retail_bomber_pose_binding \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/bomber_pose_binding local/time-bomber-reserve \
  /tmp/opencode/gg4e08-bomber-pose-binding.json
```
