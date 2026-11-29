# Applied size and the downward step limit

The [scaled ledge comparison](api-map/gg4e08-scaled-ledge.json)
uses the unmodified 100-unit `st42` ledge from the
[natural walk checkpoint](natural-ledge-checkpoint.md). It loads
normal Claw Robot (`0400/0`) and Machine Red (`0600/0`) and walks
each from an original stage slot. The unit-scale controls, growth
and shrink runs all use returning world visits, with no root,
velocity, or ground-state injection.

The size runs supply a signed request to original consumer
`800681E4`: **+1** for Claw Robot and **−2** for Machine Red.
These are the request magnitudes from the
[type-60 replay](retail-code-atlas.md#type-60-size-changes-receiver-mask-scene-consumer-and-expiry).
They exercise neither a live caster nor a new contact-to-size
binding. The consumer selects a target and arms timer 900 but
does not write applied scale. The ordinary actor visits then
run the size ramp and the normal walk without a forced selector.

| Subject | Unit-scale step limit | Settled size and limit | Actual crossing change |
| --- | ---: | --- | --- |
| Claw Robot | 80 | `B4 ≈ 1.4`, limit 112 | Keep Y=110 → accept Y=10 |
| Machine Red | 140 | `B4 ≈ 0.7`, limit 98 | Accept Y=10 → keep Y=110 |

The comparison is at the crossing, not at the same time in each
run. Claw Robot crosses on visit **28 → 19** with settled growth;
Machine Red crosses on **11 → 15** with settled shrink.

## Refresh ownership

The source visit calls the dimension producer `80055DCC` before
the size-ramp call. The walk consumes `+0x674` from that refresh:
`binary32(class coefficient × B4 at refresh)`. It does **not**
recompute the limit from the later applied scale or the target
`B8`. The observed unit and settled controls agree on both actors,
but requests near the edge separate these three values.

Machine Red's decisive crossing is visit **13**. The refresh
sees `B4 ≈ 0.75`, so the walk consumes **≈105** (`42D1FFFF`).
By the walk, the size ramp has already reached `B4 ≈ 0.70`.
Recomputing there would give **98** and keep Y=110. The original
walk instead snaps to 10. The next visit refreshes to 98, after
the snap, and does not select ordinary fall on that visit.

For Claw Robot, a request on the crossing visit leaves the
consumed limit at **80**, despite a target of **112**. Even the
near-boundary arm's newer applied scale (`3F9FFFFE`) would yield
a limit just below **100**, not an equality snap.

The portable comparison checks **112** supplied dimension words
and **eight** actual crossing verdicts using the shared
[strict support-step comparison](../engine/gameplay/character_support_step.hpp).
This does not add a native size owner, add an animated collider
transfer, or change any existing package. The authored
`ground-drop-limit` row remains a constant. The result does not
infer the rest of the roster's live contact behavior or the
original size effect's render and lifetime pipeline.

The [loaded Patra/Sasuke follow-up](live-type60-checkpoint.md)
joins an ordinary X input, zero-HP contact, and the separate
size consumer to the growth of a live receiving sphere.
The [native authored refresh follow-up](native-scaled-support-checkpoint.md)
checks the two size samples on the same crossing visit. It
does not bind either retail actor's dynamic support.

GCC `-O2` and Clang ASan/UBSan passed the portable step tests.
Their O2/O1 source comparisons produced the same receipt
byte-for-byte; the earlier unscaled natural ledge receipt was
unchanged. Python unit discovery: **1,231 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests scaled_support_step,character_support_step --jobs 1
python3 -B -m tools.analyze.retail_scaled_ledge \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/scaled_support_step /tmp/opencode/scaled-ledge.json
```
