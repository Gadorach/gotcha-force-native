# Original Patra turn and contact-root correction

The [receipt](api-map/gg4e08-type60-turn-contact.json) adds
read-only cuts to the same four
[original type-60 flight routes](type60-flight-checkpoint.md).
Filtering the extra cuts leaves both prior source reports
byte for byte. No target, pose or collision outcome is supplied.

## Scheduled turns

The turn helper uses the current locked shape centre minus the
carrier root. It normalizes the incoming heading, obtains the
angle from the clamped cosine and the axis from the cross
product, and rotates by at most **3 degrees**. The wrapper
normalizes and rescales again before applying the displacement.
The **11** observed turns
are all below the cap (largest about **2.629°**). The capped
case is an authored numeric control, not a live saturated turn.

The portable comparison supplies the observed normalized
heading, cross axis and cosine. It matches the float words
for the applied angle and the pre-normalization direction to
within **0.000002 per component**. This is not an exact
implementation of the original normalization, matrix estimator
or target solver. The parallel-axis fallback is not admitted
by the comparison.
The [normalization follow-up](type60-normalization-checkpoint.md)
derives the cosine and cross axis from the source heading and
target length and exercises the cap and fallback in detached controls.

## Selected pair changes the root before the HP writer

| Route | Visit | Aim lock | Accepted receiver |
| --- | ---: | ---: | ---: |
| `st42` grounded | 36 | Descriptor 7 | Descriptor 10 |
| `st42` jumping | 41 | Descriptor 7 | Descriptor 9 |
| `st03` ledge | 36 | Descriptor 7 | Descriptor 12 |

At contact the carrier has an ordinary swept shape (kind 2).
Let **P** be the pair solver's selected point, **E** the old
sweep endpoint and **D = P − E** in binary32. The pair pass:

1. adds **D** to the sweep endpoint;
2. adds **D** to the carrier root at call `8002DE90`;
3. adds **½D** to the shape's broad centre at call `8002DEB0`.

The carrier root is already corrected when the ordinary HP writer
receives **zero**. All three sets of shifted coordinates match
word for word, and the completed world retains that root. In
these samples the pre-contact root happens to equal the sweep
endpoint; they remain separate fields. The comparison takes
the selected point as an input and does not reproduce the
source pair selection or authorize contact from a lock.
The [selection follow-up](type60-selection-checkpoint.md) keeps
the live narrow decisions and ranks their actual operands
without conflating the rank point with the selected contact point.

There is no runtime or package binding in this checkpoint.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. Python unit
discovery: **1,255 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests carrier_turn_contact,carrier_flight_math --jobs 1
python3 -B -m tools.analyze.retail_type60_turn_contact \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/carrier_turn_contact /tmp/opencode/type60-turn-contact.json
```
