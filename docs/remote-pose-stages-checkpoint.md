# Remote terminal receivers: staged pose composition

The [stage receipt](api-map/gg4e08-remote-pose-stages.json) follows the
same four [terminal pair inlets](remote-terminal-pose-checkpoint.md).
For each of the three bodies it captures the preceding
`80054160 → 800465FC` pose-publisher call. The retained pair walk is
unchanged. A full direct replay and a staged replay both reproduce all
**240 ordinary world matrices** bit-for-bit at the pair inlet. Those
matrices, or the separate collider root, feed the **80** receiving
descriptors. The prior paid launch points and geometry remain joined
through the unchanged receipts.

## What each stage changes

- The first-world translation is the sampled joint-1 translation plus
  the retained adjustment. In these inlets the retained vector is zero.
  The ground stage changes only the Y operand. Six active poses use the
  smaller-foot spring and generate two chains and two constraints
  apiece. Six reacting poses use the mode-3 velocity damping without
  foot records.
- In a discarded second-world replay, clearing the ground record counts
  while keeping the updated translation changes only bones **14–19**
  in the six active poses. It changes no matrices in the damped poses.
  The observed foot normals are flat up.
- A different discarded replay clears only the extra signed angles at
  `+0x191C..+0x1921`. Whenever those inputs were nonzero, **only
  logical joint 12** changes. Remote descriptor **6** selects that
  matrix. Its projected centre shifts **3.43824 units** at visit 2,
  and **0.69391 / 0.71247 units** at visits 3 and 8. This reproduces
  the large residual of the earlier exact-local, Y-only comparison
  without changing the terrain, legs, root, or local sample.

The joint-12 angles were already present when the publisher was entered.
The final `80047904` look call can write different angle words, but it
changes **none of the current matrices** in these twelve calls. Those
two observations must not be collapsed into an immediate look-driven
receiver update. The [look-carry follow-up](remote-look-carry-checkpoint.md)
traces those entry values through the previous completed visit, prefix
damping and the separate post-hit publisher.

## Portable comparison and boundary

The supplied-input probe uses the installed normal rigs and recomposes
the first and second worlds from the exact source locals, translation
operands, joint angles, and selected foot targets and normals. It uses
the shared leg and foot solvers and reconstructs Tau's collider root
separately. It does not borrow source world matrices. The largest
receiver point error is **0.000090 units** (rounded up), and all four
narrow masks agree. Neither discarded source control changes those
four masks in this layout. The masks still do not represent pair
admission, token consumption, or HP writes.

This does not generate the joint angles, resolve Tau's installed
local-Y difference, or reproduce startup or live release/receiver
timing. Runtime behavior and retail keys **19/20** remain unchanged.

The O1/O2 source modules reproduced the same receipt with the ASan/UBSan
and optimized probes. The prior terminal-pose receipt and the installed
paid flat-pose checks passed unchanged. Python: **1,202 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests terminal_receiver_pose --jobs 1
python3 -B -m tools.analyze.retail_remote_pose_stages \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  build/direct/terminal_receiver_pose "$GF_BORG_ROOT" \
  /tmp/opencode/gg4e08-remote-pose-stages.json
```
