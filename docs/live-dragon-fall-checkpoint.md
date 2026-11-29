# Live Dragon fall contact

The [flight-meter checkpoint](live-dragon-air-checkpoint.md) found two
Dragon-owned attack shapes during a straight fall after releasing jump.
The [contact receipt](api-map/gg4e08-live-dragon-fall.json) follows both
shapes across all six exact normal Dragons on the original `st42`
collision grids. Only the starting layout changes. The normal world
then advances the actors, shapes, and contact handler; there is no
attack button, injected overlap, or substituted damage record.

| Normal profile | Models | Wing step 11 | Wing step 10 |
| --- | --- | --- | --- |
| `p060` | Flame, Plasma, Blizzard | Visit 189, 44 HP | Visit 187, 44 HP |
| `p061` | Fire, Thunder, Ice | Visit 185, 22 HP | Visit 183, 22 HP |

Each close layout selects a different wing against Sasuke (`000a`).
The live amount call identifies both the attacking wing and the
receiver body shape. A single HP writer reduces Sasuke from 180 to 136
or 158; the Dragon's damage credit equals the HP removed. The distant
control publishes both shapes but reaches neither the amount helper nor
the HP writer. These are original scheduled visits, not a native combat
match.

Both wings are attached to group 6, steps 11 and 10, and share one
amount record per profile. The record's raw power is 50 for `p060`
and 25 for `p061`; those are not the HP amounts. The archived spheres
have radii 250 and 125, respectively. The first world publication on
visit 141 is spherical; the next update publishes swept capsules.
The Dragon's actor token changes on visits 141, 142, 171, and 172.
The admitted hits for both wings use token 4. This does not
establish a per-fall hit cap or what happens if contact spans a token
change for these six. The [second cohort](dragon-fall-cohort-checkpoint.md)
shows what happens in two Cosmic Dragon trials where contact does
span token changes.

| Layout | Floor contact | Both shapes leave; airborne cache clears | Meter refills |
| --- | ---: | ---: | ---: |
| Distant | 194 | 195 | 196 |
| Both close layouts | 199 | 200 | 201 |

The layouts are controls for contact and wing selection, not for
identical trajectories. The five-visit difference is an observation,
not proof that a hit alone delays landing. No further HP write occurs
through visit 260. No native controller, automatic attack, hit history,
or package default changed.

GCC with the O2 source module and Clang ASan/UBSan with the O1 module
produced byte-identical receipts. The earlier Dragon flight-meter
receipt regenerated unchanged.
Python unit discovery: **1,321 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_live_dragon_fall \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/live-dragon-fall.json
```
