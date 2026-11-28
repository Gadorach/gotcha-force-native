# Authored terminal-area airborne reaction

A terminal area can opt into the [portable above-floor step](portable-airborne-reaction-checkpoint.md):

```text
placement-terminal-area=parent|expiry|500|2|510|2|11
placement-terminal-area-reaction=parent|above-floor-v1|20|45|1|2|30
```

See the [Borg gameplay API](borg-gameplay-api.md#paid-placement) for
the operand bounds. The example values and outward direction are
authored, not a recovered key-20 reaction row.

## Separate ownership

- The accepted body contact and HP debit happen as before. A
  surviving positive debit can queue a motion seed for a grounded
  normal animated recipient. No root or heading changes on the
  hit visit. Guarded and lethal contacts do not launch.
- Starting on the next simulation visit, the actor owns the seed
  independently of the source area, which may already have retired.
  The flight advances once per successful movement visit; steering,
  jumps, dashes and fresh moves do not advance their own movement
  while flight owns it. Body heading and aim remain separate. By
  default it uses the ordinary native air pose; the optional
  [retained-local row](native-area-retained-pose-checkpoint.md) has
  its own publication boundary and duration.
- Each proposed step must keep the selected flat floor reference,
  cover the same triangle or a verified coplanar crossing, and pass
  the normal native planar bounds, body and partition checks. This
  does not add a ceiling sweep or a moving-support solver.
- A floor or speed-limit boundary, unsupported surface, or blocked
  step does not publish part of the flight. The ordinary motor
  owns the handoff visit and may land or stay airborne. It receives
  the last accepted state, not the rejected candidate. A later
  positive hit supersedes the current seed; a separate accepted
  displacement also ends it. Pause does not consume the seed, and
  round end/restart does not reuse it.

Trace events are `placement-area-reaction-queued`, `-refused`,
`-started`, and `-handoff`, all on the source area ID and recipient.
Handoff values are floor **0**, speed limit **1**, stage **2**,
contact **3**, displaced **4**, superseded **5**, round end **6**.

## Test scope

The ASan/UBSan tests use real paid placement, retirement and terminal
contact before comparing the live roots to the portable step. They
cover proxy and current-pose admission, guards/KO, wall/ally/arena
blocks, floor/speed/unsupported-stage handoffs, supersession, pause
and restart. The headless fixture checks the same authored expiry
area with and without the opt-in. The installed flat-pose, flight,
close-only X and reserve controls passed. The 141-update reference
and its receipt are unchanged. Python: **1,190 passed, 129 skipped**.

Existing packages and retail keys **19/20** remain unchanged.
This is not a match for original hit-to-landing recovery, angle
selection, or local-pose retention.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_projectile_placement,battle_airborne_reaction \
  --sanitize --opt 0 --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_reaction_smoke.py \
  build/direct/gf_native /path/to/borgs
```
