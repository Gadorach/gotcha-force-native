# Opt-in paid placement with one shared contact shape

The native package API now has an authored `dual-role-v1` placement.
It exposes the two early refusal schedules observed in
[normal Bomber B](bomber-b-placement-checkpoint.md) without changing
ordinary release rules or installing either retail move.

```text
stock=stock|2|on-return
projectile=parent|orb|1|5|0|0|0|28|60|9|ignore-floor
projectile-placement=parent|dual-role-v1|7
move=place|b|10|grounded|4|1:0
entry-stock=place|stock|1
release=place|1|stock|1|parent
```

The placement requires one grounded press-release marker and one paid
unit from return-only stock. The declared hit points belong to the
carrier, not the Borg. Compound releases, timed stock, extra return
rules, and advanced projectile effects do not compose with this mode.

| Boundary | Native behavior |
| --- | --- |
| Carrier allocation fails | `debit`, `emit-refused`, and `stock-returned` on the same update. The return names object zero because none was created. |
| Carrier is allocated but shape allocation fails | The carrier emits an ID but has no attack, receiver, or draw. `projectile-shape-refused` closes it. The paid unit returns on the next update and the carrier slot returns one update after that. |
| Shape is admitted | One cell from the shared shape pool enables both roles under the same object ID. The opening visit keeps the configured countdown. |
| Published shape closes | Both roles end together. The authored prototype returns stock and the cell on separate later visits, with no terminal child. |

Deferred stock returns only to the still-living payer. A stopped round
does not advance that work, and restart discards it rather than
refunding the new round.

The carrier can hit a fighter through the existing shot contact path.
A separate, ordinary direct projectile can opt into hitting an
opponent's placement with `placement-hit=projectile-id`. This uses the
same placed sphere at its start-of-projectile-pass position, not a
second collider. An earlier or tied fighter or stage contact takes
precedence. The incoming shot is consumed on contact; removed carrier
HP does not enter the actor hit, damage, or Force ledgers. Untagged
shots, melee, and area effects do not gain placement contact.

This is authored geometry and timing. It does not bind the original
normal Bomber poses, sockets, attack-context selection, stage motion
or terminal area logic. It does not recover general projectile
receivers, remote detonation, or hardware behavior. Both extracted
close-B moves and the existing release policies are unchanged.

The [split launch pose follow-up](placement-launch-pose-checkpoint.md)
adds an optional separate point and direction query; this checkpoint's
default authored launch remains available.

The native controls passed under ASan/UBSan, including full carrier
capacity, one-shape contention, incoming and outgoing contact, and
earlier stage contact. The desktop placement, portable stage, reserve
queue and legacy Force smokes passed headless. Both installed reserve
readiness cases still pass. Python: **1,125 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_projectile_placement --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/projectile_placement_smoke.py build/direct/gf_native
```
