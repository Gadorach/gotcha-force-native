# A stopped battle is not a campaign result

The portable result reader preserves the shared battle's refusal reason.
It does not convert a stopped clock or an apparent survivor into a win,
loss, draw, or timeout.

| Observed battle | Portable disposition |
| --- | --- |
| Elimination duel with a real winner | Win or loss, even on its last allowed tick |
| Elimination duel draw, elapsed limit, or host exit | Draw, timeout, or cancellation; no progression |
| Team eliminated with both Force pools still positive | `continuation-required`, even if the reserve is bound or its receiver is published |
| Both Force pools exhausted on the same tick | `force-tie-unsupported`, not a draw |
| Standalone Force battle with a real exhaustion winner | The standalone winner stands; the campaign reader reports `unsupported-battle` |

## What authorizes a Story edge or Challenge completion?

The host starts the exact admitted duel with its pinned packages and
stage view. While that world is still live, it can seal one return from
the same round and current pose, outside an open render frame. The
report keeps that observation after the stack-local battle ends. An
edited result or tick, a different world or attempt, and a restarted
round do not authorize progression. A caller can still explicitly
cancel an attempt without claiming an observed outcome.

Real observed wins and losses use the existing in-memory Story and
Challenge result paths, and the selected save is checked again before
applying a decision. An unproved return leaves the attempt available
for cancellation, not scoring. Neither adapter gains a save writer.
Standalone reserve presets remain outside campaign admission.

The native controls generate a genuine Force-continuation stop, a
same-tick Force tie and a genuine standalone Force win. The Story and
Challenge host tests try to return these through their actual admitted
endpoints, where they are refused. The installed readiness control
also checks that receiver publication does not change the stopped
result by asking the reader to classify it exactly at a would-be
timeout tick.

The headless host smokes use disposable saves. They compare content
and save bytes, file identities, modes, and modification times before
and after refused and successful returns. They also exercise an
observed Story loss and timeout and real Challenge wins and losses.

The native result, host, Story, reserve and body-exit controls passed
under sanitizers, and the prior readiness receipt reproduced
byte-for-byte. The authored and installed reserve-queue smokes and
the legacy Force smoke passed. Python: **1,121 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests \
  native_ko_force,portable_battle_host,portable_story_launch,battle_reserve_preparation --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/portable_story_handoff_smoke.py \
  build/direct/portable_story_launch build/direct/portable_battle_host build/direct/gf_native
PYTHONPATH=. python3 -B tests/host/portable_challenge_smoke.py \
  build/direct/portable_battle_host --binary build/direct/gf_native
```

This is a native result and ownership checkpoint. It does not qualify
original match-end return, campaign Force replacement, physical
hardware, or save progression writes.
