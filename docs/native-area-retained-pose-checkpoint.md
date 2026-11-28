# Authored retained local pose for terminal-area reactions

An [authored airborne reaction](native-area-airborne-reaction-checkpoint.md)
can also request:

```text
placement-terminal-area-reaction-pose=parent|retained-local-v1|4
```

The row holds the local pose for at most four **following** simulation
visits while the above-floor reaction owns movement. It is independent
of damage, pose ground mode, the airborne step and landing. The
duration is an authored value, not one of the original retention
lengths observed in the [post-hit trace](remote-post-hit-checkpoint.md).

## What is retained

- After the hit visit returns, the matching view captures the authoritative
  local sample, including the native action splice for that visit. It
  does not borrow the legacy `contact-pose-hold` display cache, an old
  world transform, decorative bones, or a receiver's capsule endpoints.
- On following owned visits, presentation and receiving compose that
  local sample at the **current** actor root and heading. Live reaction
  angles and independently authored collider roots remain current.
  This does not introduce the original mode-3 pose spring or freeze
  the native action and movement clocks. Later area tests still make
  ordinary admission decisions against the supplied current shapes.
- The held local sample has a round, body generation, source area and
  hit visit. A replacement hit, defeat, handoff, duration expiry or
  round restart stops carrying it. A repeated query or a same-tick draw
  update cannot extend it. On release the sampler uses the already
  advancing normal animation clock.
- The opted round needs the same stage/view binding and consecutive
  publication starting at tick zero. A foreign or stale view cannot
  mint a hit-visit sample, publish stale receiving shapes, or draw
  a remembered pose as current. That refusal does not stop the
  already-admitted movement.

## Test scope

The installed witness uses a disposable Remote package and an authored
self-hit to avoid a second angular reaction while comparing geometry.
It compares the same real paid carrier, area, hit and motion with
and without retention. The moving root and separate collider
root stay identical, while the ordinary capsule and rendered body
reuse the hit-visit local sample. A short duration expires before
handoff; a longer duration is released by the handoff itself. Both
resume the live control's pose without restarting its clock.

No extracted package, phase of the original recovery, or retail key
**19/20** is changed. Authored hold durations and the ordinary native
landing handoff are not proof of the original reaction controller.

ASan/UBSan passed, including missed publication, supersession and
restart. Headless reaction and stock traces match with and without
retention. The installed opening, flat pose, swept placement, Bomber B
and reserve controls also passed. Python: **1,190 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_projectile_placement,bomber_placement_launch \
  --sanitize --opt 0 --jobs 1
build/direct/bomber_placement_launch --installed-retained-pose \
  /path/to/borgs local/content/native-battle-mvp-v1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_reaction_smoke.py \
  build/direct/gf_native /path/to/borgs
```
