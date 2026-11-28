# Authored terminal area for a paid placement

`placement-terminal-area` opts an existing paid placement into one
bounded expanding area. It selects **expiry** or **command**, not
both. The command trigger requires the existing X command to name
that exact parent. Ordinary contact, destruction, opening refusal,
and owner exit do not request an area.

| Boundary | Native policy |
| --- | --- |
| Request | Snapshot the published parent's root and owner. Do not spend stock or retarget another parent. |
| Carrier admission | Allocate a distinct ID and cell from the ordinary projectile pool. The parent still owns its cell. A full pool refuses without a child. |
| Shape binding | Try the shared shape pool while the parent still owns its shape. If no slot is free, the allocated child never publishes and releases its own cell two visits later. It never retries. |
| Parent closure | The selected parent's shape closes on this visit regardless of the child's outcome. Parent stock and cell return on the next two visits under the existing owner rules. |
| Child publication | An admitted area first publishes on the following visit. Its shape is attack-only and never a placement receiver. It keeps its ID and credit after the parent cell returns. |

Each child query grows the radius, capped at the declared maximum,
and uses the shared expanding area contact against living opponents.
Each opponent can be hit or block only once per child. The child
closes on the visit after its last query (or if its owner is no
longer participating), then returns its carrier cell on a later
visit. It has no stock token. The shared view draws a procedural ring
only while the shape is published.

This is an **authored native contract**, informed by the
[Time area receipt](api-map/gg4e08-scene-bomb-area.json) and the
[Remote command receipt](remote-x-sequence-checkpoint.md). No
native SDK view descriptor allocation is modeled. Radius, damage,
child lifetime and art are authored; owner and allied hits are not
bound. Neither original area key **19** nor **20** is installed.
Existing B, Remote close-only X, legacy detonation and legacy
impact areas keep their previous behavior.

The [loaded area follow-up](remote-area-policy-checkpoint.md) shows
why this contract cannot silently stand in for those source rows:
the original separates shape from view lifetime and reaches self,
allied bodies and a sibling receiver in the tested scene.
The [native scale clock and tail](native-placement-area-clock-checkpoint.md)
are separate opt-ins; they do not change the contract above by default.

ASan/UBSan verified both triggers, carrier and shape exhaustion,
next-visit publication, single opposing contact and separate cleanup.
The installed B-only and reserve readiness controls also passed. A
fresh desktop build drew both authored areas only on their published
visits and passed the default placement, close-only X and legacy
gameplay smokes. The
original Time area and Remote X receipts reproduced byte-for-byte
(828 and 51 coordinator visits respectively). Python: **1,147 passed,
129 skipped**.

## Reproduce

This test uses matched local Time B and Remote B+X
[extractions](remote-bomber-x-close-package-checkpoint.md#reproduce),
with `--time-bomber-placement-test` on the same extraction. In
disposable copies it adds an authored expiry area to Time and a
command area to Remote. It shortens Time's parent lifetime for the
test; it does not edit the input packages.

```sh
python3 -B tools/build_native.py --tests native_projectile_placement --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_terminal_area_smoke.py \
  build/direct/gf_native local/remote-bomber-x-close local/content/native-battle-mvp-v1
```
