# Normal type-2 Wing and Valkyrie movement

The [receipt](api-map/gg4e08-type2-glide-cohort.json) covers the
11 normal Wing Borgs (`0a00`–`0a0a`) and eight normal Valkyries
(`0b00`–`0b07`). These are all 19 normal roster candidates for
type 2. The original opening confirmed movement type 2, resource
policy 2, and the exact selected actor and profile on each.

All three trials use the same original `st42` collision grids and
a distant Sasuke. Each trial starts from the original opened actor;
no meter, count, pose, floor, or selector is supplied to the
scheduled movement. The neutral receiver takes no damage.

| Input | Scheduled result |
| --- | --- |
| Hold jump through visit 18, then release | Takeoff on 1, ascent selected on 16, count increases on 17, fall selected on 46. The original floor callback runs on 71, 103, or 104, depending on the actor. |
| Same jump, then hold jump again on 51–115 | Relaunch on 51 spends another count. Glide starts on 67, or on 69 for Jet Hero. Release selects fall on 116. |
| Same relaunch, plus a directional flick from glide | The lower lane has entered active dash by the flick visit, 71 or 73. Recovery begins on 100–103, returns to glide on 122–132, then returns to fall on the following visit. |

Every trial reaches its floor callback, clears the airborne cache
on the following visit, and returns to idle by 240. The flick trial
clears the callback during dash and recovery, and the subsequent
fall restores it. The receipt keeps that pointer separate from
root height, selector changes, and the airborne cache. These
trials do not test landing while steering in glide.

## Meter and count are independent

Across **17,100 scheduled visits**, the meter stays at 10,000 and
the movement path never calls the meter-debit helper. Takeoff uses
one count, relaunch uses a second, and the glide dash adds none.
Landing and idle preserve the used count through visit 300. The
archived `09F = 6` and the tested two-count prefix do not establish
the maximum number of playable relaunches or the count reset on a
later takeoff.

The scheduled visits don't deplete the meter, so **152 separate
bounded refill controls** compare the shared portable arithmetic
with the original helper. Each exact installed actor supplies an
airborne ascent snapshot and a grounded landing snapshot. A fork
sets the meter to 4,000 and tests delays 0 and 1 with inhibit bit
`0x80` clear or set. When clear, a zero-delay visit adds 2,000 and
a delay of 1 ticks to zero without adding meter. When set, both
meter and delay stay unchanged. The count is preserved in both
cases. The forks never rejoin scheduled movement.

This verifies the refill gate for the sampled actors, not the
class-owned writer of that bit, X Fly, a native glide controller,
or pose/trajectory parity. No runtime gameplay or package defaults
changed.

The [separate X Fly cohort](type2-fly-cohort-checkpoint.md) shows the
inhibit flag, live meter use and release behavior on the same 19
normals without attributing them to glide dash.

GCC with the O2 source module and Clang ASan/UBSan with the O1 module
produced byte-identical receipts. The previous Dragon fall cohort
receipt regenerated unchanged.
Python unit discovery: **1,330 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests normal_type2_glide --jobs 1
python3 -B -m tools.analyze.retail_type2_glide_cohort \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/normal_type2_glide /tmp/opencode/type2-glide-cohort.json
```
