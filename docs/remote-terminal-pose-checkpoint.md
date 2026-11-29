# Remote terminal areas: retained local poses and moving receivers

The [terminal-pose receipt](api-map/gg4e08-remote-terminal-pose.json)
joins actor roots, local poses and lane state to the original
[80 receiver publications](remote-area-geometry-checkpoint.md) at four
pair inlets. It leaves the retained area geometry and HP observations unchanged.

## A held local pose is not held world geometry

| Visit from first X | Sasuke idle sample | Remote idle sample | Tau idle sample |
| --- | ---: | ---: | ---: |
| 2 | 18 | 18 | 25 |
| 3 | 19 | 18 retained | 26 |
| 8 | 24 | 18 retained | 26 retained |
| 19 | 24 retained | 18 retained | 26 retained |

At the sampled post-hit inlets the idle lanes are no longer live.
Their local quaternions, translations and scales remain bit-identical
to the respective last active sample in the table, while the raw
`+0x1CDC` cursor, actor position and grounded adjustment can change.
These reacting bodies select ground mode **3**, not two-foot mode **0**.
The four cuts do not establish every intermediate visit or a hold duration.

By visit 19 the actor roots have moved about **392**, **570** and **539**
units, respectively. Those moving roots still compose the receiving shapes.

## Supplied-pose comparison

The installed clips agree with the selected local quaternions within
**0.000001**; the previous-sample control distinguishes all twelve poses.
Installed Sasuke and Remote local translations are within **0.000008**
units. Tau still differs by up to **7.247 units** in bone-one local Y.
The [Tau idle follow-up](tau-idle-pose-checkpoint.md) traces it to a
source-selected scale on all three joint-one translation axes, not
an added Y offset.

The native diagnostic supplies the original current actor roots and
heading. It projects the installed local sample, the same sample with
the original per-pose Y adjustment, and the exact original local sample
with that adjustment. Even the last comparison can differ by **3.439**
units (Remote descriptor 6 at visit 2). These are not live reaction
replays or complete world-pose matches.

All three projections nevertheless give the same narrow-overlap masks
as the original geometry on its current roots. Keeping the original
receiver bases but translating the roots back to their opening
positions gives a different answer:

| Visit from first X | Original geometric mask | Opening roots only |
| --- | --- | --- |
| 2 | `01000` | `01000` |
| 3 | `41800` | `4D800` |
| 8 | `E0842` | `FFE42` |
| 19 | `00000` | `FFEFB` |

These masks do not represent broad admission, relation, token history,
receiver choice, or HP writes. The counterfactual does not justify a
hit from token 4.

## Tau's distinct receiver root

Pass `80046BD0` recomposes the actor basis at logical bone zero, copies
it to the separate collider frame, then adds the actor's `+0x6D0` value
to that frame's **world Y**. Tau's descriptor 1 reads that frame. The
unedited offset is zero at the four cuts; equality is not an alias.

In discarded copies the fixture raises the **operand** by 16, replays
composition, restores ordinary joint matrices, and republishes without
running pair admission. Only the special receiver centre moves by 16
on Y. Its ordinary slot-3 receiver and bone-zero matrix stay unchanged.

This comparison changed no gameplay, packages, or keys **19/20**.
The later [authored collider root](native-area-collider-root-checkpoint.md)
uses the separate basis without binding any retail descriptor. A
[returning post-hit trace](remote-post-hit-checkpoint.md) now separates
root flight, pose retention and landing on the same loaded layout;
do not infer live native motion or damage admission from these cuts.
The [staged publisher follow-up](remote-pose-stages-checkpoint.md)
isolates the missing joint-12 angles and leg records and reproduces
the receiving geometry on those additional supplied inputs.

The terminal receipt reproduced with ASan/UBSan and GCC `-O2`; the
earlier area geometry receipt reproduced byte-for-byte. Python:
**1,187 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).
Use the installed normal Sasuke, Remote and Tau packages from the
[receiver-binding check](remote-receiver-binding-checkpoint.md).

```sh
python3 -B tools/build_native.py --tests terminal_receiver_pose --sanitize --opt 0 --jobs 1
python3 -B -m tools.analyze.retail_remote_terminal_pose \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/terminal_receiver_pose /path/to/borgs \
  /tmp/opencode/gg4e08-remote-terminal-pose.json
```
