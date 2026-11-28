# Authored self and ally area contact

`placement-terminal-area-friendly=parent|self base|ally base` adds
two independent body recipient choices to an existing terminal area.
Zero disables that relation. Opponents still use the original
authored area row; this opt-in neither changes placement HP damage
nor enables another type of attack.

Each area can contact each eligible body seat only once. The area
is a separate attack object from its caster. An explicit self
opt-in lifts the same-owner rejection without skipping masks or
immunity. Guard, damage scaling, HP clamping and receiving effects
still use the shared native path. A blocked contact consumes its
opportunity.

| Accepted contact | Ledger behavior |
| --- | --- |
| Self | Received damage and hit count only; no outgoing credit. |
| Ally | Received damage plus the caster's separate `ally_damage_credited` and `ally_hits_dealt`. |
| Opponent | Existing damage credit, hit count, and team tally. |

Self and ally contacts do not touch the legacy per-hit Force or
outgoing team tally. If a friendly hit defeats a body, an
**explicitly configured** KO Force pool still debits that victim's
cost from its team. No new result rule is implied. The body scan
that started with a participating owner can finish the current
visit after a self KO; the separate placement-hit lane then
requires an owner who is still participating.

This is an authored policy motivated by the
[loaded Remote recipient receipt](remote-area-policy-checkpoint.md).
The declared base values are **not** a retail damage multiplier.
No extracted package uses the row; keys **19/20** remain unbound.
The [second-area narrow replay](remote-area-narrow-checkpoint.md)
qualifies capsule misses in one loaded layout, not a native receiver
binding.

The headless desktop smoke records a single self hit on the first
published visit and no other change in Time's trace. Unit tests cover
all three body relations, guard, masks, immunity and lethal hits. They
also check that self and placement HP can be removed on the same visit
without changing parent stock return. Authored area-to-placement,
scaled area, close-only X and legacy gameplay smokes also passed.
Both loaded source receipts (recipient policy and sibling cascade)
reproduced byte-for-byte. Python: **1,156 passed, 129 skipped**.

## Reproduce

Use the [normal Time B extraction](time-bomber-placement-package-checkpoint.md#reproduce)
with a compatible normal Tau. The headless check shortens Time's
parent timer and adds an authored area to a disposable copy. It
compares the opponent-only control against a self-only opt-in.

```sh
python3 -B tools/build_native.py --tests native_projectile_placement,native_ko_force --sanitize --opt 0 --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_friendly_smoke.py \
  build/direct/gf_native local/time-bomber-placement local/content/native-battle-mvp-v1
```
