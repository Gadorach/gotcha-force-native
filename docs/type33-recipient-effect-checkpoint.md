# Patra's allocated recipient effect

The [type-33 receipt](api-map/gg4e08-live-type33.json) follows
the original grounded and jumping `st42` Patra X hits. Both arms
load the same normal common model archive. One offers a class-2
cell immediately before the already qualified contact; the other
offers none. The original X input, contact, recipient and scale
request are unchanged. Earlier unrelated visuals do not have
access to the offered cell.

Separating the visual allocation and lifecycle leaves identical combat
reports for all **222** returning visits, including carrier
motion, hit token, recipient lease and core collider. The first
189 visits also reproduce the prior [unfunded cast](live-type60-checkpoint.md).
The ordinary zero-HP writer still leaves Sasuke at 180 HP and
does not award damage credit.

## Effect lifetime

| Event | From contact | Grounded | Jumping |
| --- | ---: | ---: | ---: |
| Request `(1, 1)` allocates a cell and three descriptors | 0 | 36 | 41 |
| Initialize model 12 and start the delay | +1 | 37 | 42 |
| Model 12 stops; two model-13 parts start | +16 | 52 | 57 |
| Last parts stop; phase 2 still has the draw flag | +30 | 66 | 71 |
| Phase 3 clears the draw flag but keeps all resources | +31 | 67 | 72 |
| Original unlink returns the cell, three descriptors and part backing | +32 | 68 | 73 |

The parts retain their model bindings after playback ends.
The type-3 wrapper and its heap allocation are still held
when drawing is disabled and are released on the next visit.
The **carrier** returns at contact +3, long before the effect.
The **recipient size lease** still has **868 visits** when the
effect returns. None of those lifetimes is inferred from another.

The effect snapshots the struck actor's current **joint 1**
with local offset **`(0, 20, 0)`** on its first callback. The
sampled scale is the recipient's current **1.05** times its
visual factor **1.0**, not the 1.4 size target. The anchored
root and scale remain unchanged for the rest of both effects.

The portable test reproduces both socket/scale results and
all **73** effect timing states after allocation. It does not
allocate retail model resources, render the effect, verify
another cast key, or install a default package binding.
Further reuse of the returned cell is not qualified.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. Carrier flight math and
live size consumer regressions passed in both builds. Python unit
discovery: **1,271 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests recipient_effect,live_size_consumers --jobs 1
python3 -B -m tools.analyze.retail_live_type33 \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/recipient_effect /tmp/opencode/live-type33.json
```
