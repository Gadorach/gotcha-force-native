# Normal type-3 cruise boost: shared timing, different debits

The [comparison](api-map/gg4e08-cruise-boost-cohort.json) joins **1,732**
unit-rate visits for five normal records to the existing native cruise
controller. Each source route runs its own installer and resource startup,
then the shared pre-input bookkeeping, conditioned selector and lower-handler
prefix. The source cut stops before steering, integration and terrain contact.

| Normal Borgs | Boost debit | Refill | Held depletion → exit | First refill-funded fresh press |
| --- | ---: | ---: | --- | ---: |
| Blue Striker, Red Attacker, Orange Fighter, Violet Attacker | 50 | 50 | 200 → 201 | 218 |
| Death Borg Mu | 60 | 50 | 167 → 168 | 185 |

The four 50-cost traces agree byte-for-byte across two movement configs.
Mu's last held debit consumes only the **40** remaining. On visit **185**
its fresh press can start again with just **50** refilled, less than
its nominal cost. Both controllers clamp to zero, reload delay **16**,
and wait for the clock's latch before allowing exit. An early release
first exits on visit **32** for all five. The source's `30` is a
remaining clock seeded on entry, while native `31` counts the entry
handler visit as part of the minimum; the literal-`30` control exits early.

`--cruise-boost-cohort-test` opts normal **Orange Fighter (`0D04`)**,
**Violet Attacker (`0D05`)** and **Death Borg Mu (`0F00`)** into their
reviewed meter operands. It changes only an existing static-cruise
row, retaining its authored height, trajectory, input mapping and
combat. Blue Striker keeps its separate opt-in. Red Attacker (`0D01`)
passed the original prefix but has an authored **grounded** package;
the new flag does not turn it into a flyer. The other six normal
models with static type-3 candidates (Death Head, Machine Head,
Eagle Jet, Victory Jet, Death ICBM and Death Bomb) are not covered by
this receipt. No look, form, hover-grounding, motion, combat or HUD
binding follows from it.

The [conditional follow-up](conditional-cruise-boost-checkpoint.md)
now resolves those six additional normal installer branches.

Both the GCC `-O2`/O2-source and Clang ASan/UBSan/O1-source pairs
produced identical receipts. The original Blue Striker receipt also
reproduced byte-for-byte. Fresh extractions each produced **206**
normal packages; of **2,728** file pairs only the three selected
gameplay/source-index pairs and the top-level receipt differed.
The 123-frame installed Battle Test against Sasuke counted **10 → 31**
boost updates for Orange Fighter, and **5 → 29** each for Violet
Attacker and Mu. Each pair kept the same shots/hits totals. These
counts include the demo's input and restart, not a second measure
of the source clock.
Python unit discovery: **1,215 passed, 146 skipped**.

## Reproduce

Build [`retail_blue_striker_boost_fixture.cpp`](../tests/host/retail_blue_striker_boost_fixture.cpp)
with the [phase fixture flags](retail-code-atlas.md#shared-action-gate).

```sh
python3 -B tools/build_native.py --tests native_blue_striker_boost,normal_blue_striker_boost --jobs 1
python3 -B -m tools.analyze.retail_cruise_boost_cohort \
  "$GF_RETAIL_ROOT/sys/main.dol" "$GF_RETAIL_ROOT/files/afs_data.afs" \
  /path/to/blue-striker-boost-fixture "$GF_RECOMP_MODULE" \
  build/direct/native_blue_striker_boost /tmp/opencode/cruise-boost-cohort.json
```

Use the [roster extraction recipe](retail-roster-extraction.md#cruise-boost-cohort-test)
to try the three installed packages. From the parent of the installed
`borgs/` folder:

```sh
/path/to/gf_native --headless --no-audio --battle-borg gg4e08:0d04 \
  --against-borg gg4e08:000a --battle-mvp-assets "$GF_STAGE_ART" \
  --demo-package-battle --exercise-battle-mobility --frames 123
```
