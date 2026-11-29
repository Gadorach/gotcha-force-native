# Authored contact-origin area reaction

An existing terminal area can choose one of two launch policies. The
new row replaces the fixed angle with signed yaw and pitch offsets:

```text
placement-terminal-area-reaction=parent|above-floor-origin-v1|40|0|32|0.1|1.2|80
```

This is an opt-in authored example; no extracted package has a new
row. See the [Borg API](borg-gameplay-api.md#current-pose-body-receivers)
for the operand bounds. `above-floor-v1` is unchanged and cannot be
combined with the new row for the same area.

## Ownership

- The terminal area supplies its committed root. Only after an admitted
  body contact removes positive HP and leaves a surviving eligible
  fighter does the engine compute the angle words from that root and
  the actor's current root. Shape geometry, credit ownership, direct-hit
  presentation angles and body heading are not launch inputs.
- An invalid origin or a resulting elevation outside `(0°,90°)` refuses
  the flight seed without undoing HP removal or falling back to fixed elevation.
  An accepted seed moves nothing on the hit visit.
- The next visit owns the same flat-plane, stage, bounds and solid-body
  checks as the previous flight policy. Pose retention, pose-aware
  landing and clip-driven recovery remain independent declarations.

## Installed comparison

The [three-Borg terminal witness](native-terminal-sequence-checkpoint.md)
runs both policies on the same flat floor and warmed opening phases.
It compares live accepted roots against the [source contact
directions](remote-area-reaction-checkpoint.md), and compares the
above-floor sequence against the already qualified unit-rate
[source trajectory](remote-post-hit-checkpoint.md). No source axes,
roots, or speeds feed the live engine.

The opt-in matched all **141 above-floor root positions bit-for-bit**:
46 for Remote, 47 for Tau and 48 for Sasuke. Both policies kept the paid
points, the four sampled narrow masks, ordered HP and credit writes,
the sibling closure, and the return clocks. The broad masks at those
samples still differ from retail. Native floor handoff is not retail
landing: Tau hands off at its first below-floor proposal on visit
**51**; the original pose-aware landing commits on **52**.

The [broad-history follow-up](remote-broad-history-checkpoint.md)
matches those native broad masks against discarded source controls
without centre travel or the squared capsule bound.

This does not bind key **19** or **20**, change default packages,
reproduce source look-cache or broad-phase history, or make the
native landing and recovery match the original.

The installed comparison agreed under Clang ASan/UBSan and GCC `-O2`.
The original contact-angle receipt reproduced byte-for-byte; the
installed idle-scale and retained-pose checks passed. Desktop headless
smoke confirmed both an admitted origin launch and a refused launch
with unchanged HP damage. Python: **1,212 passed, 129 skipped**.

```sh
python3 -B tools/build_native.py \
  --tests bomber_placement_launch,native_projectile_placement,battle_airborne_reaction --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_terminal_sequence_smoke.py \
  build/direct/bomber_placement_launch "$GF_BORG_ROOT" "$GF_STAGE_ART"
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_reaction_smoke.py \
  build/direct/gf_native "$GF_BORG_ROOT"
```
