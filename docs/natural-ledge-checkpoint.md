# Natural walk across a 100-unit st42 ledge

The [comparison](api-map/gg4e08-natural-ledge.json) follows two
archive-loaded normal actors across the same real edge on unmodified
`st42` collision grids. The original explicit placement slots put a
declared start at `(3920, 110, -950)`. After opening, a supplied
left-direction packet (`0x00010000` held, stick X `−32`) drives the
ordinary turn and walk callbacks. Neither actor's root, state, pose,
velocity or ground flags are seeded after construction.

The east platform ends at X **3802.643555**; the sampled plane
falls from **110 to 10** at the crossing. The neutral controls
stay on the platform. The same analog byte without the held
direction bit does not start walking. These are processed input
packets, not a claim about physical controller polling.

| Normal Borg | Original crossing | Next visit and return |
| --- | --- | --- |
| Gatling Gunner (`0102`) | Visit **21**: X `3810 → 3800`, Y stays 110, cache still grounded; limit 40 | Visit **22** selects ordinary fall. Static contact on **40**, neutral on **66**, fresh direction on **67**. |
| Machine Red (`0600`) | Visit **11**: X `3812 → 3800`, Y becomes 10, cache stays grounded; limit 140 | No ordinary fall. On **12** the actor pass is still at Y=10, but the completed world pass moves the body to Y≈109.882. Neutral on **22**, fresh direction on **23**. |

Both moved arms and controls run returning world visits with unchanged
HP. The actor-pass fork records the before/after floor queries. Comparing
it to the resting end of that same visit distinguishes Machine Red's
walk-step snap from a later world correction. The latter's exact
writer and the original body/scene projection are not reproduced.

## Native scope

An authored normal animated `grounded-v1` package can declare
`ground-drop-limit=40` or `ground-drop-limit=140`. The row uses the
strict shared step band on the floor at the **accepted** X/Z.
It does not widen the upward step, alter the contact sweep, or
provide support authority to dashes, flight, pulls or recovery.
The world binds its terrain at start and refuses a different provider.

On the same original grids and supplied crossing endpoints, the
native option keeps Y=110 and leaves the floor for 40, or snaps
to 10 and stays grounded for 140. The live authored duel crosses
on tick **17** with an independently moving opponent: default/40
fall, while 100 (equality)/140 snap. Peer truncation and the old
climb rule stay intact.

This is the portable **threshold**, not the original walk, fall,
landing, pose, or world-tail clock. Native ground contact can mark
physical departure on the crossing visit rather than waiting for
the next original actor gate. No default package or retail ID
selects the row automatically.
The [explicit extraction follow-up](installed-ground-drop-checkpoint.md)
tests these limits on the exact two generated normal packages.
The [eight-Borg follow-up](ledge-cohort-checkpoint.md) expands the
unit-scale source and native endpoint comparisons without changing
which packages the opt-in installs.

GCC `-O2` and Clang ASan/UBSan passed the live drop, portable stage
and reserve tests. O2/O1 source modules and the two native builds
produced byte-identical receipts; the preceding static support
receipt was unchanged. Python unit discovery: **1,225 passed,
146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests native_ground_drop_limit,portable_stage,battle_reserve_preparation --jobs 1
python3 -B -m tools.analyze.retail_natural_ledge \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_ground_drop_limit /tmp/opencode/natural-ledge.json
```
