# Authored collider-root sphere receivers

An [authored pose receiver](borg-gameplay-api.md#paid-placement)
can choose the current actor collider frame as a separate sphere
basis:

```text
area-receiver-root-sphere=16|0|60|0|60|2
```

The sampler copies the current actor basis and adds the first operand
to its **world Y** translation. It then transforms the local point in
that copied frame. It neither looks up slot zero nor modifies the
actor, rig, or other receiver rows. This matches the numeric basis
operation qualified for Tau's selector `0x80` in the
[original terminal comparison](remote-terminal-pose-checkpoint.md).
The original offset was zero in that comparison; 16 is an authored
witness, not a recovered Tau constant.

The row is opt-in, shares the 12-shape budget, and allows one bounded
sphere per normal package without borrowed source movement. Logical
spheres and capsules are unchanged. A current pose publication is still
required; a missing pose cannot be replaced by an actor-only proxy.
The new row does not change stock, area motion, overlap rules, or
damage selection.

The installed witness adds two disposable sphere rows with identical
local points on Tau: one on bone zero and one on the collider root.
The live area query gets both from the current turned, jumping actor.
They diverge only by the authored world-Y shift; the ordinary knees
on a different body continue using the shared leg constraints. The same
live area refuses both routes after a missed view publication. No
extracted package or retail key **19/20** is changed. The exact
post-hit actor motion and receiver admission are still separate work.

The terminal-pose receipt reproduced byte-for-byte. The pose,
ground-world and placement checks passed under ASan/UBSan, and the
headless opening pose, swept-flight and Remote X controls passed.
Python: **1,187 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py \
  --tests character_pose,battle_ground_world,native_projectile_placement,bomber_placement_launch,terminal_receiver_pose \
  --sanitize --opt 0 --jobs 1
build/direct/bomber_placement_launch --installed-flat-pose \
  /path/to/borgs local/content/native-battle-mvp-v1
```
