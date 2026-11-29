# Authored damped reacting pose spring

An animated body with `ground-pose` can opt into a pose-only response
while an accepted terminal-area flight owns it:

```text
ground-pose-reaction=damped-y-v1|0.8
```

For the declared finite factor in `[0,1]`, the shared spring helper
computes `velocity = prior_velocity × factor` in binary32 and adds it
to **the current bone-one local Y**. It does not damp the previous
adjusted Y, change the sampled local data, or apply leg IK. `0.8`
rounds to the source operand `3F4CCCCD`; it is an authored row, not
a requirement on every Borg.

## Ownership

- The ordinary pre-pair pose still uses its own inlet and does not
  advance the spring. An accepted area seed can select the damped
  branch for the **late hit publication**, using the last completed
  spring velocity. A hit without an accepted seed does not select it.
- Current receiving poses and prospective landing probes borrow the
  same previous velocity when that area flight owns the actor. Only
  a completed pose publication commits a new velocity. Repeating a
  query or publishing the same tick does not take a second step.
- The engine still owns stage contact, movement and grounding.
  Damping can change a pose-derived clearance or receiving point;
  it does not directly edit the gameplay root, velocity or heading.
- An admitted exclusive recovery clip takes precedence and publishes
  zero spring velocity. Without a clip, exiting flight resumes the
  ordinary pose rules with the last completed inlet. Ordinary air
  without area flight still clears it. The separate recurring look
  reset follows its existing recovery ownership.

## Comparison

The shared damping arithmetic is exercised against the **148**
observed [source mode-3 samples](remote-post-hit-checkpoint.md).
That check supplies the original previous velocity and current
local Y, not a source clock or a replacement pose for a live actor.
The source hit row takes its inlet from the original pre-pair pose.
The authored native late pose instead uses the previous completed
view: its ordinary query never commits spring state.
The installed witness covers a nonzero late hit inlet, repeated
ordinary receiver poses, candidate landing heights and the handoff
to an unmodified recovery clip. The reacting pose publishes on
ticks **12–28** and feeds both landing attempts; the final candidate
shifts the probed joints by **−0.000169 units** on Y. In this layout
the paid point, root motion, body heading and accepted landing are
unchanged. The clip starts at **29** and publishes zero velocity.

This is not a complete source mode-3 or landing reconstruction. It
does not bind retail keys **19/20**, change default packages, or
qualify source lane mixing or dynamic support.

ASan/UBSan and GCC `-O2` agreed on the installed witness and the
148 supplied source rows. The prior post-hit receipt reproduced
byte-for-byte, and the three-Borg terminal smoke passed unchanged.
Python: **1,224 passed, 129 skipped**.

```sh
python3 -B tools/build_native.py \
  --tests battle_ground_world,native_projectile_placement,bomber_placement_launch --jobs 1
build/direct/bomber_placement_launch --installed-retained-pose "$GF_BORG_ROOT" "$GF_STAGE_ART"
python3 -B -m tools.analyze.retail_remote_post_hit \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-post-hit.json --damped-probe build/direct/battle_ground_world
```
