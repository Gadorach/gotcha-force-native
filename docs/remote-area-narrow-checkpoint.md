# Remote Bomber's second area misses in narrow collision

The [loaded replay](api-map/gg4e08-remote-area-narrow.json) follows both
admitted branches of the [Remote sibling cascade](remote-area-cascade-checkpoint.md).
The sibling reaches zero HP after two paid B placements and the first real X.
On relative visit 6, either zero HP or a fresh X requests the second key-20
area. Neither branch changes the earlier return schedule.

## The ordinary pair pass

The second area publishes on visits **7–22**, with token **4**. On each
visit, four Sasuke and four Remote receiving descriptors pass both the
relationship helper and the broad overlap test. No Tau descriptor passes
both. The ordinary pair loop sends all eight candidates to the
**sphere–capsule** kernel `80030A3C`, not the sphere–sphere kernel
`80030500`. Re-execution on the prepared scratch operands captured at
each actual kernel call rejects all eight. The result holds even at the
saturated radius of **387.5**: broad overlap is not capsule contact.

| Control | Original result |
| --- | --- |
| First area, visit 8, both arms | Token **3** reaches the sphere–sphere kernel for a Sasuke descriptor. The kernel accepts; the same visit removes **17 HP** (180 → 163). Its preceding capsule candidate misses. |
| Second area, visits 7–22, both arms | **256** narrow capsule misses across **32** publication visits. No body HP writes. |
| Discarded geometry-only fork, visit 19, no fresh X arm | Move only the second area's current and previous published sphere centres to a Sasuke capsule endpoint. Keep the radius, receiver pose, lists and tokens. Token **4** now reaches the original amount and HP writer once for Sasuke: **17 HP** (163 → 146). |

The fork retains Sasuke's earlier hit history. This rules out a blanket
second-area or previous-hit veto **in this inlet**. The retained runs
never move a shape or edit a live token. Visit numbers are coordinator
visits, not display frames.

## Native boundary

This replay made no gameplay or extraction changes. The later
[authored pose receiver contract](native-placement-area-receiver-checkpoint.md)
can query declared spheres and capsules but does not bind the loaded
scene's descriptors. Keys **19/20** stay unbound. Do not add a special
second-area exclusion.
The [loaded geometry follow-up](remote-area-geometry-checkpoint.md)
identifies the three hit descriptors and traces both actual area
centres from the paid launch points through original deceleration.

The receipt matched across O0/O1/O2 recomp modules and an ASan/UBSan
fixture. It validates the **251** previous coordinator visits as well as
the added narrow observations. The previous Remote policy and cascade
receipts reproduced byte-for-byte. Python: **1,160 passed, 129 skipped**.
The layout, pad and stage boundaries
are the same as in the cascade; this does not qualify full-stage play,
presentation, hardware or whole-game parity.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_area_narrow \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-area-narrow.json
```
