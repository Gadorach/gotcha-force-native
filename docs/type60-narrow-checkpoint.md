# Patra swept-pair narrow geometry

The [narrow receipt](api-map/gg4e08-type60-narrow.json) follows
the [selection checkpoint](type60-selection-checkpoint.md) on the
same seven key-0 visits. It uses discarded copies of the captured
scratch shapes. Stripping the added observations leaves both prior
selection reports byte-identical.

| Original narrow route | Tests | Accepted | Matched geometry |
| --- | ---: | ---: | --- |
| Sphere/capsule `80030A3C` | 9 | 9 | 9 sweep-axis projections and 9 contact points |
| Nonparallel capsule/capsule `80031E50` → `80038C00` | 28 | 3 | 56 closest-axis points and 3 contact points |

Every sphere candidate used the sweep end as its projected point.
Its contact lies on the sphere surface toward that projection. The
capsule route instead solves for a point on each axis, then places
the contact on the receiver's surface toward the attack-axis point.
Both use the core radii, not the broad-phase bound.

Portable C++ matched all **37 decisions**, **65 axis points** and
**12 contact points**. It then ranked only the candidates that its
own geometry admitted, matching all 12 score words and all seven
selection outcomes, including the three winners (descriptors 10,
9 and 12). The receipt supplies the original segment directions
and unit vectors; it does not validate how those vectors were built.

The code shares the nonparallel segment solver with visibility
and the sphere/capsule test with the existing G-Red probe. Detached
native controls guard single-root precedence, strict sphere
fallback tangency, inclusive capsule tangency and refusal of
parallel or degenerate capsule inputs. Those controls are not live
Patra cases. No native broad bound, default move, or package binding
changes. Lock loss, carrier normalization, and the type-33 effect
lifetime remain separate.

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced identical receipts. The carrier selection, visibility
segment and G-Red swept-pair regressions passed in both builds.
Python unit discovery: **1,261 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests carrier_narrow,carrier_selection,collider_visibility_segment,normal_gred_beam_sasuke_swept_pair --jobs 1
python3 -B -m tools.analyze.retail_type60_narrow \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/carrier_narrow /tmp/opencode/type60-narrow.json
```
