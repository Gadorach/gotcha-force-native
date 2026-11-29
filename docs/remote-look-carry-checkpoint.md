# Remote terminal poses: who writes the joint-12 cache

The [look carry receipt](api-map/gg4e08-remote-look-carry.json)
follows the three loaded normal bodies over visits **1–19** from the
first X. It joins **57 ordinary publishers** and **three post-hit
publishers** to the unchanged [post-hit](remote-post-hit-checkpoint.md)
and [terminal-stage](remote-pose-stages-checkpoint.md) receipts.

## Ordinary and late writes are distinct

1. The completed visit's angle cache reaches `80059100 → 80059F5C`.
   That prefix uses the actor's configured joint list, which includes
   joint **12** for all three observed bodies. It damps the cached
   angles on 13 visits, using **0.9** at the measured unit pose rate.
   The other 44 visits bypass damping. The directly replayed prefix
   output is the next ordinary publisher's input.
2. The publisher composes the current matrices with those angles.
   Only **afterward**, the `80047904` look tail either damps at **0.96**
   or calls `8006C728` for row 0, joint 12, reference joint 3, mode 2.
   None of these writes changes the just-published matrices. The
   signed heading gate excludes both endpoints of `±0x5000`.
3. On the three accepted hits, `8002C6C0 → 8005C290` resets the
   angle cache before `8002C888 → 800466DC` republishes the hurt body.
   The late look tail then owns the completed cache. Replaying the
   scoped reaction entry establishes the reset boundary, not the
   individual store instruction inside it.

For Remote on visit **2**, the previous pair `0901/E793` damps to
`081A/EA05`, which the current receiver uses. The ordinary look tail
writes `08F5/E793`. The accepted hit clears that pair, and the late
publisher's look tail writes `01BA/FB4A`. Visit 3's prefix bypass
carries `01BA/FB4A` into the next ordinary pose. Allied Tau follows
the same reset-and-publish sequence on visit 3. Sasuke's visit-8 late
publisher is real even though the angles stay zero.

## Discarded controls

At Remote's ordinary look call on visit 2, either blocking aim with the
behavior low bit or removing the target produces the same `07C7/EAE7`
decay result. The targetless route still calls the aim helper; explicitly
skipping look leaves `081A/EA05` untouched.

In a separate fork, clearing only Remote's **completed visit-1 cache**
leaves the next root, local pose, and registry identity unchanged.
It changes exactly joint 12's world matrix and its receiving centre,
by **3.438225466 units**. The fork stops at the pair inlet without
testing hit admission or writing HP.

## Scope

The numeric comparison uses the original four quantized aim-angle
outputs and the qualified actor-data row. It does not qualify a native
target producer, inverse transform, arctangent, or live cache owner.
The [Tau idle follow-up](tau-idle-pose-checkpoint.md) isolates the
remaining local-Y difference separately. Actual release/receiver timing
remains open. No runtime behavior or retail keys **19/20** changed.
The [look-inlet follow-up](remote-look-inlets-checkpoint.md) qualifies
the target snapshot and exact reset leaf, and reproduces the cache
words with the portable inverse and angle calculation on supplied poses.

The O1/O2 source modules and ASan/UBSan reproduced the same receipt.
The prior post-hit receipt reproduced byte-for-byte. Look-tail and
airborne native controls passed. Python: **1,206 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_look_carry \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-look-carry.json
```
