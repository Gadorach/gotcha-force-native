# Key-20 amount, linked defense, and HP writes

The [damage receipt](api-map/gg4e08-remote-area-damage.json) follows four
accepted hits in the [loaded Remote area replay](remote-area-geometry-checkpoint.md).
It joins each selected receiver to the actual amount call at
`8002F108 → 8003CD5C` and the HP writer at `8002F1D8 → 8003D344`.
The source area uses token **3**, credit row `802C49E8`, and raw power
**20** in all four cases.

| Visit from first X | Actual receiver | Defender bank | Requested | Removed | Caster credit |
| --- | --- | --- | ---: | ---: | --- |
| 2 | Remote itself | Remote | 4 | 4 | None |
| 3 | Allied Tau | Tau | 4 | 4 | 4 ally |
| 5 | Paid sibling | Linked Remote | 4 | 1 | None |
| 8 | Opposing Sasuke | Sasuke | 17 | 17 | 17 opponent |

The live receiving registry still includes the paid sibling on visits
2 and 3. Its entry is slot **9**, so the live winning descriptors on
those visits are at **13/19**, not the body-only ordinals **12/18**.
The sibling skips the actual-recipient model matchup calls but still reads
its linked owner's defender rows. That does not make it a body recipient
for credit, damage accounting, or HP writes.

## Amount and writer controls

The scoped reference applies the [existing damage order](api-map/damage-amount-model.json)
with binary32 rounding and the observed actor banks, team settings,
HP/Force mirrors, and selectors. At each body hit the prefix observed at
the model-index calls is `418AB852` (about **17.34**). The remaining
products are calculated, not register observations. The fixture checks
the resulting integer for all four inlets and **32** discarded controls:
quarter exemption, carrier relative scale, receiver tier and tier
exemption, mirrored HP, zero raw power, defender relative scale, and a
team-setting change. Different operands can produce the same integer.

The quarter exemption takes each tested same-team request from **4**
to **17** without relabelling either actor or moving a shape in the
amount-only forks. Setting the effective receiver tier to 2 produces
**2** on the sibling route, and the tier-exemption flag restores **4**.
This isolates linked defense independently of the sibling's actual 1 HP.

A separate discarded pair fork changes only Sasuke's live HP from
180 to **1** after the mirror has been published. It selects the same
receiver and writer: the mirror stays **180**, the request and both
body ledger deltas stay **17**, and the HP leaf removes only **1**.
The fork stops at that leaf; it does not qualify defeat handling or
Force progression.

## Scope

These are joined original amount and writer observations, not a native
damage binding or a new admission policy. Geometry, stock, and the
prior narrow results stay unchanged. Retail keys **19/20** are still
unbound; this does not qualify Time's key-19 loaded amount, another
stage or setup, or the remaining release and receiver pose differences.
The [portable amount follow-up](portable-area-amount-checkpoint.md)
matches these same requests on supplied banks and ladders. It still
has no live admission or writer.

The GCC O2 and ASan/UBSan fixture runs with O2 and O1 recompilation
modules reproduced the same receipt. The earlier geometry receipt
also reproduced byte-for-byte. Python: **1,199 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_area_damage \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-area-damage.json
```
