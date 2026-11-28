# Open reserve input and receiving separately

The [installed readiness trial](api-map/native-reserve-readiness.json)
continues the [pending reserve trial](pending-reserve-checkpoint.md) with
normal Time Bomber on either retired Tau seat. It stays in the same
two-local round and keeps the same survivor, renderer, and stage view.

| Transition | Native behavior |
| --- | --- |
| Open input | Observe a new neutral pad and neutral package buttons after binding. A held control from the old owner is not a baseline. |
| Accept first input | Capture one fresh B edge at stopped update **145**. No action starts and the reserve still cannot be targeted or queried for body bounds. |
| Publish the receiver | Validate the owned body pose and its ground placement. Target and bounds queries now find generation **2**, and that generation can draw. Update **145** remains stopped. |
| Resume | Consume the accepted sample once on shared update **146**. The authored close-B starts; dormant stocks stay **10 / 3**. The survivor's spent strike does not hit the new actor. |

Subsequent scoped ticks use the existing native planar melee contact
and Force result rules. Time Bomber deals damage and first takes a hit
at update **183**. Its KO at update **759** debits its own **220** cost,
clamped to the remaining **90** Force. The original **90** debit is
still in Tau's retired-seat record, and the standard Force exhaustion
result ends the trial. No Force is spent on binding, input, receiving
publication, or resume.

The [original funded handoff](funded-handoff-checkpoint.md) observed the
first **processed** input on post-delivery visit **83** and ordinary
receivers on visit **140**. Here the fresh sample is accepted before
receiving publication but is **processed only after both gates open**.
This is an authored native safety boundary, not an equivalent startup
timeline. CPU target queries and shared contact are tested; the display
uses a recording renderer.

The path refuses stale or foreign views, renderers and rounds, open
frames, duplicate transitions, inherited holds/releases, and early resume.
Ordinary desktop stepping still cannot enter a retired-seat trial. This
checkpoint does not enable physical pad input, repeated replacement,
asynchronous loading, bombs/refill, Story, Challenge, or save handling.

The later [authored reserve preset](authored-reserve-checkpoint.md)
opts into that path through the standalone desktop Battle Test.

Both installed controls reproduced under sanitizers. The prior four
native reserve receipts reproduced byte-for-byte. Desktop Force smoke
and the native battle, pair targeting, roster series and portable host
regressions passed. Python: **1,121 passed, 129 skipped**.

## Reproduce

Use the opt-in package set from the
[pending reserve checkpoint](pending-reserve-checkpoint.md):

```sh
python3 -B tools/build_native.py --tests battle_reserve_preparation --jobs 1
build/direct/battle_reserve_preparation --reserve-readiness \
  local/time-bomber-reserve local/content/native-battle-mvp-v1
python3 -B -m tools.analyze.native_reserve_readiness \
  build/direct/battle_reserve_preparation local/time-bomber-reserve \
  local/content/native-battle-mvp-v1 /tmp/opencode/native-reserve-readiness.json
```
