# Normal type-4 Dragon flight cohort

The [receipt](api-map/gg4e08-dragon-air-cohort.json) tests Cyber Death,
Cosmic, Cyber, Machine, Space, and Mechanical Dragon. Together with
the [first six Dragons](live-dragon-air-checkpoint.md), this covers
all 12 exact normal roster actors whose static movement candidate is
type 4. The scheduled opening confirmed movement type 4 and meter
policy 1 on each. Other Dragons and alternate forms are not included.

The six additional actors use the same three inputs on the original
`st42` grids: a grounded flick, held jump followed by release, and held
jump followed by an airborne directional flick. The grounded flick
walks without a charge and returns to idle on visit 111. The other
two trials select takeoff on 1, select ascent on 51, and first charge
on 52. The air flick selects wind-up on 56 without paying. Dash
handoff charges on 81, seven visits earlier than in the first six.

| Additional normal Dragons | Takeoff / ascent / handoff / dash costs | Active dash charges | Recovery begins | Dash floor contact / idle |
| --- | --- | ---: | ---: | --- |
| Cyber Death, Cyber | 100 / 25 / 200 / 15 | 31 | 113 | 141 / 253 |
| Cosmic | 100 / 25 / 200 / 15 | 31 | 113 | 142 / 254 |
| Machine, Mechanical | 150 / 50 / 200 / 25 | 31 | 113 | 141 / 253 |
| Space | 100 / 25 / 200 / 15 | 16 | 98 | 127 / 239 |

Cosmic and Space return from dash recovery to ordinary fall before
contact; the other four land directly from recovery in this layout.
Across both flight trials, landing clears the airborne cache one
visit after contact, and the first refill follows on the next visit.
For the straight fall, all six contact on 194 and start refilling on
196. Machine and Mechanical start at 6,950 and need two increments
to reach 10,000; the other four start at 8,450 and need one.
The straight-fall trial remains in the landing selector through 260,
even though each dash trial returns to idle.

The straight fall publishes two actor-owned attack shapes starting
on 151 for the Cyber and Machine pairs, or 159 for Cosmic and Space.
Neither actor loses HP in this layout. That establishes publication,
not wing descriptors, hit amount, or history for these six.
The [separate fall-contact trials](dragon-fall-cohort-checkpoint.md)
identify both wing hits for these exact models and observe Cosmic's
re-hits against an airborne Sasuke.

The shared portable meter helpers match **4,680 additional visits
and 555 additional charge calls**, using exact archived costs and
the cache and rate sampled at the original calls. The count byte
stays zero despite the archived `09F = 5`. Across the 12 normals,
the evidence supports shared meter accounting, not shared timing,
trajectory, pose, attack behavior, or a native type-4 controller.
No gameplay or package defaults change.

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced byte-identical receipts. The first Dragon flight-meter
receipt regenerated unchanged.
Python unit discovery: **1,324 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests live_dragon_air_meter --jobs 1
python3 -B -m tools.analyze.retail_dragon_air_cohort \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_dragon_air_meter /tmp/opencode/dragon-air-cohort.json
```
