# Normal p076 downward support

The [p076 ledge receipt](api-map/gg4e08-ledge-p076.json) follows
normal Machine Red, Cyber Mars, Proto Red, and Proto Mars across
two unedited stage edges. Each actor is loaded normally and
uses its live 140-unit limit at unit scale. Both neutral and
analog-without-direction controls stay on the upper floor.

| Authored ledge | Original crossing | Following original visit |
| --- | --- | --- |
| `st42`, Y=110 → 10 | On 11, the actor pass snaps to 10 and stays grounded. | The actor pass remains on the grounded lane. The later world pass lifts the root temporarily; all four return to idle on 22. |
| `st01`, Y=185 → 0 | On 11, the actor pass preserves Y=185. | Fall dispatch starts on 12, contact is on 29, and idle returns on 55. |

The original floor query verifies the planes at the actual
endpoints. A larger-looking edge on another stage exposed an
intervening slope in a pilot replay; a flat triangle under the
path is not enough to qualify a drop. The four Borgs agree on
these decisions and dispatch times, but sampled pose-clearance
words can differ.

The portable solver matches all **eight** source endpoints.
The default 45-unit policy falls on both ledges, so only the
100-unit ledge changes with the 140-unit opt-in. This comparison
does not match the original fall clock, pose clearance or
within-limit world-tail lift. It also does not locate the exact
140-unit boundary in original execution.

## Native opt-in

`--ground-drop-limit-test` now appends `ground-drop-limit=140`
to the exact normal Cyber Mars, Proto Red and Proto Mars
packages, in addition to the original Machine Red scope.
Gatling Gunner keeps its independently verified 40-unit row.
The extractor checks the exact normal member and record,
authored walking profile, and pinned two-ledge proof. No
default package, upward step, attack or movement pace changes.

On copies of the installed packages, the native view loads
and draws both the tested actor and an independently moving
Sasuke. The baseline and opt-in approaches match. All four
cross at native tick 20. The opt-in moves lower-floor contact
from **40 to 20** at 100 and leaves it at **47** at 185.
Stage presentation uses the supplied native art. These
checks are not a fresh full-roster extraction.

The original receipts are byte-identical with GCC and the
O2 source module and Clang ASan/UBSan and the O1 module.
The installed comparisons also match across both native
builds. The earlier short ledge receipt regenerated unchanged.
Python unit discovery: **1,309 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests native_ground_drop_limit,installed_ground_drop_limit --jobs 1
python3 -B -m tools.analyze.retail_ledge_p076 \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_ground_drop_limit /tmp/opencode/ledge-p076.json

python3 -B -m tests.host.ground_drop_installed_smoke --p076-ledges \
  build/direct/installed_ground_drop_limit /path/to/baseline/borgs \
  /path/to/opt-in/borgs "$GF_STAGE_ART" "$GF_RETAIL_ROOT/files/afs_data.afs"
```
