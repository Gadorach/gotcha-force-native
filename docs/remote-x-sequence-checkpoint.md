# Normal Remote Bomber X: selected parent and return order

The [loaded-scene receipt](api-map/gg4e08-remote-x-sequence.json)
uses normal Remote Bomber (`0107/0`) and neutral Sasuke, 300 units apart.
It loads both actors and the separate common effect archive through
the original delivery callbacks. For five of the six cases, fresh B on
visits **1** and **6** pays `8 → 7 → 6`, publishes two type-41 parents
with pose tokens **12** and **11**, and retains both through the first X.
Neither stock, position, countdown, nor the command latch is seeded.

## Input and selection

- At full stock with no parents, a processed fresh X does not arm the
  latch or request an area.
- With two live parents, fresh X on the visit after the second B
  arms the owner latch without debiting any stock. The B counter is
  still **4** after the actor pass in this case.
- The bucket consumes the latch before requesting key **20** at the
  first-placed parent's root. Reversing the two offered carrier cells
  does not change which placement is selected.
- Holding X through the parent return and cell release does not
  consume the sibling. In the no-area-cell case, releasing and pressing
  again selects the still-active second parent. The old parent's freed
  cell is now available to the new area.

## Parent closure is not child admission

| Available at the first request | Observed child outcome |
| --- | --- |
| Carrier, descriptor pair, and shape | Key-20 carrier binds common group **180**; its attack-only shape publishes next visit. |
| No carrier cell | No child carrier. |
| Carrier and one free view descriptor | No child carrier; one descriptor is insufficient. |
| Carrier and descriptor pair, no shape | Child carrier enters cleanup without a shape; it does not retry after the selected parent's shape releases. |

In all four outcomes, the selected parent unpublishes its own shape on
the command visit. On the next visit `800E0E7C` returns one unit to
the original owner's channel 0 (`6 → 7`). The carrier cell frees on
the following visit. The sibling keeps both of its shape roles.
Failure to allocate a child does not transfer the command to that
sibling or refund on the command visit. The separate second command
later returns `7 → 8` through the same writer.

The admitted child is type **5**, tied to the selected parent and
original caster. The source row declares visual record **22**; the
shape uses common descriptor **247**. The first publication observed
one **4 HP** self hit (`220 → 216`), credited to the owner's *received*
ledger only. This is a bounded observation, not a portable area damage
or lifetime rule.

The [loaded area follow-up](remote-area-policy-checkpoint.md) joins
the full single-parent resource return, three body relations, and
the first hit on a second paid parent.

The initialized empty stage, muted audio, and offered resources are
fixture controls. No physical pad reads, real arena, simultaneous B+X,
other owners or forms, full child lifetime, or original hardware are
qualified. The [extracted Remote B](remote-bomber-placement-package-checkpoint.md)
is still B-only without the [separate X close-only flag](remote-bomber-x-close-package-checkpoint.md).
The [native command](native-placement-command-checkpoint.md)
checks parent closure and return without attempting any child.

All **6 cases / 51 coordinator visits**, including **21 X-window
visits**, matched across O0/O1/O2 and the ASan/UBSan fixture. The
earlier loaded B, consecutive B, and Time area receipts reproduced
byte-for-byte. The installed native Remote B and headless close-B
control still pass. Python: **1,145 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate)
and use a qualified original module:

```sh
python3 -B -m tools.analyze.retail_remote_x_sequence \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-x-sequence.json
```
