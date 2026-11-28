# Two ordered reserves for one physical seat

A standalone [Battle Test preset](authored-reserve-checkpoint.md) can
declare up to two `reserve` rows. Both rows must name the same physical
seat (`p1` or `p2`), with distinct exact normal Borgs, in play order:

```text
ko-force=350,350
reserve=p2|example:queue-middle|normal|neutral-attack-v1
reserve=p2|gg4e08:0106|normal|neutral-attack-v1
```

These rows supplement the existing stage and two opening fighters.
Both packages are checked and prepared off-world before the first tick.
A missing or unsupported entry refuses admission; it is not skipped.
An intermediate entry must have a body-only retirement path. A final
entry can still have supported rigid parts.

## Selection and lifetime

- A qualifying KO selects only the head of the queue, on the named seat
  and outgoing generation. The current KO must leave both teams with
  positive Force and the other fighter alive. The incoming Borg's
  future KO cost is not an entry price.
- The next row is consumed only after complete presentation and gameplay
  retirement and a successful bind. A partial return freezes the round
  without consuming that row. No fallback package is selected.
- Each entry requires a new neutral sample, a fresh attack, and a
  separate receiving publication before the shared simulation can
  process its first input. Neither entry uses a retail startup timer.
- The first and second retirements retain independent generation-keyed
  history. The live per-seat KO debit can then record a third KO without
  overwriting either archive.
- Exhausted Force ends the round even with a queued row. An empty queue
  with positive Force leaves `continuation-required`, not a win or draw.
  This also does not authorize replacement on the other seat.

## Verification

The authored headless test and the installed Tau → authored body-only
fighter → Time Bomber test exercise both seat orientations through
generations **1 → 2 → 3**. The losing team's Force goes **350 → 260 → 40**
on the first two KOs, stays unchanged during both entries, then reaches
zero on the final KO. The controls cover an unspent row after exhaustion,
no third replacement with Force left, a later KO on the wrong seat, and
refusal to retire an intermediate part rig. The native recording-renderer
control separately refuses a partial return of the second body's texture
lease under sanitizers.

The five prior native reserve receipts reproduced byte-for-byte, and
single-reserve, roster browser, damage-bank, and legacy Force smokes
passed. Python: **1,121 passed, 129 skipped**.

```sh
PYTHONPATH=. python3 -B tests/host/authored_reserve_queue_smoke.py build/direct/gf_native
PYTHONPATH=. python3 -B tests/host/authored_reserve_queue_smoke.py build/direct/gf_native \
  --installed local/time-bomber-reserve
build/direct/battle_reserve_preparation --reserve-queue-refusal \
  local/time-bomber-reserve local/content/native-battle-mvp-v1
```

This is an authored FIFO, not a recovered original multi-entry
scheduler. It does not establish cross-seat replacement, arbitrary
rig teardown, physical hardware equivalence, or any Story, Challenge
or save behavior.

The [result-consumer checkpoint](battle-result-consumer-checkpoint.md)
separately checks that these standalone results cannot spend a campaign
attempt.
