# Native opt-in flat-ground leg pose

The [package API](borg-gameplay-api.md) can explicitly bind terminal
two-bone leg chains and the flat-floor spring operands. The shared pose
sampler owns both first and second world composition. The opt-in uses
the same numeric leg kernels as the [original leg comparison](remote-leg-pose-checkpoint.md),
not the original actor constructor or an ID-based branch.

## Ownership

- The admitted round uses one explicit stage provider, and the view
  must have the exact profile and rig for each opted body. Tick zero
  starts velocity at zero. Skipping a publication or borrowing a pose
  from another round does not create a clock.
- Each view update derives the next velocity from the prior
  publication. Repeating an update at the same tick reuses that tick's
  original inlet, not the velocity it just produced. Restart reapplies
  the configured opening phase, if any, and clears velocity.
- Paid split launches and current area receivers independently read
  the same previous-pose inlet. A callback cannot publish a new pose
  while the world is advancing. Different query roles may legitimately
  sample different action/aim overlays. Neither query commits velocity.
- Only flat, static, coplanar selected floors enter the solve.
  Airborne/defeated and out-of-scope surface selections are explicit
  authored inactive states, not original pose modes. They use the
  ordinary pose and clear velocity. Gameplay floor contact and
  support selection remain independent.

## Scope of the match

The installed test opts a disposable profile into the capability.
On a supplied flat stage, it runs one neutral loop from zero and then
checks both real Remote paid markers and a separate authored expiry
area's actual current knee receiver queries. It repeats those queries
and the view update, refuses foreign and missing publication, and
restarts in the same view. Both paid points match the warmed
[spring projections](remote-ground-spring-checkpoint.md) bit-for-bit,
which places them within **0.000035 units** of the original inlets.
The test area is only a receiver witness;
it does not reproduce original damage or terminal overlap.

Omitting the capability keeps the defaults. Extracted retail packages,
original cold-start velocity, and retail keys **19/20** are unchanged.

ASan/UBSan passed for gameplay, grounded world, look tail, installed
placement and reserve readiness. The original leg receipt reproduced
byte-for-byte. Headless package admission, swept flight, Remote X and
default gameplay smoke tests passed. Python: **1,184 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests borg_gameplay,battle_grounded_world,bomber_placement_launch,native_projectile_placement \
  --sanitize --opt 0 --jobs 1
build/direct/bomber_placement_launch --installed-flat-pose \
  /path/to/borgs local/content/native-battle-mvp-v1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/opening_pose_smoke.py \
  build/direct/bomber_placement_launch build/direct/gf_native \
  /path/to/borgs local/content/native-battle-mvp-v1 --ground-pose
```
