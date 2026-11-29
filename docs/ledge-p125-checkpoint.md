# Normal p125 short ledge and step alignment

The [p125 receipt](api-map/gg4e08-ledge-p125.json) compares
normal Angel Nurse, Angel Rescue, Nao, and a separate Sasuke
control on the same unedited `st03` ledge at Z = 4100.
All four have a live 40-unit drop limit. Neutral and
analog-only inputs do not move them off the upper plane.

| Starting X | p125 takes | Sasuke takes |
| ---: | --- | --- |
| 997 | Slope at Y ≈ 47.896; snaps and stays grounded | Full Y=50 → 5 drop; falls |
| 993 | Full Y=50 → 5 drop; falls | Slope at Y ≈ 49.184; snaps and stays grounded |

A four-unit change to the start swaps which floor the first
step past the geometric edge actually samples. No floor,
body, or movement coefficient is substituted. The verdict
uses the measured drop, not the edge coordinate. The
portable comparison matches all **four original flat endpoints**;
the slope crossings are original controls, not native
slope-equivalence claims.

All three p125 Borgs cross on visit **30** in both layouts.
When they sample the flat drop, fall starts on **31** and
static contact on **44**. On that contact visit, the root
is below the lower floor, but adding the live pose clearance
gives Y=5. The next visit clears the airborne cache and puts
the root at Y=5; idle returns on **62**. This extends the
[Angel Nurse offset observation](pose-offset-contact-checkpoint.md)
to this specific p125 ledge route, not a hover-floor or
general pose rule.

## Native opt-in

`--ground-drop-short-ledge-test` now also adds
`ground-drop-limit=40` to the exact normal Angel Nurse,
Angel Rescue and Nao packages. The extractor checks their
member, normal actor record, authored walking profile, and
the pinned two-alignment proof. It does not change authored
pace, visuals, combat or default packages.

The installed native check uses their unchanged, slower
authored walk. It descends partway down the ramp and then
samples a **42.252-unit** drop to the lower floor. The
approach matches with and without the opt-in. The 45-unit
default snaps on native tick **59**; the 40-unit opt-in
falls and lands on **72**. This verifies the downstream
decision on the installed profiles, not original movement
speed, pose clearance, or landing timing. The check used
local copies of existing packages, not a fresh roster extraction.

GCC with the O2 source module and Clang ASan/UBSan with the
O1 module produced byte-identical receipts. The earlier short
ledge receipt regenerated unchanged. The installed comparisons
also matched across the two native builds.
Python unit discovery: **1,312 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests native_ground_drop_limit,installed_ground_drop_limit --jobs 1
python3 -B -m tools.analyze.retail_ledge_p125 \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_ground_drop_limit /tmp/opencode/ledge-p125.json

python3 -B -m tests.host.ground_drop_installed_smoke --p125-ledge \
  build/direct/installed_ground_drop_limit /path/to/baseline/borgs \
  /path/to/opt-in/borgs "$GF_STAGE_ART" "$GF_RETAIL_ROOT/files/afs_data.afs"
```
