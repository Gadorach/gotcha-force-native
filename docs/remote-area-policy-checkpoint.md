# Loaded key-20 area: scale, recipients and return clocks

The [receipt](api-map/gg4e08-remote-area-policy.json) follows normal
Remote Bomber's real B and X in a loaded three-actor scene: Remote,
opposing Sasuke, and allied Tau. The actors and the common effect
archive have separate original owners. Pad state and initial positions
are declared; no running pose, stock, countdown or hit state is seeded.

## Two clocks, not one area duration

The original keys **19** and **20** both declare base collision radius
**310**, initial scale **0.01**, growth **0.1**, and cap **1.25**.
Their shape and amount rows remain distinct: `179/246/802C49D0`
for Time, and `180/247/802C49E8` for Remote. Both raw power words are
**20**, not the accepted HP amounts below.

Every bound key-20 radius in the loaded replay matches adding and
capping the scale in binary32, then multiplying by 310 and rounding
to binary32. Starting with a world radius of 3.1 and repeatedly adding
31 does **not** reproduce the whole sequence bit-for-bit. The saturated
shape radius is **387.5**, not a universal body-contact reach.

| Visit relative to the first X | Retained original result |
| --- | --- |
| 1 | Key 20 binds at the actual parent root with radius 3.1, but is not published. The parent shape closes. |
| 2 | The attack-only shape first publishes at radius 34.1. Parent stock returns. |
| 3 | The parent cell returns while the child remains active. |
| 17 | Last published shape visit. |
| 18 | Shape returns; the child keeps its carrier and both view descriptors. |
| 49–50 | The unbound child advances through closing phases 2 and 3. |
| 51 | Child carrier and both view descriptors return. |

The earlier [loaded Time key-19 receipt](api-map/gg4e08-scene-bomb-area.json)
matches the relative first-publication, shape-return and carrier-return
visits and its retained radius samples. That is a comparison with a
previous replay, not a new three-actor key-19 run.

## Recipient and credit boundaries

| Visit | Recipient | HP requested and removed | Caster credit on this hit |
| --- | --- | --- | --- |
| 2 | Remote itself | 4 (`220 → 216`) | None; received ledger only |
| 3 | Allied Tau | 4 (`60 → 56`) | 4 ally credit |
| 8 | Opposing Sasuke | 17 (`180 → 163`) | 17 opponent credit |

All three accepted the same child token without a repeated write.
In a discarded fork at the **same original pair inlet**, swapping
only Tau's team byte changes its hit to **17** and puts that credit
in the opponent ledger. It does not change the retained world.

In a separate two-parent trial the area keeps its attack-only
publication, but **hits the still-receiving sibling** on visit **5**:
the HP writer requests 4, removes the sibling's 1 HP, and sets its
incoming latch. No additional body credit is written. Stock stays at
7 on that visit. The replay stops there; it does not qualify the
sibling's later terminal choice or return. The
[cascade follow-up](remote-area-cascade-checkpoint.md) joins those
later visits without changing this receipt.

The native authored area still defaults to opponents only and
uses procedural art. The [native clock](native-placement-area-clock-checkpoint.md)
and [friendly body](native-placement-area-friendly-checkpoint.md)
opt-ins do not bind these original areas or edit the extracted
packages. The source replay does not qualify original rendering,
other layouts, changed-rate clocks, hardware, or whole-game equivalence.

Both cases, **68 returning coordinator visits** including the
two B preludes, matched across O0/O1/O2 and ASan/UBSan. The prior
loaded Time area and Remote X receipts reproduced byte-for-byte.
The earlier three-actor original team-pair cases also reproduced.
The native authored area and extracted close-only X controls passed.
Python: **1,152 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B -m tools.analyze.retail_remote_area_policy \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-area-policy.json
```
