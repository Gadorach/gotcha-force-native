# From fresh B to a placed carrier on both normal Bombers

The [joined placement receipt](api-map/gg4e08-world-b-placement.json)
reaches the original B placement from normal, archive-loaded Time Bomber
and Remote Bomber. Each has neutral Sasuke in the other seat. The
earlier [type-41 bucket receipt](retail-code-atlas.md#type-41-bombs-bucket-order-area-bind-and-stock-return)
started from declared processed inputs; this one begins before the
original pad reader and retains the complete placement visit.

| Loaded normal fighter | Stock before → factory inlet | Key / pose | Initial countdown | Cloned view record |
| --- | --- | --- | --- | --- |
| Time Bomber (`0106/0`) | 10 → 9 | 2 / 10 | 180 | 3 |
| Remote Bomber (`0107/0`) | 8 → 7 | 3 / 12 | 600 | 5 |

Both read the neutral seat before the paying seat. A fresh B reaches
the shared `800E058C` factory **after** the channel-0 debit and **before**
allocation. The retained successful visit publishes the same parent
shape in the attack and ordinary receiver lists, bringing the counts
to **1 attack** and **19 receivers**. The shared path does not make the
two poses or countdowns interchangeable. Holding B on visit two does
not issue another factory call in this control.

| Offered capacity | First completed visit | Follow-up |
| --- | --- | --- |
| Both cells, no input | No debit, carrier or shape | Both cells remain free |
| No carrier cell | Paid inlet still reached; channel 0 restored in that visit | No carrier or shape ever publishes |
| Carrier cell, no shape cell | Carrier initializes but publishes no shape; stock remains spent | Channel 0 restored on **visit 2**, carrier cell returned on **visit 3** |
| Carrier and shape cells | Carrier and its single dual-role shape publish; stock remains spent | The same carrier remains active through visit 3 |

The refusal return is observed at the actual original channel writer
(`8006DE10`, caller `800E0E7C`). The return forks start from the same
visit as the retained run, rather than injecting a paid carrier. Neither
fighter takes HP damage or gains hit credit in these controls.

This is a loaded original execution witness on an initialized empty
grid, with muted audio and the original no-op stage dispatch. It
qualifies three retained coordinator visits per case, not a full
arena, Remote's second placement or X command, later expiry, graphics,
or hardware. The existing [Time Bomber expiry receipt](retail-code-atlas.md#world-callbacks-time-bombers-first-b-through-natural-expiry)
is separate.

All **16 cases** (48 retained coordinator visits, plus debit and return
forks) produced identical receipts across O0/O1/O2. The earlier
dual-scene entry and Time Bomber natural-expiry receipts reproduced
byte-for-byte. The instrumented fixture reproduced the new receipt
under ASan/UBSan. Python: **1,125 passed, 129 skipped**.

**No native move binding or default changes.** The authored package
release path currently keeps a debit on allocation refusal. Its
shape-refusal path retires the projectile on that visit, and its stock
return rules apply to a carrier that already exists. Neither fact
implements the two observed refusal schedules. Keep the scoped
authored close-B moves rather than substituting placement for their
context or claiming an exact carrier from a visual proxy.

The [context and origin follow-up](bomber-b-context-checkpoint.md) tests
open normal B at two separations and isolates the initializer with
the original signed-angle register. This earlier receipt is not a
substitute for that direction check.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate) and run:

```sh
python3 -B -m tools.analyze.retail_world_b_placement \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-world-b-placement.json
```
