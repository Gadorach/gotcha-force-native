# Remote's grounded leg matrices

The [leg-pose receipt](api-map/gg4e08-remote-leg-pose.json) follows the two
previously joined paid B poses through the original second-world
composition. The [spring-only control](remote-ground-spring-checkpoint.md)
matched bones 0–13, but could not account for the six leg bones.

## What the original pass does

At both visits, contact records select chains **14→15→16** and **17→18→19**
under bone **13**. The two-bone solver uses the first-world matrices for
the old chain lengths and bases, the rebuilt parent for the new hip
origin, and each accepted floor point for the target. Both chains in
this layout use signed axes `−2, +3, +1`.

The terminal foot pass keeps the old foot basis but transforms the
local foot offset through the **solved knee**. It then queries a surface
normal at that origin and aligns the foot with axes `+2, +3`. The normal
here is `(0,1,0)`. The original pose publisher's look tail does not
change these matrices.

The translator fuses calls inside the second-world traversal. The
fixture therefore replays the identified original solver and foot
constraint with the corresponding input records and rebuilt parent.
All **12** output matrices match the staged second-world and the paid
initializer bit-for-bit. In a discarded original fork, clearing only
the constraint count changes just bones **16** and **19**. The two
Remote leg capsules select the **knees**, so this foot-only control
does not change their source matrices.

## Portable comparisons

Both probes use the same numerical two-bone and foot-basis kernels as
the declared-input grounded world. Neither publishes a runtime pose.

| Input | Largest basis component error | Largest matrix translation error | Largest knee capsule endpoint error |
| --- | ---: | ---: | ---: |
| Supplied original leaf inputs | 0.000000432 | 0.000032270 | 0.000033392 |
| Installed clip and supplied flat floor, warmed | 0.000000432 | 0.000031457 | 0.000041039 |

The installed probe derives its first-world pose, contact targets and
rebuilt parent from the installed clip. It starts at zero spring
velocity one loop before the comparison; it borrows no original
matrix or stored velocity. As before, the probe aligns frames **11/16**
and leaves the actual paid marker unchanged. The capsule comparison
uses the exact descriptors but is a projection at the paid pose, not
a later receiving publication or a hit.

No package, default pose consumer, or retail key **19/20** changed.
Next: qualify velocity ownership and an explicit package leg-pose
capability, then join current receiver publication and terminal overlap
separately. The flat, warm, two-visit comparison does not qualify
startup, other Borgs, arbitrary ground transitions, or hardware parity.
In particular, multiple pose queries in one tick must not advance the
spring multiple times. A future capability should bind the leg
descriptors to the installed rig and keep the previous velocity scoped
to one body and round, with publication distinct from floor contact.

The receipt reproduced with the ASan/UBSan fixture wrapper, and the
native grounded-world, look-tail, contact and installed pose tests passed
under ASan/UBSan. Python: **1,184 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).
Use the installed normal Sasuke, Remote and Tau packages from the
spring checkpoint.

```sh
python3 -B tools/build_native.py --tests battle_grounded_world,bomber_placement_launch \
  --sanitize --opt 0 --jobs 1
python3 -B -m tools.analyze.retail_remote_leg_pose \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/battle_grounded_world build/direct/bomber_placement_launch \
  /path/to/borgs local/content/native-battle-mvp-v1 /tmp/opencode/gg4e08-remote-leg-pose.json
```
