# Native X command for published placements

`placement-command=x|stock|projectile|first-placed-v1` opts a normal
grounded profile into an X command for one exact paid B placement and
its return-only stock pool. Package load refuses a competing X move,
a command targeting an ordinary projectile, or an ambiguous payment
route.

A fresh X can close a parent while B is still active or cooling down.
It neither starts an X move nor spends stock. The scheduler checks
the owner's stock and selects the **oldest still-published** parent of
the declared projectile and pool. Object creation order, not carrier
slot, decides which parent is oldest. A fresh press at full stock, an
unavailable owner, simultaneous fresh B and X, or no published match
refuses without queuing. Held X does not retry.

| Native visit | Selected parent |
| --- | --- |
| Command | Shape immediately closes for both contact roles. The parent keeps its stock token and carrier cell. |
| Next | Existing placement cleanup returns one stock unit to the same living owner. The carrier cell is still occupied. |
| Following | The carrier cell becomes reusable. |

The command runs after the actor pass and before new shape admission
and projectile contact. It can never select a carrier still waiting
for its opening shape, another actor's parent, or a carrier already
in cleanup. It does not change B's authored marker or the ordinary
round and owner boundaries for stock returns.

The behavior is based on the [loaded Remote X receipt](remote-x-sequence-checkpoint.md),
but the command on its own does **not** request an area. A separate
[authored row](native-placement-terminal-area-checkpoint.md) can request
a bounded native child without simulating the original key-20 area.
The native policy refuses simultaneous fresh B and X rather than
inferring original priority. It also refuses airborne and interrupted
owners; their original command behavior is not established here.
No CPU command planning was added. Legacy `detonate` rules and
package defaults are unchanged. The extracted Remote package
still has B only by default. The
[separate X extraction opt-in](remote-bomber-x-close-package-checkpoint.md)
uses this command without enabling the original child.

The ASan/UBSan controls verified old-first selection after slot
reuse, no cross-owner selection, refusal to select an opening
carrier, and separate stock and cell returns. Installed Time and
Remote B and Time reserve readiness passed. The fresh desktop build
passed the authored command, default placement, and legacy
detonation smokes. The 51-visit original receipt reproduced
byte-for-byte. Python: **1,145 passed, 129 skipped**.

## Reproduce

```sh
python3 -B tools/build_native.py --tests native_projectile_placement --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_command_smoke.py \
  build/direct/gf_native local/remote-bomber-placement \
  local/content/native-battle-mvp-v1
```

The host smoke uses the [qualified Remote package](remote-bomber-placement-package-checkpoint.md)
as a B-only control, then adds the command row in a disposable copy.
It uses the normal desktop input path and installed rig without
changing any extracted file.
