# Live Patra X changes Sasuke's natural ledge decision

The [receipt](api-map/gg4e08-live-size-ledge.json) joins the
[live Patra cast](live-type60-checkpoint.md) to the
[45-unit `st03` ledge](short-ledge-checkpoint.md) in one
returning original world. The normal archive-loaded slots open
at Sasuke `(995, 50, 4100)` and Patra `(1245, 0, 4140)` on
the three unmodified grids. Both arms hold left from visit
**55** through their crossing. Only the cast arm presses X.

Patra's visit-**12** X spends one stock at the original
visit-**30** release and publishes the group-6 sphere. It
contacts Sasuke on **36**, writes zero HP, queues **+1** and
sets the size target to **1.4**. The fixture offers one carrier
cell but no type-33 effect cell. The current core is **22** on
contact and starts growing the next visit. HP and damage credit
stay unchanged.
Neither the contact, size, poses, nor walking state is injected.

| Arm | Walk crossing | Actual floor queries | Consumed limit | Actor-pass decision |
| --- | ---: | --- | ---: | --- |
| No X | 74 | 50 → 5 | 40 | Keep Y=50 |
| Live X | 69 | 50 → 5 | 56 | Snap to Y=5 |

Growth changes the original approach pace, so this is not a
same-trajectory comparison. The two accepted endpoints are
different, but both query the same two flat heights. On the
next visit the control selects ordinary fall. The grown actor
still has Y=5 in its actor pass; the completed world raises it
to about **44.960** without selecting fall. That correction
does not change the earlier snap verdict.

The portable comparison matches the size clock, entering-scale
dimension and current sphere core over **200** returning visits,
and the two strict crossing verdicts. It does not reproduce
the original trajectory, stage correction, or effect lifetime.
No generated package or runtime binding changes.
The [installed posed follow-up](native-posed-size-ledge-checkpoint.md)
launches from the current native joint socket and checks its
own stage approach without claiming the same trajectory.

GCC with the O2 source module and Clang ASan/UBSan with the O1
module produced byte-identical receipts. The previous live cast
and short-ledge receipts were unchanged. Python unit discovery:
**1,246 passed, 146 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate), then:

```sh
python3 -B tools/build_native.py --tests live_size_consumers --jobs 1
python3 -B -m tools.analyze.retail_live_size_ledge \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/live_size_consumers /tmp/opencode/live-size-ledge.json
```
