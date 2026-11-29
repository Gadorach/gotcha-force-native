# Remote terminal areas: receiver broad history

The [broad-history receipt](api-map/gg4e08-remote-broad-history.json)
joins the original helper `80039F6C` to all **80** ordinary receiver
publications at the four [geometry cuts](remote-area-geometry-checkpoint.md).
The original pair inlet is unchanged. All edits below run in discarded
copies and keep broad overlap separate from relation, narrow collision,
and HP writes.

## What the producer and consumer use

- The ordinary sphere and capsule publishers advance the centre
  history from `+0x64` to `+0x70`. At unit scale, the sphere writes
  `centre travel + core radius` to `+0x7C`; the ordinary capsule update
  writes the **square** of `centre travel + local extent length + core
  radius`. The previously qualified capsule initializer writes the
  unsquared bound instead.
- The same-pose republication zeroes centre travel while leaving the
  current centres, endpoints and core radii intact. It changes **78
  of 80** stored broad fields. Reinstating the earlier centre at the
  publisher inlet reproduces all 80 original fields bit-for-bit, even
  when the earlier capsule endpoints are not reinstated.
- Editing history **after** publication changes no direct broad
  verdict. The broad helper reads the current centres and the two
  stored `+0x7C` fields, adds those fields as radii, and compares
  distance to the sum. It does not interpret the capsule kind or take
  a square root of its field. Both fields must be strictly above
  `0.1`; distance equality passes, and the next binary32 distance
  fails in the single-axis control.

## Candidate masks, not HP admission

The full pair reruns substitute only the chosen `+0x7C` field. Narrow
inputs, receiver order, and token history stay as they were.

| Visit | Area | Published | No travel | Capsule square root | Both controls |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2 | 3 | `31B85` | `31B85` | `01800` | `01800` |
| 3 | 3 | `7FB85` | `71B85` | `6F800` | `41800` |
| 8 | 3 | `F7BC7` | `F0BC7` | `F78C3` | `E08C3` |
| 19 | 4 | `30B85` | `30B85` | `20000` | `00000` |

At visit 19 the observed downstream capsule calls number **8, 8, 1,
and 0**, respectively. The lone remaining candidate after taking the
square root is Remote's registry ordinal 17; travel keeps it eligible
for the narrow call, which still misses. All four arms preserve the
three first-area body writes and their tokens at the selected cuts.
No arm gives the second area an HP or token write at visit 19.

The [installed native witness](native-area-origin-reaction-checkpoint.md)
now asserts that its present-pose broad masks match the **both-controls**
column on this layout. That is a candidate-mask comparison, not an
exact match of every shape or an argument that broad history never
matters. The existing portable broad helper matched **326** original
verdicts when given the stored operands; it does not own their lifetime.

There is no new runtime history or squared-radius policy. Nonordinary
geometry, nonzero pair correction, changed rates, and look-cache
publication are not qualified here. Default packages and retail keys
**19/20** remain unchanged.

The O1/O2 source modules, ASan/UBSan fixture and optimized portable
probe agreed. The prior geometry receipt reproduced byte-for-byte.
The installed terminal-sequence smoke passed; Python:
**1,215 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests collision_contact_reset,collider_spawn_step --jobs 1
python3 -B -m tools.analyze.retail_remote_broad_history \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-broad-history.json \
  --broad-probe build/direct/collision_contact_reset
```
