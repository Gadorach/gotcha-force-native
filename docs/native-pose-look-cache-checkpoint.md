# Authored round-bound pose look cache

An animated normal grounded package can opt into a carried pair of
extra joint angles. The target anchor is a separate recipient-side
declaration:

```text
pose-look-tail=carry-v1|12|3|20480|-20480|-8192|8192|14336|-14336|-8192|2048
pose-look-anchor=5
```

The numbers are an authored example. The first two numbers are the
driven and reference logical joints. The remaining eight are limits
in `yaw+`, `yaw-`, `pitch-`, `pitch+` order, then weights in the same
order. The anchor is a zero-based index of a logical-bone sphere in
the recipient's `area-receiver` rows. It need not be declared on a
body that only looks at others. No default package is changed.

## Ownership

- The round is bound to one view. At tick zero the cache and target
  are empty. A fresh simulation visit requires that view's completed
  preceding publication. Repeating an update for the same tick does
  not advance the cache. A restart discards it.
- After all bodies publish, the view prepares the next visit's
  target from the completed native aim selection and that target's
  **published sphere centre**. No anchor means no target; actor
  roots, speculative poses and camera rays are not substitutes.
  Selection is native, not a recreation of the source target search
  or visibility modes.
- The next inlet carries the completed pair, damped by **0.9** if
  the preceding actor is grounded and not flashing from a hit.
  Paid launch, current receiving, and other scoped pose queries can
  read this inlet but never write it. The shared look tail computes
  the next cache after world composition, using the strict heading
  gate, **0.1** correction and **0.96** no-aim decay. It does not
  retrofit the matrices it just used. A reached singular reference
  frame refuses publication instead of substituting an identity basis.
- A positive HP removal marks the recipient for a late display
  publication. On that visit the driven XY pair starts at zero
  for the late pose, and its tail reuses the already prepared target.
  Earlier pose queries still used the ordinary inlet. The native
  path does not calculate an unused ordinary tail result before
  discarding it. The reset changes neither sampled locals nor the
  target; it does not import the source class-list reset of other
  joints. A block or any contact that removes no HP does not mark
  a reset.

This is a bounded native pose policy, not original look timing. It
does not bind retail keys **19/20**, support borrowed poses or reserve
handoffs, or change the damage and flight admission rules. See the
[source inlet comparison](remote-look-inlets-checkpoint.md) for the
separate evidence about the original target and reset.
An independently authored [recurring tail reset](native-look-recovery-reset-checkpoint.md)
can follow clip-driven area recovery without changing this hit-pose rule.

The installed terminal witness checks read-only paid and receiving
queries, same-tick idempotence, foreign and stale view refusal, and a
restart. Its three HP debits each trigger a late reset. The two paid
points, four sampled narrow masks, HP/credit/return clocks and all
141 above-floor positions stay unchanged. At the first hit cut,
opting into look moves Remote's joint-12 receiver centre by
**3.438254 units** relative to no look; the other eight Remote
receivers are unchanged. This is not an absolute source pose match.
The [live cut comparison](native-remote-look-cuts-checkpoint.md)
separates the body-yaw, recurring look-tail reset and remaining
translation differences without changing this policy.

The installed comparison passed with Clang ASan/UBSan and GCC `-O2`.
The installed retained-pose and idle-scale regressions passed; the
detached source look receipt reproduced byte-for-byte. Python:
**1,218 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py \
  --tests battle_actor_look_tail,bomber_placement_launch,native_projectile_placement --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_terminal_sequence_smoke.py \
  build/direct/bomber_placement_launch "$GF_BORG_ROOT" "$GF_STAGE_ART"
```
