# Authored area-to-placement contact

`placement-terminal-area-hit=parent|owned|HP` lets an admitted
terminal area hit other published placements of the **same actor**.
It is an opt-in on the source area, not a body damage rule. It does
not target other owners, effect children, its own retired parent,
or a placement that has already reached zero HP.

After the ordinary projectile pass, the area tests its live sphere
against the current published placement spheres. It may debit each
receiver **object ID** once, clamped to the receiver's HP. Reusing
the same carrier slot for a new placement does not inherit the old
match. The hit does not touch actor HP, hit history, damage credit,
Force, or stock. The trace names both the receiver object and the
source area.

| Relative visit | Lethal area hit |
| --- | --- |
| Hit | Placement HP reaches zero. The shape and paid stock token are still owned; no child is requested. |
| Next | A valid fresh X may still select that placement. Otherwise the engine closes it through the area-destruction path before projectile contact. |
| After closure | Parent stock returns on the next visit and its carrier one visit later, whether or not a child can bind. |

`area-destroyed` is a separate terminal-area trigger. It can request
one child on automatic closure after an area hit, but not on a
direct projectile hit, timeout or owner exit. Use
`command-or-area-destroyed` to request the same authored area from
either path; it requires the exact parent to have an X command.
The selected trigger is recorded once, not treated as two requests.
Without either destruction trigger the depleted placement still
closes and returns its stock without a child.

This is informed by the [loaded Remote sibling replay](remote-area-cascade-checkpoint.md)
but is not a binding for retail keys **19/20**. In particular, it
does not add self or ally **body** damage, modify the authored
opponent body query, or explain why the original second area
produced no body HP write in the tested Remote scene. Existing
direct placement shots, area clocks, extraction and defaults are
unchanged.
The [friendly body opt-in](native-placement-area-friendly-checkpoint.md)
is a separate declaration and does not spend placement HP.

ASan/UBSan verified nonlethal de-duplication, receiver cell reuse,
other-owner exclusion, lethal deferral, fresh-X priority and
shape-refused stock/cell return. The installed Time and Remote B
controls and Time reserve readiness passed. A fresh desktop build
passed the authored cascade, scaled area, close-only X, and legacy
gameplay smokes. The 251-visit source
cascade receipt reproduced byte-for-byte. Python: **1,156 passed,
129 skipped**.

## Reproduce

Prepare the [Remote close-only X extraction](remote-bomber-x-close-package-checkpoint.md#reproduce).
The smoke adds two authored rows to a disposable copy and runs both
paid B placements followed by the first X. The later closure must
come from the area HP write, not a second X.

```sh
python3 -B tools/build_native.py --tests native_projectile_placement --jobs 1
python3 -B tools/build_native.py --host --jobs 1
PYTHONPATH=. python3 -B tests/host/placement_area_cascade_smoke.py \
  build/direct/gf_native local/remote-bomber-x-close local/content/native-battle-mvp-v1
```
