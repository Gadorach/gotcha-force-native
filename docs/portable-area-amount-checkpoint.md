# Portable ordered area damage amount

[`battle_area_amount.hpp`](../engine/gameplay/battle_area_amount.hpp)
computes a **requested HP amount** for an already qualified ordinary
body or linked-placement route. It consumes the inputs from the
[loaded key-20 amount trace](remote-area-damage-checkpoint.md), without
selecting a receiver or writing any battle state.

- The caller supplies the **credit** and **effective defender** banks
  separately. Each carries its selected difficulty and rank factors,
  HP and Force ladder rows, and visit mirrors. The calculator reuses
  the native ladder index helpers: credit uses mirrored HP, defense
  projects from mirrored HP minus **raw** power, and Force is independent
  of both HP cutoffs. Missing rows or invalid selected cells refuse.
- A fighter needs an explicit matchup factor. A linked placement
  uses its supplied defense without a matchup factor. The caller
  supplies the team relation used for final quartering; neither the
  actual recipient's HP nor a guessed owner link is an input.
- The carrier adjustment is a rounded multiply **before** adding the
  base. The remaining operations stay in their binary32 order.
  Raw zero returns zero before reading the banks. On the positive-base
  route the minimum is applied before truncation. An unrepresentable
  request refuses rather than wrapping or saturating.

The function does not decide suppression, pair admission, linked-bank
authority, actual HP removal, credit, contact history, KO or Force debit.
Conditional boost/half and divisor lanes were not ported. Existing
authored damage and retail keys **19/20** are unchanged.

The [authored live opt-in](native-area-ordered-amount-checkpoint.md)
supplies the round-owned mirrors and banks to this operation and
keeps the existing native HP writer separate.

## Matched scope

The probe feeds the original selected ladder rows and original mirror
inputs into the portable operation. It compares **four retained inlets
and 32 discarded amount controls** to the observed requested HP.
The body matchup prefixes match the observed binary32 words; the pre-minimum
products and ladder cells also match the earlier reference calculation.
Additional controls distinguish range refusal, raw-zero handling, an HP
projection crossing the 200 cutoff, and exact rounding under FMA
contraction. A reordered product in the test gives **26** rather than
the ordered **27**.

The O1/O2 source modules reproduced the same receipt with ASan/UBSan
and the optimized FMA-enabled probe. The existing native placement
controls also passed. Python: **1,199 passed, 129 skipped**.

## Reproduce

Build [`retail_dual_scene_entry_fixture.cpp`](../tests/host/retail_dual_scene_entry_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests battle_area_amount --jobs 1
python3 -B -m tools.analyze.retail_remote_area_damage \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/dual-scene-entry-fixture "$GF_RECOMP_MODULE" \
  /tmp/opencode/gg4e08-remote-area-damage.json \
  --amount-probe build/direct/battle_area_amount
```

The probe adds a comparison; the original damage receipt is byte-identical.
