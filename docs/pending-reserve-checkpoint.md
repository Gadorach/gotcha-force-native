# Bind the successor without making it ready

The [installed pending-reserve receipt](api-map/native-pending-reserve.json)
binds normal Time Bomber to either vacant Tau seat. The stopped round
must supply both [matching retirement receipts](gameplay-seat-retirement-checkpoint.md)
from the same seat, view and renderer. A declaration or a prepared body
cannot bind over the old actor.

The engine checks the existing authored spawn again, samples the incoming
idle pose, and obtains a complete owned texture group for the body and
its two validated rigid hand parts. Those parts use the same model and
texture loader as ordinary packages. The trial does not substitute for
unsupported part animation, effect, or audio ownership.

Both installed cases advance the physical seat from generation **1 to 2**.
Time Bomber has **220 HP**, fresh action state, dormant stocks **10 / 3**,
and a future KO cost of **220**. There is still **90 Force**: binding does
not spend it. The retired Tau accounting remains historical and the
survivor keeps its existing state and draw binding.

| Boundary | Scoped native result |
| --- | --- |
| Binding | Both retirement receipts are consumed once; the new generation owns its complete pose and texture group. |
| Input | Still refused. No tick advances and a held pad cannot start a move or bypass the continuation stop. |
| Receiving | Still refused separately. The newcomer is not a targeting candidate or a published body. The survivor still draws. |
| Partial texture upload | Return the attempted handles and leave the seat vacant. Do not retry the failed delivery or advance its generation. |

The original [funded handoff](funded-handoff-checkpoint.md) verifies the
HP, stocks and future cost, but reaches input and receiving publication
at different later visits. This native checkpoint **does not** convert
those visits into a readiness clock. It has no bomb or refill binding,
no active replacement, and no desktop default, Story, Challenge, or save
change. The installed trial uses a recording renderer, not hardware.

The [readiness follow-up](reserve-readiness-checkpoint.md) explicitly
opens both gates and resumes this scoped trial without changing this
binding-only receipt.

The fresh 206-package comparison changed only Time Bomber's gameplay
operands and two metadata files. Both pending cases and the renderer,
accounting and viewport controls passed under sanitizers. The prior three
native release receipts reproduced byte-for-byte; the default desktop
Force smoke passed unchanged.

## Reproduce

The new extraction flag keeps the authored Time Bomber close-B move and
adds only its cost and dormant stock declarations. It must be combined
with the [Tau accounting opt-in](ko-force-accounting-checkpoint.md):

```sh
python3 -B -m tools.extract.retail_borg_roster "$GF_CATALOG" \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  local/time-bomber-reserve --role-clips --source-pace --action-clips \
  --basic-shot-test --basic-melee-test --ko-force-cost-test \
  --time-bomber-reserve-test

python3 -B tools/build_native.py --tests battle_reserve_preparation --jobs 1
build/direct/battle_reserve_preparation --pending-reserve \
  local/time-bomber-reserve local/content/native-battle-mvp-v1
python3 -B -m tools.analyze.native_pending_reserve \
  build/direct/battle_reserve_preparation local/time-bomber-reserve \
  local/content/native-battle-mvp-v1 /tmp/opencode/native-pending-reserve.json
```
